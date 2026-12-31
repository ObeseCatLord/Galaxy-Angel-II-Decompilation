// Art-free tests of the N6 group F natives (compiled once per disc): fast-path natives are checked on accepted paths and
// ordinary guest-state natives are checked against independent models. The real check against original code is lockstep (L1).
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/fpu.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_fp_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kHeap = 0x00d00000u;
        constexpr uint32_t kOut = 0x00e00000u;
        constexpr uint32_t kStack = 0x01f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint32_t v) { const uint16_t x = static_cast<uint16_t>(v); std::memcpy(mem(a), &x, 2); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint32_t v) { *mem(a) = static_cast<uint8_t>(v); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float bf(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        void clear(uint32_t a, uint32_t n) { std::memset(mem(a), 0, n); }
        uint32_t putStr(uint32_t a, const std::string &s)
        {
            for (size_t i = 0; i < s.size(); ++i)
                W8(a + static_cast<uint32_t>(i), static_cast<uint8_t>(s[i]));
            W8(a + static_cast<uint32_t>(s.size()), 0);
            return a + static_cast<uint32_t>(s.size()) + 1;
        }
        std::string getStr(uint32_t a)
        {
            std::string s;
            while (R8(a) != 0)
                s.push_back(static_cast<char>(R8(a++)));
            return s;
        }
        // A divide trap sits in the delay slot of its branch: the runtime records the branch's address.
        // Runs f on the test machine and checks what it printed, where it hit `break` and whether each one sat in a delay
        // slot (the divide traps do, the assertion breaks do not).
        template <class F>
        void expectReport(F &&f, const std::string &text, const std::vector<uint32_t> &breaks, bool inSlot, int line)
        {
            fp::Machine m;
            f();
            m.finish();
            ::ga2test::check(m.out == text, "printed text", GA2_DISC_NAME, line);
            ::ga2test::check(m.breaks == breaks, "break addresses", GA2_DISC_NAME, line);
            ::ga2test::check(m.slots == std::vector<bool>(breaks.size(), inSlot), "delay slots", GA2_DISC_NAME, line);
        }
        void setup()
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }
        // a 64-byte matrix of sequential floats starting at v (row r, column c: v + 4r + c) at address a
        void putMatrix(uint32_t a, float base)
        {
            for (int i = 0; i < 16; ++i)
                WF(a + 4u * i, base + static_cast<float>(i));
        }

        // ---------------------------------------------------------------------------------------- _CalcChannelKey

        struct Key
        {
            uint32_t type, time; // time in 1/60 s
            float v, a, b;
        };
        float sec(uint32_t t) { return ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(t)), 60.0f); }
        void putKeys(uint32_t chan, uint32_t keys, const std::vector<Key> &k)
        {
            W16(chan + 2, static_cast<uint32_t>(k.size()));
            for (size_t i = 0; i < k.size(); ++i)
            {
                const uint32_t a = keys + 16u * static_cast<uint32_t>(i);
                W16(a, k[i].type);
                W16(a + 2, k[i].time);
                WF(a + 4, k[i].v);
                WF(a + 8, k[i].a);
                WF(a + 12, k[i].b);
            }
        }
        // the model: first key whose time is >= t (keys are in increasing time order), interpolating from the key before it
        bool modelKey(const std::vector<Key> &k, float t, float &r)
        {
            const size_t n = k.size();
            size_t idx = 0;
            while (idx < n && sec(k[idx].time) < t)
                ++idx;
            if (idx == 0 || sec(k[n - 1].time) <= t)
            {
                r = k[idx == 0 ? 0 : n - 1].v; // before the first key (or on it), or at / after the last
                return true;
            }
            const Key &p = k[idx - 1];
            const Key &c = k[idx];
            const float sp = sec(p.time), sc = sec(c.time);
            const float u = ::ga2::fdivS(t - sp, sc - sp);
            if (c.type == 0)
            {
                r = p.v + (c.v - p.v) * u;
                return true;
            }
            if (c.type == 2)
            {
                r = p.v;
                return true;
            }
            if (c.type != 1)
                return false;
            float t0 = p.b, t1 = c.a;
            const float dt = sc - sp;
            if (idx - 1 > 0)
                t0 = t0 * ::ga2::fdivS(dt, sc - sec(k[idx - 2].time));
            if (idx < n - 1)
                t1 = t1 * ::ga2::fdivS(dt, sec(k[idx + 1].time) - sp);
            const float u2 = u * u, u3 = u * u2;
            r = ((u3 + u3) - u2 * 3.0f + 1.0f) * p.v + (u3 * -2.0f + u2 * 3.0f) * c.v + ((u3 - (u2 + u2)) + u) * t0 + (u3 - u2) * t1;
            return true;
        }

        void testChannelKey()
        {
            setup();
            Rng rng(7);
            const uint32_t chan = kObj, keys = kHeap, out = kOut;
            for (int round = 0; round < 400; ++round)
            {
                const uint32_t n = 1 + rng.below(6);
                std::vector<Key> k;
                uint32_t time = rng.below(40);
                for (uint32_t i = 0; i < n; ++i)
                {
                    k.push_back({rng.below(3), time, static_cast<float>(static_cast<int>(rng.below(64)) - 32) * 0.25f,
                                 static_cast<float>(static_cast<int>(rng.below(64)) - 32) * 0.125f, static_cast<float>(static_cast<int>(rng.below(64)) - 32) * 0.5f});
                    time += 1 + rng.below(90);
                }
                putKeys(chan, keys, k);
                const float last = sec(k.back().time);
                float t = (static_cast<float>(rng.below(1000)) / 1000.0f) * (last + 2.0f) - 1.0f;
                if (rng.below(4) == 0)
                    t = sec(k[rng.below(n)].time); // exactly on a key
                float expect;
                const bool ok = modelKey(k, t, expect);
                GA2T_CHECK(ok);
                WF(out, 99.0f);
                _CalcChannelKey(gptr<float>(out), gptr<void>(chan), gptr<void>(keys), t);
                GA2T_CHECK(R32(out) == fb(expect));
            }
            // a key type above 2 on the interpolating path asserts; *out stays at the 0 it was cleared to
            putKeys(chan, keys, {{0, 0, 1.0f, 0, 0}, {3, 60, 2.0f, 0, 0}});
            WF(out, 99.0f);
            expectReport([&] { _CalcChannelKey(gptr<float>(out), gptr<void>(chan), gptr<void>(keys), 0.5f); }, "A|anim|1775|channel|type;",
                         {kAddr__CalcChannelKey + 0x30cu}, false, __LINE__);
            GA2T_CHECK(R32(out) == 0u);
            // before the first key the value is the first key's, without looking at the type
            _CalcChannelKey(gptr<float>(out), gptr<void>(chan), gptr<void>(keys), -1.0f);
            GA2T_CHECK(RF(out) == 1.0f);
            // *out inside the keys: it is cleared first, so the first key's value reads as 0 (0 + (2 - 0) * 0.5)
            putKeys(chan, keys, {{0, 0, 1.0f, 0, 0}, {0, 60, 2.0f, 0, 0}});
            _CalcChannelKey(gptr<float>(keys + 4), gptr<void>(chan), gptr<void>(keys), 0.5f);
            GA2T_CHECK(RF(keys + 4) == 1.0f);
            // *out on the key count: the count reads as 0, so the key before the array is the last one
            putKeys(chan, keys, {{0, 0, 1.0f, 0, 0}, {0, 60, 2.0f, 0, 0}});
            W16(keys - 14, 0);
            WF(keys - 12, 3.25f);
            _CalcChannelKey(gptr<float>(chan + 2), gptr<void>(chan), gptr<void>(keys), 0.5f);
            GA2T_CHECK(RF(chan + 2) == 3.25f);
            // a single key
            putKeys(chan, keys, {{1, 10, 7.5f, 1, 1}});
            _CalcChannelKey(gptr<float>(out), gptr<void>(chan), gptr<void>(keys), 100.0f);
            GA2T_CHECK(RF(out) == 7.5f);
        }

        // ---------------------------------------------------------------------------------------- small fast paths

        int32_t sdiv32(int32_t a, int32_t b) { return b == -1 ? static_cast<int32_t>(0u - static_cast<uint32_t>(a)) : a / b; }
        int32_t srem32(int32_t a, int32_t b) { return b == -1 ? 0 : a % b; }

        void testRings()
        {
            setup();
            Rng rng(11);
            const uint32_t ring = kObj, out = kOut;
            for (int i = 0; i < 300; ++i)
            {
                const int32_t base = static_cast<int32_t>(0x1000 + rng.below(0x1000));
                const int32_t cap = static_cast<int32_t>(1 + rng.below(100));
                const int32_t count = static_cast<int32_t>(rng.below(static_cast<uint32_t>(cap) + 1));
                const int32_t head = static_cast<int32_t>(rng.below(static_cast<uint32_t>(cap)));
                W32(ring, base);
                W32(ring + 4, head);
                W32(ring + 8, count);
                W32(ring + 0xc, cap);
                W32(out, 0x5a5a5a5au);
                const int32_t r = Common_RingTailAddress(gptr<void>(ring), gptr<int32_t>(out));
                GA2T_CHECK(r == count);
                if (count != 0)
                    GA2T_CHECK(static_cast<int32_t>(R32(out)) == base + srem32(head - count + cap, cap));
                else
                    GA2T_CHECK(R32(out) == 0x5a5a5a5au);
                // push n
                const int32_t n = static_cast<int32_t>(rng.below(120)) - 10;
                Common_RingAdvance(gptr<void>(ring), n);
                int32_t k = cap - count;
                if (n < k)
                    k = n;
                GA2T_CHECK(static_cast<int32_t>(R32(ring + 8)) == count + k);
                GA2T_CHECK(static_cast<int32_t>(R32(ring + 4)) == srem32(head + k, cap));
            }
            // INT_MIN % -1 leaves 0 (the host instruction would trap)
            W32(ring, 100);
            W32(ring + 4, 0x80000002u);
            W32(ring + 8, 1);
            W32(ring + 0xc, 0xffffffffu);
            GA2T_CHECK(Common_RingTailAddress(gptr<void>(ring), gptr<int32_t>(out)) == 1);
            GA2T_CHECK(R32(out) == 100u);
            // capacity 0: a zero count returns; else the divide trap, and the remainder is the dividend
            W32(ring + 8, 0);
            W32(ring + 0xc, 0);
            GA2T_CHECK(Common_RingTailAddress(gptr<void>(ring), gptr<int32_t>(out)) == 0);
            W32(ring + 8, 3);
            expectReport([&] { GA2T_CHECK(Common_RingTailAddress(gptr<void>(ring), gptr<int32_t>(out)) == 3); }, "",
                         {kAddr_Common_RingTailAddress + 0x24u}, true, __LINE__);
            GA2T_CHECK(R32(out) == 100u + 0x80000002u - 3u);
            W32(ring + 4, 5);
            expectReport([&] { Common_RingAdvance(gptr<void>(ring), 4); }, "", {kAddr_Common_RingAdvance + 0xcu}, true, __LINE__);
            GA2T_CHECK(R32(ring + 4) == 2u && R32(ring + 8) == 0u); // k = 0 - 3
        }

        void testFillWrap()
        {
            setup();
            Rng rng(13);
            const uint32_t o = kObj;
            for (int i = 0; i < 300; ++i)
            {
                uint32_t w[0x12];
                for (auto &x : w)
                    x = rng.next();
                w[0] = rng.below(3) == 0 ? 0u : 1u;
                w[0xc] = rng.below(0x29);
                w[0x10] = 1 + rng.below(50);
                w[0xe] = rng.below(1000);
                for (uint32_t j = 0; j < 0x12; ++j)
                    W32(o + 4u * j, w[j]);
                const uint32_t n = rng.below(80);
                Common_AdvanceFillWrap(gptr<void>(o), n);
                // model
                uint32_t m[0x12];
                std::memcpy(m, w, sizeof m);
                uint32_t nn = n;
                if (m[0] == 0)
                {
                    uint32_t take = 0x28u - m[0xc];
                    if (!(take < nn))
                        take = nn;
                    m[0xc] += take;
                    nn -= take;
                    if (!(m[0xc] < 0x28u))
                        m[0] = 1;
                }
                const int32_t dividend = static_cast<int32_t>(m[0xe] + nn);
                m[0xf] += nn;
                m[0x11] += nn;
                m[0xe] = static_cast<uint32_t>(srem32(dividend, static_cast<int32_t>(m[0x10])));
                for (uint32_t j = 0; j < 0x12; ++j)
                    GA2T_CHECK(R32(o + 4u * j) == m[j]);
            }
            // divisor 0: the fill still advances, the trap, then +0x38 takes the dividend
            W32(o, 0);
            W32(o + 0x30, 0x26);
            W32(o + 0x38, 100);
            W32(o + 0x3c, 200);
            W32(o + 0x44, 300);
            W32(o + 0x40, 0);
            expectReport([&] { Common_AdvanceFillWrap(gptr<void>(o), 3); }, "", {kAddr_Common_AdvanceFillWrap + 0x50u}, true, __LINE__);
            GA2T_CHECK(R32(o) == 1u && R32(o + 0x30) == 0x28u && R32(o + 0x38) == 101u && R32(o + 0x3c) == 201u && R32(o + 0x44) == 301u);
        }

        void testPlugInTable()
        {
            setup();
            W32(kData_PlugInTable_7fb788 - 4u, 0x1234u);
            W32(kOut, 0);
            GA2T_CHECK(AxlPlgGetPlugInTable(gptr<uint32_t>(kOut)) == 0x1234);
            GA2T_CHECK(R32(kOut) == kData_PlugInTable_7fb788);
            W32(0, 0);
            expectReport([&] { GA2T_CHECK(AxlPlgGetPlugInTable(gptr<uint32_t>(0u)) == 0x1234); }, "A|plg|669|table|out;",
                         {kAddr_AxlPlgGetPlugInTable + 0x3cu}, false, __LINE__);
            GA2T_CHECK(R32(0) == kData_PlugInTable_7fb788);
            W32(0, 0);
        }

        void testSplitWindow()
        {
            setup();
            Rng rng(17);
            const uint32_t obj = kObj, p1 = kOut, p2 = kOut + 4, p3 = kOut + 8, p4 = kOut + 12;
            for (int i = 0; i < 300; ++i)
            {
                const int32_t cap = static_cast<int32_t>(0x400 * (1 + rng.below(8)));
                const int32_t pos = static_cast<int32_t>(rng.below(static_cast<uint32_t>(cap)));
                const int32_t buf = static_cast<int32_t>(0x10000 + rng.below(0x1000));
                const int32_t p0 = static_cast<int32_t>(rng.below(0x4000));
                W32(obj + 0x48, static_cast<uint32_t>(buf));
                W32(obj + 0x4c, static_cast<uint32_t>(cap));
                W32(obj + 0x50, static_cast<uint32_t>(pos));
                Common_SplitRingWindow(gptr<int32_t>(p1), gptr<int32_t>(p2), gptr<int32_t>(p3), gptr<int32_t>(p4), gptr<void>(obj), p0);
                int32_t d = srem32(p0 + cap - pos - 0x400, cap);
                if (d < 0)
                    d += 0x3ff;
                d = (d >> 10) * 0x400;
                GA2T_CHECK(static_cast<int32_t>(R32(p1)) == buf + pos);
                if (d <= cap - pos)
                {
                    GA2T_CHECK(static_cast<int32_t>(R32(p2)) == d && R32(p3) == 0u && R32(p4) == 0u);
                }
                else
                {
                    GA2T_CHECK(static_cast<int32_t>(R32(p2)) == cap - pos && static_cast<int32_t>(R32(p3)) == buf &&
                               static_cast<int32_t>(R32(p4)) == d - (cap - pos));
                }
            }
            // capacity 0: the trap, then the remainder is the dividend; both paths
            W32(obj + 0x48, 0x20000);
            W32(obj + 0x4c, 0);
            W32(obj + 0x50, 0x100);
            const auto split = [&](int32_t pos0) {
                Common_SplitRingWindow(gptr<int32_t>(p1), gptr<int32_t>(p2), gptr<int32_t>(p3), gptr<int32_t>(p4), gptr<void>(obj), pos0);
            };
            expectReport([&] { split(5); }, "", {kAddr_Common_SplitRingWindow + 0x14u}, true, __LINE__);
            GA2T_CHECK(R32(p1) == 0x20100u && static_cast<int32_t>(R32(p2)) == -0x400 && R32(p3) == 0u && R32(p4) == 0u);
            expectReport([&] { split(0x2000); }, "", {kAddr_Common_SplitRingWindow + 0x14u}, true, __LINE__);
            GA2T_CHECK(R32(p1) == 0x20100u && static_cast<int32_t>(R32(p2)) == -0x100 && R32(p3) == 0x20000u && R32(p4) == 0x1900u);
        }

        void testRegionAlign()
        {
            setup();
            Rng rng(19);
            for (int i = 0; i < 300; ++i)
            {
                const uint32_t start = rng.below(0x100000), size = rng.below(0x10000), align = 1 + rng.below(64);
                W32(kObj + 0x20, start);
                W32(kObj + 0x24, size);
                const uint32_t end = start + size - 0x10u;
                const uint32_t first = ((start + align + 0xfu) / align) * align;
                const int32_t expect = first < end ? static_cast<int32_t>(end - first) : 0;
                GA2T_CHECK(Common_RegionAlignedRemainder(gptr<void>(kObj), align) == expect);
            }
            W32(kObj + 0x20, 0x100);
            W32(kObj + 0x24, 0x80);
            expectReport([&] { GA2T_CHECK(Common_RegionAlignedRemainder(gptr<void>(kObj), 0) == 0x170); }, "",
                         {kAddr_Common_RegionAlignedRemainder + 0x4u}, true, __LINE__);
            GA2T_CHECK(Common_ShiftedDiv48000(48000 >> 12) == (48000u >> 12 << 12) / 48000u);
            GA2T_CHECK(Common_ShiftedDiv48000(0x12345) == static_cast<int32_t>((0x12345u << 12) / 48000u));
            GA2T_CHECK(Common_ShiftedDiv48000(-5) == static_cast<int32_t>((static_cast<uint32_t>(-5) << 12) / 48000u));
        }

        // ---------------------------------------------------------------------------------------- ramps

        float rampAbove(int32_t x, int32_t m, int32_t step, float lo, float hi)
        {
            const float slope = ::ga2::fdivS(hi - lo, static_cast<float>(sdiv32(0xff - m, step)));
            if (!(m < x))
                return 0.0f;
            return static_cast<float>(sdiv32(x - m, step)) * slope + lo;
        }
        float rampCentre(int32_t x, int32_t m, int32_t step, float lo, float hi)
        {
            int32_t s = x - 0x80;
            const float slope = ::ga2::fdivS(hi - lo, static_cast<float>(sdiv32(0x7f - m, step)));
            if (s < -m)
            {
                if (s == -0x80)
                    s = -0x7f;
                return static_cast<float>(sdiv32(s + m, step)) * slope + (-lo);
            }
            if (!(m < s))
                return 0.0f;
            return static_cast<float>(sdiv32(s - m, step)) * slope + lo;
        }

        void testRamps()
        {
            setup();
            Rng rng(23);
            for (int i = 0; i < 2000; ++i)
            {
                const int32_t x = static_cast<int32_t>(rng.below(256)), m = static_cast<int32_t>(rng.below(255)) - (i & 1 ? 100 : 0);
                int32_t step = static_cast<int32_t>(rng.below(9)) - 3;
                if (step == 0)
                    step = 1;
                const float lo = static_cast<float>(static_cast<int>(rng.below(100)) - 50) * 0.5f, hi = static_cast<float>(static_cast<int>(rng.below(100)) - 50) * 0.25f;
                GA2T_CHECK(fb(Common_RampAboveByte(x, m, step, lo, hi)) == fb(rampAbove(x, m, step, lo, hi)));
                GA2T_CHECK(fb(Common_RampAroundCentre(x, m, step, lo, hi)) == fb(rampCentre(x, m, step, lo, hi)));
            }
            // step 0: a trap at each division reached; LO is -1 for a dividend >= 0, 1 for a negative one. With no call between two
            // traps the runtime keeps the second one's address; the calls that divide once show the first.
            expectReport([&] { GA2T_CHECK(Common_RampAboveByte(5, 1, 0, 0.0f, 1.0f) == 1.0f); }, "",
                         {kAddr_Common_RampAboveByte + 0x44u}, true, __LINE__);
            expectReport([&] { GA2T_CHECK(Common_RampAboveByte(0, 1, 0, 0.0f, 1.0f) == 0.0f); }, "",
                         {kAddr_Common_RampAboveByte + 0x18u}, true, __LINE__);
            expectReport([&] { GA2T_CHECK(Common_RampAroundCentre(5, 1, 0, 0.0f, 1.0f) == -1.0f); }, "",
                         {kAddr_Common_RampAroundCentre + 0x50u}, true, __LINE__);
            expectReport([&] { GA2T_CHECK(Common_RampAroundCentre(200, 1, 0, 0.0f, 1.0f) == 1.0f); }, "",
                         {kAddr_Common_RampAroundCentre + 0x70u}, true, __LINE__);
            expectReport([&] { GA2T_CHECK(Common_RampAroundCentre(0x80, 1, 0, 0.0f, 1.0f) == 0.0f); }, "",
                         {kAddr_Common_RampAroundCentre + 0x20u}, true, __LINE__);
        }

        // ---------------------------------------------------------------------------------------- libgcc

        void testDivisions()
        {
            setup();
            Rng rng(29);
            for (int i = 0; i < 5000; ++i)
            {
                uint64_t n = (static_cast<uint64_t>(rng.next()) << 32) | rng.next();
                uint64_t d = (static_cast<uint64_t>(rng.next()) << 32) | rng.next();
                switch (i & 7) // all the shapes of the original's branches: small / 32-bit / high word set
                {
                case 1: d >>= 32; break;
                case 2: d >>= 48; break;
                case 3: d >>= 56; n >>= 16; break;
                case 4: n >>= 32; d >>= 40; break;
                case 5: d = 1; break;
                case 6: n = ~0ull; d >>= 1; break;
                default: break;
                }
                if (d == 0)
                    d = 3;
                GA2T_CHECK(Libgcc_udivdi3(n, d) == n / d);
                GA2T_CHECK(Libgcc_umoddi3(n, d) == n % d);
            }
            GA2T_CHECK(Libgcc_udivdi3(~0ull, 1) == ~0ull && Libgcc_umoddi3(~0ull, ~0ull) == 0u && Libgcc_udivdi3(5, ~0ull) == 0u);
            // The zero divisor takes the two-word path before BREAK substitutes UINT32_MAX.
            // The stock comparison also checks these results and the guest exception state.
            GA2T_CHECK(Libgcc_udivdi3(7, 0) == 0x100000001ull);
            GA2T_CHECK(Libgcc_umoddi3(7, 0) == 8u);
        }

        // ---------------------------------------------------------------------------------------- node lists and pools

        // item i at kHeap + 0x100 * i, its list link at +0x10; circular list head at obj + 0x50
        void buildList(uint32_t obj, uint32_t count)
        {
            const uint32_t head = obj + 0x50;
            uint32_t prev = head;
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t item = kHeap + 0x100u * i, node = item + 0x10u;
                W32(prev, node);
                W32(item, 0x1000u + i);
                W32(item + 0xc, 0);
                prev = node;
            }
            W32(prev, head);
            W32(obj + 0x58, count);
        }

        void testNodeList()
        {
            setup();
            buildList(kObj, 3);
            for (uint32_t i = 0; i < 3; ++i)
                GA2T_CHECK(Axl_GetListElementWord0(gptr<void>(kObj), i) == 0x1000u + i);
            GA2T_CHECK(Axl_SetListElementWordC(gptr<void>(kObj), 2, 0xabcdu) == 1u);
            GA2T_CHECK(R32(kHeap + 0x200 + 0xc) == 0xabcdu && R32(kHeap + 0x100 + 0xc) == 0u);
            expectReport([&] { GA2T_CHECK(Axl_GetListElementWord0(gptr<void>(kObj), 3) == 0u); }, "E:list:index 3 2;", {}, false, __LINE__);
            expectReport([&] { GA2T_CHECK(Axl_SetListElementWordC(gptr<void>(kObj), 5, 1) == 0u); }, "E:list:index 5 2;", {}, false, __LINE__);
            GA2T_CHECK(R32(kHeap + 0x300 + 0xc) == 0u);
            buildList(kObj, 0); // empty: the head links to itself
            expectReport([&] { GA2T_CHECK(Axl_GetListElementWord0(gptr<void>(kObj), 0) == 0u); }, "E:list:index 0 -1;", {}, false, __LINE__);
            expectReport([&] { GA2T_CHECK(Axl_SetListElementWordC(gptr<void>(kObj), 0, 1) == 0u); }, "E:list:index 0 -1;", {}, false, __LINE__);
        }

        void testPool()
        {
            setup();
            const uint32_t pool = kObj, mem0 = kHeap + 0x1000;
            clear(pool, 0x20);
            AxlFixedMemPool_Init(gptr<void>(pool), mem0, 0x105, 0x20); // 8 blocks (0x105 / 0x20)
            GA2T_CHECK(R32(pool) == mem0 && R32(pool + 4) == 0x20u && R32(pool + 8) == 8u && R32(pool + 0xc) == 8u && R32(pool + 0x14) == 0u);
            GA2T_CHECK(R32(pool + 0x10) == mem0 + 7 * 0x20);
            uint32_t b = R32(pool + 0x10), links = 0;
            while (b != 0 && links < 20)
            {
                ++links;
                b = R32(b);
            }
            GA2T_CHECK(links == 8);
            GA2T_CHECK(AxlFixedMemPool_Alloc(gptr<void>(pool)).addr == mem0 + 7 * 0x20);
            GA2T_CHECK(R32(pool + 0xc) == 7u);
            // the block test
            GA2T_CHECK(AxlFixedMemPool_IsBlock(gptr<void>(pool), mem0) == 1u);
            GA2T_CHECK(AxlFixedMemPool_IsBlock(gptr<void>(pool), mem0 + 0x40) == 1u);
            GA2T_CHECK(AxlFixedMemPool_IsBlock(gptr<void>(pool), mem0 + 0x41) == 0u);
            GA2T_CHECK(AxlFixedMemPool_IsBlock(gptr<void>(pool), mem0 - 0x20) == 0u);
            GA2T_CHECK(AxlFixedMemPool_IsBlock(gptr<void>(pool), mem0 + 8 * 0x20) == 0u);
            GA2T_CHECK(AxlFixedMemPool_IsBlock(gptr<void>(pool), mem0 + 7 * 0x20) == 1u);
            // Free pushes on the list
            const uint32_t head = R32(pool + 0x10);
            AxlFixedMemPool_Free(gptr<void>(pool), gptr<void>(mem0 + 0x40));
            GA2T_CHECK(R32(mem0 + 0x40) == head && R32(pool + 0x10) == mem0 + 0x40 && R32(pool + 0xc) == 8u);
            // not a block: the assertion, then the pointer is pushed all the same
            {
                const uint32_t top = R32(pool + 0x10);
                fp::Machine m;
                AxlFixedMemPool_Free(gptr<void>(pool), gptr<void>(mem0 + 3));
                m.finish();
                GA2T_CHECK(m.out == "A|pool|152|free|isblock;");
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_AxlFixedMemPool_Free + 0x4cu}));
                GA2T_CHECK(R32(mem0 + 3) == top && R32(pool + 0x10) == mem0 + 3 && R32(pool + 0xc) == 9u);
            }
            // the game wrapper: the pool embedded at +0xd4
            const uint32_t obj = kObj + 0x400;
            clear(obj + 0xd4, 0x20);
            AxlFixedMemPool_Init(gptr<void>(obj + 0xd4), mem0 + 0x400, 0x40, 0x10);
            const gptr<void> blk = AxlFixedMemPool_Alloc(gptr<void>(obj + 0xd4));
            GA2T_CHECK(R32(obj + 0xd4 + 0xc) == 3u);
            Game_FreePoolBlockD4(gptr<void>(obj), blk);
            GA2T_CHECK(R32(obj + 0xd4 + 0xc) == 4u && R32(obj + 0xd4 + 0x10) == blk.addr);
            {
                const uint32_t top = R32(obj + 0xd4 + 0x10);
                fp::Machine m;
                Game_FreePoolBlockD4(gptr<void>(obj), gptr<void>(mem0));
                m.finish();
                GA2T_CHECK(m.out == "A|pool|152|free|isblock;");
                GA2T_CHECK((m.breaks == std::vector<uint32_t>{kAddr_AxlFixedMemPool_Free + 0x4cu}));
                GA2T_CHECK(R32(mem0) == top && R32(obj + 0xd4 + 0x10) == mem0 && R32(obj + 0xd4 + 0xc) == 5u);
            }
            // Init asserts: size < 4, misaligned memory or size, total < size; the pool is set up all the same
            {
                struct Bad { uint32_t memory; int32_t total, size, count; const char *text; std::vector<uint32_t> offsets; };
                const Bad bad[] = {{mem0, 0x100, 2, 0x80, "A|pool|72|init|e48;A|pool|74|init|e4a;", {0x7cu, 0xe8u}},
                                   {mem0 + 2, 0x100, 8, 0x20, "A|pool|73|init|e49;", {0xb4u}},
                                   {mem0, 0x100, 6, 42, "A|pool|74|init|e4a;", {0xe8u}},
                                   {mem0, 4, 8, 0, "A|pool|75|init|e4b;", {0x120u}}};
                for (const Bad &c : bad)
                {
                    clear(pool, 0x20);
                    W32(pool + 0x14, 9);
                    clear(mem0, 0x200);
                    std::vector<uint8_t> blocks(0x200, 0);
                    uint32_t head = 0;
                    for (int32_t i = 0; i < c.count; ++i) // the pushes, block by block (they may overlap)
                    {
                        const uint32_t at = c.memory + static_cast<uint32_t>(i * c.size);
                        std::memcpy(blocks.data() + (at - mem0), &head, 4);
                        head = at;
                    }
                    fp::Machine m;
                    AxlFixedMemPool_Init(gptr<void>(pool), c.memory, c.total, c.size);
                    m.finish();
                    std::vector<uint32_t> breaks;
                    for (uint32_t offset : c.offsets)
                        breaks.push_back(kAddr_AxlFixedMemPool_Init + offset);
                    GA2T_CHECK(m.out == c.text);
                    GA2T_CHECK(m.breaks == breaks);
                    GA2T_CHECK(R32(pool) == c.memory && R32(pool + 4) == static_cast<uint32_t>(c.size) &&
                               R32(pool + 8) == static_cast<uint32_t>(c.count) && R32(pool + 0xc) == static_cast<uint32_t>(c.count) &&
                               R32(pool + 0x10) == head && R32(pool + 0x14) == 0u);
                    GA2T_CHECK(std::memcmp(mem(mem0), blocks.data(), blocks.size()) == 0);
                }
            }
            W32(pool + 0x14, 9);
            AxlFixedMemPool_Init(gptr<void>(pool), 0, 0x100, 0x20); // mem 0 clears
            GA2T_CHECK(R32(pool) == 0u && R32(pool + 0x14) == 0u && R32(pool + 8) == 0u && R32(pool + 0xc) == 0u);
        }

        // ---------------------------------------------------------------------------------------- VU0 matrix users

        // out[i] = sum over j of b[i][j] * a.row[j] (the accumulation order of vmulax, vmadday, vmaddaz, vmaddw)
        void modelMul(const float *a, const float *b, float *out)
        {
            for (int i = 0; i < 4; ++i)
                for (int c = 0; c < 4; ++c)
                {
                    float acc = b[i * 4 + 0] * a[0 * 4 + c];
                    acc = acc + b[i * 4 + 1] * a[1 * 4 + c];
                    acc = acc + b[i * 4 + 2] * a[2 * 4 + c];
                    acc = acc + b[i * 4 + 3] * a[3 * 4 + c];
                    out[i * 4 + c] = acc;
                }
        }
        void readMatrix(uint32_t a, float *m)
        {
            for (int i = 0; i < 16; ++i)
                m[i] = RF(a + 4u * static_cast<uint32_t>(i));
        }

        void testFrameWorld()
        {
            setup();
            const uint32_t base = kObj, header = kObj + 0x20, array = kHeap;
            W32(kData_FrameTableOffset_2cf90c, 0x20);
            W32(header, array);
            W32(header + 4, 3);
            for (uint32_t k = 0; k < 3; ++k)
            {
                const uint32_t e = array + 0x90u * k, frame = kHeap + 0x2000u + 0x100u * k;
                W32(e + 4, frame);
                putMatrix(frame + 0x70, static_cast<float>(k + 1));
                putMatrix(e + 0x10, static_cast<float>(2 * k) - 3.0f);
            }
            GA2T_CHECK(Axl_ComputeFrameWorldMatrices(gptr<void>(base)) == 1);
            for (uint32_t k = 0; k < 3; ++k)
            {
                const uint32_t e = array + 0x90u * k, frame = kHeap + 0x2000u + 0x100u * k;
                float a[16], b[16], expect[16], got[16];
                readMatrix(frame + 0x70, a);
                readMatrix(e + 0x10, b);
                modelMul(a, b, expect);
                readMatrix(e + 0x50, got);
                for (int i = 0; i < 16; ++i)
                    GA2T_CHECK(fb(got[i]) == fb(expect[i]));
            }
            // a null frame pointer asserts, and the product takes the matrix at address 0x70
            putMatrix(0x70, 9.0f);
            clear(array + 0x50, 0x40);
            W32(array + 2 * 0x90 + 4, 0);
            expectReport([&] { GA2T_CHECK(Axl_ComputeFrameWorldMatrices(gptr<void>(base)) == 1); }, "A|frame.h|549|world|pFrame;",
                         {kAddr_Axl_ComputeFrameWorldMatrices + 0x7cu}, false, __LINE__);
            for (uint32_t k = 0; k < 3; ++k)
            {
                const uint32_t e = array + 0x90u * k;
                float a[16], b[16], expect[16], got[16];
                readMatrix((k == 2 ? 0u : kHeap + 0x2000u + 0x100u * k) + 0x70u, a);
                readMatrix(e + 0x10, b);
                modelMul(a, b, expect);
                readMatrix(e + 0x50, got);
                for (int i = 0; i < 16; ++i)
                    GA2T_CHECK(fb(got[i]) == fb(expect[i]));
            }
            clear(0x70, 0x40);
            // the entry array overlapping the header: the first product (all zero) clears the count, which ends the loop
            const uint32_t zeroFrame = kHeap + 0x3000u;
            clear(zeroFrame, 0x100);
            W32(header, header - 0x50);
            W32(header - 0x50 + 4, zeroFrame);
            expectReport([&] { GA2T_CHECK(Axl_ComputeFrameWorldMatrices(gptr<void>(base)) == 1); }, "", {}, false, __LINE__);
            GA2T_CHECK(R32(header) == 0u && R32(header + 4) == 0u);
            W32(header + 4, 0);
            W32(header, array);
            GA2T_CHECK(Axl_ComputeFrameWorldMatrices(gptr<void>(base)) == 1);
        }

        void testAtomicDepth()
        {
            setup();
            const uint32_t obj = kObj, model = kHeap, frame = kHeap + 0x400, child = kHeap + 0x800;
            // the matrix: z' = 2 z + 5 w
            const float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 2, 0, 0, 0, 5, 1};
            for (int i = 0; i < 16; ++i)
                WF(kData_Matrix_2cefe0 + 4u * i, m[i]);
            W32(obj + 0x20, frame);
            W32(obj + 0x24, model);
            W32(frame + 0x18, child);
            WF(model + 0x70, 1.0f);
            WF(model + 0x74, 2.0f);
            WF(model + 0x78, 3.0f);
            WF(child + 0x18, 0.5f);
            WF(child + 0x1c, 0.25f);
            WF(child + 0x20, 4.0f);
            // forced flag
            W32(obj + 0x28, 1);
            W32(obj + 0x10, 7);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 1u && RF(obj + 0xc) == 2.0f * 7.0f + 5.0f);
            // not forced: model words +0x14 / +0x18 nonzero: depth 0, flag untouched
            W32(obj + 0x28, 0);
            W32(model + 0x14, 1);
            W32(obj + 0x10, 9);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0xc) == 0u && R32(obj + 0x10) == 9u);
            W32(model + 0x14, 0);
            W32(model + 0x18, 2);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0xc) == 0u && R32(obj + 0x10) == 9u);
            W32(model + 0x18, 0);
            // alpha outside (0, 1): flag 0; with +0xd8 nonzero: depth 0; with +0xd8 zero: depth -1.0
            WF(model + 0xd4, 1.0f);
            W32(model + 0xd8, 1);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 0u && R32(obj + 0xc) == 0u);
            W32(model + 0xd8, 0);
            WF(model + 0xd4, 0.0f);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 0u && R32(obj + 0xc) == 0xbf800000u);
            WF(model + 0xd4, 0.5f);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 1u && R32(obj + 0xc) == 0xbf800000u);
            // alpha in (0, 1) and +0xd8 nonzero: the depth is computed
            W32(model + 0xd8, 5);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 1u && RF(obj + 0xc) == 2.0f * 7.0f + 5.0f);
            // the frame word 0 on the path that reaches it: asserts, then reads the frame at address 0
            W32(obj + 0x20, 0);
            W32(obj + 0x10, 3);
            WF(obj + 0xc, 42.0f);
            W32(0x18, child);
            expectReport([&] { Common_UpdateAtomicDepth(gptr<void>(obj)); }, "A|atomic|614|frame|pFrame;",
                         {kAddr_Common_UpdateAtomicDepth + 0xd8u}, false, __LINE__);
            GA2T_CHECK(R32(obj + 0x10) == 1u && RF(obj + 0xc) == 2.0f * 7.0f + 5.0f);
            W32(0x18, 0);
            // ... but not on a path that returns before it
            WF(model + 0xd4, 2.0f);
            Common_UpdateAtomicDepth(gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 0u && R32(obj + 0xc) == 0u);
            // the flag store aliasing a word read after it (the object's flag word is the model's +0xd8)
            const uint32_t obj2 = model + 0xc8;
            W32(obj2 + 0x20, frame);
            W32(obj2 + 0x24, model);
            W32(obj2 + 0x28, 0);
            W32(model + 0x14, 0);
            W32(model + 0x18, 0);
            WF(model + 0xd4, 0.5f);
            W32(obj2 + 0x10, 5);
            Common_UpdateAtomicDepth(gptr<void>(obj2)); // +0xd8 reads the flag just stored; the depth lands on the alpha
            GA2T_CHECK(R32(obj2 + 0x10) == 1u && RF(obj2 + 0xc) == 2.0f * 7.0f + 5.0f);
            WF(model + 0xd4, 2.0f);
            W32(obj2 + 0x10, 5);
            Common_UpdateAtomicDepth(gptr<void>(obj2));
            GA2T_CHECK(R32(obj2 + 0x10) == 0u && R32(obj2 + 0xc) == 0xbf800000u);
        }

        void testFrameRings()
        {
            setup();
            const uint32_t obj = kObj, out = kOut;
            for (uint32_t k = 0; k < 6; ++k)
                WF(obj + 0xc + 8u * k, 1.0f + static_cast<float>(k));
            Game_BuildRingVertices(gptr<void>(obj), gptr<float>(out));
            const float twoPi = bf(0x40c90fdau);
            for (int ring = 0; ring < 3; ++ring)
                for (int i = 0; i < 7; ++i)
                {
                    const uint32_t v = out + 0x54u * static_cast<uint32_t>(ring) + 12u * static_cast<uint32_t>(i);
                    const float angle = (static_cast<float>(i) / 6.0f) * twoPi;
                    float r = 1.0f + static_cast<float>(i % 6);
                    if (ring == 1)
                        r += 0.5f;
                    if (ring == 2)
                        r -= 0.5f;
                    GA2T_CHECK(fb(RF(v)) == fb(Axl_Sin(angle) * r));
                    GA2T_CHECK(fb(RF(v + 4)) == fb((-Axl_Cos(angle)) * r));
                    GA2T_CHECK(R32(v + 8) == (ring == 0 ? 0x80f0f0f0u : 0x40f0f0f0u));
                }
        }

        // ---------------------------------------------------------------------------------------- heap

        // blocks of 0x10 byte header (+0 previous size, +8 type, +0xc size), data after; types 3 free, 1 end, 2 used
        struct Blk
        {
            uint32_t type, size;
        };
        void buildHeap(uint32_t heap, uint32_t area, const std::vector<Blk> &b, std::vector<uint32_t> &addr)
        {
            W32(heap + 0x20, area);
            uint32_t a = area, prev = 0, total = 0;
            addr.clear();
            for (const Blk &x : b)
            {
                addr.push_back(a);
                W32(a, prev);
                W32(a + 4, 0);
                W32(a + 8, x.type);
                W32(a + 0xc, x.size);
                prev = x.size;
                a += x.size + 0x10u;
                total += x.size + 0x10u;
            }
            W32(heap + 0x24, total);
            W32(heap + 0x28, 0);
        }
        void testHeap()
        {
            setup();
            const uint32_t heap = kObj, area = kHeap;
            std::vector<uint32_t> blk;
            buildHeap(heap, area, {{2, 0x40}, {3, 0x80}, {2, 0x20}, {3, 0x200}, {1, 0}}, blk);
            GA2T_CHECK(Common_CheckHeapBlocks(gptr<void>(heap)) == 0u);
            GA2T_CHECK(Common_CheckHeapBlocks(gptr<void>(0u)) == 0u);
            W32(blk[2], 0x41); // wrong previous size
            GA2T_CHECK(Common_CheckHeapBlocks(gptr<void>(heap)) == 1u);
            W32(blk[2], 0x80);
            W32(blk[3] + 8, 9); // type 9 (>= 4)
            GA2T_CHECK(Common_CheckHeapBlocks(gptr<void>(heap)) == 1u);
            W32(blk[3] + 8, 3);
            GA2T_CHECK(Common_CheckHeapBlocks(gptr<void>(heap)) == 0u);

            // the free block tree: its nodes sit 0x10 bytes into the blocks (+0 parent, +4 left, +8 right, +0xc size)
            const uint32_t root = blk[3] + 0x10, left = blk[1] + 0x10, right = blk[0] + 0x10;
            auto node = [&](uint32_t n, uint32_t parent, uint32_t l, uint32_t r, uint32_t size) {
                W32(n, parent);
                W32(n + 4, l);
                W32(n + 8, r);
                W32(n + 0xc, size);
            };
            node(root, 0, left, right, 0x200);
            node(left, root, 0, 0, 0x80);
            node(right, root, 0, 0, 0x40);
            W32(heap + 0x28, root);
            GA2T_CHECK(Common_CheckHeapTree(gptr<void>(heap), 1) == 0u);
            W32(right, 0x1234); // a wrong parent pointer
            GA2T_CHECK(Common_CheckHeapTree(gptr<void>(heap), 0) == 1u);
            W32(left, 0x1234);
            GA2T_CHECK(Common_CheckHeapTree(gptr<void>(heap), 0) == 2u);
            W32(left, root);
            W32(right, root);
            W32(root, 0x20); // the root's parent must be 0
            GA2T_CHECK(Common_CheckHeapTree(gptr<void>(heap), 0) == 1u);
            W32(root, 0);
            W32(root + 4, left | 8); // a misaligned link
            GA2T_CHECK(Common_CheckHeapTree(gptr<void>(heap), 0) == 1u);
            W32(root + 4, left);
            GA2T_CHECK(Common_CheckHeapTree(gptr<void>(heap), 0) == 0u);

            // the search returns node - 0x10 (the block header): align 0x10 needs no padding here
            // A follows the +4 link, B the +8 link; both keep the last node that fits on the way down
            GA2T_CHECK(Common_HeapFindBlockA(gptr<void>(heap), 0x100, 0x10) == blk[3]); // root fits, the left child (0x80) does not
            GA2T_CHECK(Common_HeapFindBlockB(gptr<void>(heap), 0x100, 0x10) == blk[3]); // root fits, the right child (0x40) does not
            GA2T_CHECK(Common_HeapFindBlockA(gptr<void>(heap), 0x60, 0x10) == blk[1]);  // root, then the left child fits
            GA2T_CHECK(Common_HeapFindBlockB(gptr<void>(heap), 0x60, 0x10) == blk[3]);  // the right child is too small for 0x60
            GA2T_CHECK(Common_HeapFindBlockB(gptr<void>(heap), 0x30, 0x10) == blk[0]);  // the right child fits 0x30
            // the alignment pads the address: an unaligned node needs size + padding (root + 8 -> 8 bytes of padding for align 0x10)
            // no node fits: the block chain is scanned for a free block (type 3) that fits, and the heap is then checked
            node(root, 0, 0, 0, 0x10);
            GA2T_CHECK(Common_HeapFindBlockA(gptr<void>(heap), 0x40, 0x10) == blk[1]);
            GA2T_CHECK(Common_HeapFindBlockB(gptr<void>(heap), 0x100, 0x10) == blk[3]);
            GA2T_CHECK(Common_HeapFindBlockA(gptr<void>(heap), 0x1000, 0x10) == 0u);
            W32(heap + 0x20, 0); // no first block
            GA2T_CHECK(Common_HeapFindBlockA(gptr<void>(heap), 0x40, 0x10) == 0u);
            W32(heap + 0x20, area);
            // an empty tree
            W32(heap + 0x28, 0);
            GA2T_CHECK(Common_HeapFindBlockA(gptr<void>(heap), 0x10, 0x10) == 0u);
            // The empty tree returns before inspecting the divisor.
            GA2T_CHECK(Common_HeapFindBlockA(gptr<void>(heap), 0x10, 0) == 0u);
            GA2T_CHECK(Common_HeapFindBlockB(gptr<void>(heap), 0x10, 0) == 0u);
        }

        // ---------------------------------------------------------------------------------------- texture entries and axo

        void testTextureEntry()
        {
            setup();
            const uint32_t pool = kData_TexPool, mem0 = kHeap;
            clear(pool, 0x20);
            const uint32_t head = kData_NodeList_7fb700;
            W32(head, head);
            W32(head + 4, head);
            AxlFixedMemPool_Init(gptr<void>(pool), mem0, 0x300, 0x60); // 8 entries of 0x60 bytes
            const uint32_t nameAddr = kObj;
            putStr(nameAddr, "texture0");
            const gptr<void> e = Axl_CreateTextureEntry(gptr<const char>(nameAddr), 5, 24, 70, 0x1111, 0x22, 0x3ull);
            GA2T_CHECK(e.addr == mem0 + 7 * 0x60);
            GA2T_CHECK(R8(e.addr + 0x5a) == 3u && getStr(e.addr + 0x34) == "texture0" && R8(e.addr + 0x53) == 0u);
            GA2T_CHECK(R8(e.addr + 0x59) == 1u && R32(e.addr + 0x18) == 1u && R32(e.addr + 0x24) == 0u && R32(e.addr + 0x28) == 0u);
            GA2T_CHECK(R16(e.addr + 0x2c) == 0u && R16(e.addr + 0x2e) == 0u && R32(e.addr + 0x30) == 0u && R8(e.addr + 0x5b) == 0u);
            GA2T_CHECK(R16(e.addr + 0x54) == 24u && R16(e.addr + 0x56) == 70u && R8(e.addr + 0x58) == 5u);
            // size classes: 24 -> 5 (17..32), 70 -> 7 (65..128)
            const uint64_t d0 = 0x1111ull | (3ull << 37) | (5ull << 26) | 0x400000000ull | (0x22ull << 14) | (5ull << 20) | (7ull << 30) | 0x2000000000000000ull;
            GA2T_CHECK(R64(e.addr) == d0);
            GA2T_CHECK(R64(e.addr + 8) == (0x20ull | 0x40ull));
            GA2T_CHECK(R64(e.addr + 0x10) == ((23ull << 14) | (69ull << 34) | 0xaull));
            // linked at the tail of the list
            GA2T_CHECK(R32(head) == e.addr + 0x1c && R32(head + 4) == e.addr + 0x1c && R32(e.addr + 0x1c) == head && R32(e.addr + 0x20) == head);
            // no name
            const gptr<void> e2 = Axl_CreateTextureEntry(gptr<const char>(0u), 1, 3, 1000, 0, 0, 0);
            GA2T_CHECK(R8(e2.addr + 0x34) == 0u && R32(head + 4) == e2.addr + 0x1c && R32(e.addr + 0x1c) == e2.addr + 0x1c);
            GA2T_CHECK(R64(e2.addr) == (0x400000000ull | (2ull << 26) | (1ull << 20) | (10ull << 30) | 0x2000000000000000ull));
            // an empty pool is reported
            clear(pool, 0x20);
            expectReport([&] { GA2T_CHECK(Axl_CreateTextureEntry(gptr<const char>(0u), 1, 3, 1000, 0, 0, 0).addr == 0u); },
                         "E:create:empty;", {}, false, __LINE__);
            GA2T_CHECK(R32(pool + 0xc) == 0u && R32(pool + 0x10) == 0u);
        }

        void testAxo()
        {
            setup();
            // chunk chain: a "TEX " chunk with 3 entries after a dummy chunk
            const uint32_t axo = kObj;
            W32(axo, 0x44414544u); // "DEAD"
            W32(axo + 4, 0x10);
            const uint32_t tex = axo + 0x10 + 0x10;
            W32(tex, 0x20584554u);
            W32(tex + 4, 0x10 + 3 * 0x24);
            W32(tex + 8, 3);
            for (uint32_t i = 0; i < 3; ++i)
            {
                W32(tex + 0x10 + 0x24 * i, 100 + i);
                putStr(tex + 0x14 + 0x24 * i, i == 0 ? "a" : i == 1 ? "bb" : "ccc");
            }
            W32(tex + 0x10 + 3 * 0x24 + 0x10, 0);
            W32(tex + 0x10 + 0x10 + 3 * 0x24, 0x20444e45u); // END
            GA2T_CHECK(AxlAxoGetTextureNum(gptr<void>(axo)) == 3u);
            GA2T_CHECK(AxlAxoGetTextureName(gptr<void>(axo), 1) == tex + 0x14 + 0x24 + 0);
            GA2T_CHECK(AxlAxoGetTextureName(gptr<void>(axo), 3) == 0u);
            GA2T_CHECK(AxlAxoGetTextureNameByTextureId(gptr<void>(axo), 102) == tex + 0x14 + 0x48);
            GA2T_CHECK(AxlAxoGetTextureNameByTextureId(gptr<void>(axo), 7) == 0u);
            // a null model asserts and the chunk search goes on at address 0
            clear(0, 0x40);
            W32(0, 0x20444e45u); // END
            expectReport([&] { GA2T_CHECK(AxlAxoGetTextureNum(gptr<void>(0u)) == 0u); }, "A|axo|328|num|model;",
                         {kAddr_AxlAxoGetTextureNum + 0x3cu}, false, __LINE__);
            expectReport([&] { GA2T_CHECK(AxlAxoGetTextureName(gptr<void>(0u), 0) == 0u); }, "A|axo|355|name|model;",
                         {kAddr_AxlAxoGetTextureName + 0x44u}, false, __LINE__);
            expectReport([&] { GA2T_CHECK(AxlAxoGetTextureNameByTextureId(gptr<void>(0u), 0) == 0u); }, "A|axo|383|byid|model;",
                         {kAddr_AxlAxoGetTextureNameByTextureId + 0x44u}, false, __LINE__);
            // no TEX chunk: 0
            W32(tex, 0x20444e45u);
            GA2T_CHECK(AxlAxoGetTextureNum(gptr<void>(axo)) == 0u && AxlAxoGetTextureName(gptr<void>(axo), 0) == 0u);
            GA2T_CHECK(AxlAxoGetTextureNameByTextureId(gptr<void>(axo), 100) == 0u);

            // AxlAxoCheckAxoModel
            const uint32_t model = kObj + 0x1000;
            W32(model, 0x4f464e49u);
            W32(model + 0x10, 0x5f4f5841u);
            W32(model + 0x14, 11);
            W32(model + 0x18, 22);
            W32(model + 0x1c, 33);
            GA2T_CHECK(AxlAxoCheckAxoModel(gptr<void>(model), gptr<uint32_t>(kOut), gptr<uint32_t>(kOut + 4), gptr<uint32_t>(kOut + 8)) == 1u);
            GA2T_CHECK(R32(kOut) == 11u && R32(kOut + 4) == 22u && R32(kOut + 8) == 33u);
            clear(kOut, 16);
            GA2T_CHECK(AxlAxoCheckAxoModel(gptr<void>(model), gptr<uint32_t>(0u), gptr<uint32_t>(kOut + 4), gptr<uint32_t>(0u)) == 1u);
            GA2T_CHECK(R32(kOut) == 0u && R32(kOut + 4) == 22u && R32(kOut + 8) == 0u);
            W32(model + 0x10, 1);
            GA2T_CHECK(AxlAxoCheckAxoModel(gptr<void>(model), gptr<uint32_t>(kOut), gptr<uint32_t>(0u), gptr<uint32_t>(0u)) == 0u);
            W32(model, 1);
            GA2T_CHECK(AxlAxoCheckAxoModel(gptr<void>(model), gptr<uint32_t>(kOut), gptr<uint32_t>(0u), gptr<uint32_t>(0u)) == 0u);
            clear(0, 0x40);
            W32(0, 0x4f464e49u);
            W32(0x10, 0x5f4f5841u);
            W32(0x14, 44);
            expectReport(
                [&] {
                    GA2T_CHECK(AxlAxoCheckAxoModel(gptr<void>(0u), gptr<uint32_t>(kOut), gptr<uint32_t>(0u), gptr<uint32_t>(0u)) == 1u);
                },
                "A|axo|50|check|model;", {kAddr_AxlAxoCheckAxoModel + 0x54u}, false, __LINE__);
            GA2T_CHECK(R32(kOut) == 44u);
            clear(0, 0x40);
            // an output aliasing a later source word: the stores follow the original's order
            W32(model, 0x4f464e49u);
            W32(model + 0x10, 0x5f4f5841u);
            AxlAxoCheckAxoModel(gptr<void>(model), gptr<uint32_t>(model + 0x18), gptr<uint32_t>(kOut), gptr<uint32_t>(kOut + 4));
            GA2T_CHECK(R32(model + 0x18) == 11u && R32(kOut) == 11u && R32(kOut + 4) == 33u);
        }

        void testMotionAndClump()
        {
            setup();
            // AxlAnimSetMotionData
            const uint32_t anim = kObj, data = kHeap;
            W32(data + 0x10, 0x5f544d41u);
            W32(data + 0x14, 1);
            W32(anim + 0x1c, 0x77);
            AxlAnimSetMotionData(gptr<void>(anim), gptr<void>(data));
            GA2T_CHECK(R32(anim + 0x1c) == data);
            const auto motion = [&](uint32_t a) { AxlAnimSetMotionData(gptr<void>(a), gptr<void>(data)); };
            W32(data + 0x14, 2);
            W32(anim + 0x1c, 0x77);
            expectReport([&] { motion(anim); }, "W:setmotion:version 2 1;", {}, false, __LINE__);
            GA2T_CHECK(R32(anim + 0x1c) == 0u);
            W32(data + 0x14, 1);
            W32(data + 0x10, 0);
            W32(anim + 0x1c, 0x77);
            expectReport([&] { motion(anim); }, "W:setmotion:tag;", {}, false, __LINE__);
            GA2T_CHECK(R32(anim + 0x1c) == 0u);
            // the clearing store on the tag word: the tag reads as 0
            W32(data + 0x10, 0x5f544d41u);
            expectReport([&] { motion(data + 0x10 - 0x1c); }, "W:setmotion:tag;", {}, false, __LINE__);
            GA2T_CHECK(R32(data + 0x10) == 0u);

            // Axl_CalcClumpSize
            const uint32_t clump = kObj + 0x100, entries = kHeap + 0x1000;
            W32(clump + 8, 5);
            W32(clump + 0x10, entries);
            W32(clump + 0x14, 3);
            W32(entries + 0x58, 10);
            W32(entries + 0x80 + 0x58, 20);
            W32(entries + 0x100 + 0x58, 30);
            const uint32_t expect = (((5u * 5u) + 3u * 2u + 60u * 8u) << 4) + 0x20u;
            GA2T_CHECK(Axl_CalcClumpSize(gptr<void>(clump)) == expect);
            W32(clump + 0x14, 0);
            GA2T_CHECK(Axl_CalcClumpSize(gptr<void>(clump)) == (((5u * 5u)) << 4) + 0x20u);
            W32(clump + 0x14, 3);
            W32(clump + 0x10, 0);
            // a null entry array asserts on every pass and reads from address 0
            W32(0x58, 1);
            W32(0xd8, 2);
            W32(0x158, 3);
            const std::string top = "A|clump|469|mattex|top;";
            const uint32_t topBreak = kAddr_Axl_CalcClumpSize + 0xacu;
            expectReport([&] { GA2T_CHECK(Axl_CalcClumpSize(gptr<void>(clump)) == (((5u * 5u) + 3u * 2u + 6u * 8u) << 4) + 0x20u); },
                         top + top + top, {topBreak, topBreak, topBreak}, false, __LINE__);
            // a null clump: its words are those at address 0
            W32(8, 5);
            W32(0x10, entries);
            W32(0x14, 1);
            expectReport([&] { GA2T_CHECK(Axl_CalcClumpSize(gptr<void>(0u)) == (((5u * 5u) + 2u + 10u * 8u) << 4) + 0x20u); },
                         "A|clump|468|mattex|pClump;", {kAddr_Axl_CalcClumpSize + 0x7cu}, false, __LINE__);
            clear(0, 0x200);
            W32(clump + 0x14, 0);
            GA2T_CHECK(Axl_CalcClumpSize(gptr<void>(clump)) == (((5u * 5u)) << 4) + 0x20u); // no entries: the array is not looked at

            // AxlTexMgrSetTextureAllocator
            const uint32_t blockT = kData_BlockTable_7f96e8, d = kObj + 0x400;
            W32(blockT, 0);
            W32(blockT + 0x202c, 0);
            W32(d, 1);
            W32(d + 4, 2);
            W32(d + 8, 3);
            GA2T_CHECK(AxlTexMgrSetTextureAllocator(gptr<void>(d)) == 1u);
            GA2T_CHECK(R32(blockT + 0x2020) == 1u && R32(blockT + 0x2024) == 2u && R32(blockT + 0x2028) == 3u);
            W32(blockT + 0x2028, 9);
            GA2T_CHECK(AxlTexMgrSetTextureAllocator(gptr<void>(0u)) == 1u);
            GA2T_CHECK(R32(blockT + 0x2020) == 0u && R32(blockT + 0x2024) == 0u && R32(blockT + 0x2028) == 0u);
            W32(blockT, 1);
            const auto refused = [&](const char *text) {
                expectReport([&] { GA2T_CHECK(AxlTexMgrSetTextureAllocator(gptr<void>(d)) == 0u); }, text, {}, false, __LINE__);
                GA2T_CHECK(R32(blockT + 0x2020) == 0u && R32(blockT + 0x2024) == 0u && R32(blockT + 0x2028) == 0u);
            };
            refused("E:setalloc:state;");
            W32(blockT, 0);
            W32(blockT + 0x202c, 4);
            refused("E:setalloc:used 4;");
            W32(blockT + 0x202c, 0xffffffffu);
            refused("E:setalloc:negative -1;");
            W32(blockT + 0x202c, 0);
        }

        // ---------------------------------------------------------------------------------------- multistream

        void testMsFile()
        {
            setup();
            const uint32_t table = kHeap;
            W32(kData_MsFileBlock_7f6400 + 0x1a8, table);
            W32(kData_MsFileBlock_7f6400 + 0x1ac, 4);
            for (uint32_t i = 0; i < 4; ++i)
            {
                const uint32_t e = table + 0xb8u * i;
                const uint32_t handle = 0x30000u + i;
                W32(e + 0x84, handle);
                W32(e + 0x80, i + 1); // states 1..4
                W32(e + 0x8c, 1000 + i);
            }
            const uint32_t status[4] = {3, 1, 2, 4};
            for (uint32_t i = 0; i < 4; ++i)
            {
                const uint32_t handle = 0x30000u + i;
                GA2T_CHECK(AxlMsFileGetStatus(handle) == status[i]);
                GA2T_CHECK(AxlMsFileGetFileId(handle) == (i == 2 ? (0x10000000u | i) : 0xffffffffu));
                GA2T_CHECK(AxlMsFileGetSize(handle) == (i >= 2 ? 1000 + i : 0u));
                GA2T_CHECK(AxlMsFileGetInfo(handle) == (i >= 2 ? table + 0xb8u * i + 0x88u : 0u));
            }
            // unknown handles: status 0, the others report the error
            GA2T_CHECK(AxlMsFileGetStatus(0x30009u) == 0u);
            GA2T_CHECK(AxlMsFileGetStatus(0x30000u + 0x10000u) == 0u); // right index, wrong generation
            expectReport([&] { GA2T_CHECK(AxlMsFileGetFileId(0x30009u) == 0xffffffffu); }, "E:id:bad 196617;", {}, false, __LINE__);
            expectReport([&] { GA2T_CHECK(AxlMsFileGetSize(0x30009u) == 0u); }, "E:size:bad 196617;", {}, false, __LINE__);
            expectReport([&] { GA2T_CHECK(AxlMsFileGetInfo(0x30009u) == 0u); }, "E:info:bad 196617;", {}, false, __LINE__);
            // a state outside 1..4 asserts in GetStatus
            for (const uint32_t state : {0u, 9u})
            {
                W32(table + 0x80, state);
                expectReport([&] { GA2T_CHECK(AxlMsFileGetStatus(0x30000u) == 0u); }, "A|ms|1507|status|state;",
                             {kAddr_AxlMsFileGetStatus + 0xc4u}, false, __LINE__);
            }
        }

        void testMsQueue()
        {
            setup();
            GA2T_CHECK(Axl_QueueStorageBytes(0x124, 0x20, 4) == 0x2600);
            GA2T_CHECK(Axl_QueueStorageBytes(0x124, 0x20, 0) == 0x2600);
            GA2T_CHECK(Axl_QueueStorageBytes(100, 3, 16) == static_cast<int32_t>(((100 + 15) / 16 + (16 + 11) / 16) * 16 * 3));
            const uint32_t q = kObj, buf = kHeap;
            Axl_InitMsQueue(gptr<void>(q), gptr<void>(buf), 0x124, 3, 4, 10);
            const uint32_t a = 4, t3 = (a + 11) / a, entryBytes = ((a + 11) / a) * a, stride = ((0x124 + a - 1) / a + t3) * a;
            GA2T_CHECK(R32(q) == buf && R32(q + 4) == 0u && R32(q + 8) == 3u && R32(q + 0xc) == 0x124u && R32(q + 0x10) == entryBytes &&
                       R32(q + 0x14) == stride && R32(q + 0x18) == 10u);
            GA2T_CHECK(R32(q + 0x24) == q + 0x24 && R32(q + 0x28) == q + 0x24); // the first (empty) list
            for (uint32_t i = 0; i < 3; ++i)
            {
                const uint32_t e = buf + stride * i;
                GA2T_CHECK(R32(e + 8) == ((1u << 10) | i));
                GA2T_CHECK(R32(e) == (i == 2 ? q + 0x1c : buf + stride * (i + 1))); // each entry links to the next, the last to the head
                GA2T_CHECK(R32(e + 4) == (i == 0 ? q + 0x1c : buf + stride * (i - 1)));
            }
            GA2T_CHECK(R32(q + 0x20) == buf + stride * 2 && R32(q + 0x1c) == buf);
            GA2T_CHECK(R32(buf + stride * 2) == q + 0x1c);
            // align 0: the trap, the divisions by 4 in its place, and a zero entry size at +0x10
            clear(q, 0x30);
            clear(buf, stride * 3);
            expectReport([&] { Axl_InitMsQueue(gptr<void>(q), gptr<void>(buf), 0x124, 3, 0, 10); }, "", {kAddr_Axl_InitMsQueue + 0x38u},
                         true, __LINE__);
            GA2T_CHECK(R32(q) == buf && R32(q + 8) == 3u && R32(q + 0x10) == 0u && R32(q + 0x14) == stride && R32(q + 0x18) == 10u);
            GA2T_CHECK(R32(q + 0x20) == buf + stride * 2 && R32(q + 0x1c) == buf && R32(buf + stride * 2) == q + 0x1c);
            // count 0: only the control block
            clear(q, 0x30);
            Axl_InitMsQueue(gptr<void>(q), gptr<void>(buf), 0x10, 0, 8, 2);
            GA2T_CHECK(R32(q + 8) == 0u && R32(q + 0x1c) == q + 0x1c && R32(q + 0x20) == q + 0x1c);
            // the audio queue
            clear(kData_MsAudioQueue_7f65f0, 0x30);
            AxlMsAudioInit();
            GA2T_CHECK(R32(kData_MsAudioQueue_7f65f0) == kData_MsAudioQueueBuffer_7f6620 && R32(kData_MsAudioQueue_7f65f0 + 8) == 0x20u);
            GA2T_CHECK(R32(kData_MsAudioQueue_7f65f0 + 0xc) == 0x124u && R32(kData_MsAudioQueue_7f65f0 + 0x14) == 0x130u);
        }

        // ---------------------------------------------------------------------------------------- strips, atomic obj, path, display block

        void testStrip()
        {
            setup();
            const uint32_t rec = kObj, desc = kOut;
            W32(desc + 0x18, 0x100); // n = 4
            W32(desc + 0xc, 9);
            W32(desc + 8, 3);
            W16(desc + 0x1c, 0x21);
            for (uint32_t i = 0; i < 4 * 0x50; i += 8)
                W64(rec + i, 0x123456789abcdef0ull + i);
            GA2T_CHECK(Axl_FillStripRecords(gptr<void>(rec), gptr<void>(desc)) == 20);
            for (uint32_t i = 0; i < 4; ++i)
            {
                const uint32_t r = rec + 0x50u * i, step = 3u << 6;
                const uint32_t q0 = (step * i) / 0x100u, q1 = (step * (i + 1)) / 0x100u;
                GA2T_CHECK(R64(r + 8) == 8u);
                const uint64_t w0 = (static_cast<uint64_t>(q0) << 4) | (static_cast<uint64_t>(8) << 34) | (static_cast<uint64_t>(q1 - 1) << 14) | 10u;
                GA2T_CHECK(R64(r) == w0);
                GA2T_CHECK(R64(r + 0x18) == 3u && R64(r + 0x38) == 3u && R64(r + 0x28) == 5u && R64(r + 0x48) == 5u);
                const uint64_t old10 = 0x123456789abcdef0ull + 0x50u * i + 0x10;
                GA2T_CHECK(R64(r + 0x10) == ((((old10 & 0xffffffffffffc000ull) | ((q0 * 16 + 8) & 0x3fff)) & 0xffffffffc000ffffull) | 0x80000ull));
                const uint64_t old30 = 0x123456789abcdef0ull + 0x50u * i + 0x30;
                GA2T_CHECK(R64(r + 0x30) == ((((old30 & 0xffffffffffffc000ull) | ((q1 * 16 + 8) & 0x3fff)) & 0xffffffffc000ffffull) | (static_cast<uint64_t>((9u * 16 + 8) & 0x3fff) << 16)));
                GA2T_CHECK(R16(r + 0x20) == ((i << 10) & 0xffff) && R16(r + 0x40) == (((i + 1) << 10) & 0xffff) && R16(r + 0x42) == ((0x21u << 4) & 0xffff));
                GA2T_CHECK(R16(r + 0x22) == 0u && R32(r + 0x24) == 0u && R32(r + 0x44) == 0u);
            }
            W32(desc + 0x18, 0x20); // n = 0
            GA2T_CHECK(Axl_FillStripRecords(gptr<void>(rec), gptr<void>(desc)) == 0);
        }

        std::string refPiece(const std::string &s, size_t a, size_t b) { return s.substr(a, b - a); }

        void testPath()
        {
            setup();
            const uint32_t src = kObj, drive = kOut, dir = kOut + 0x100, name = kOut + 0x200, ext = kOut + 0x300, ver = kOut + 0x400;
            struct Case
            {
                std::string path;
            };
            const std::vector<std::string> paths = {"C:/a/b/file.txt", "a\\b\\c.dat;1", "x.bin", "dir/sub/name.ext;1", "D:file.tar.gz", "/root/name.e", "noext", "a/b/", ""};
            for (const std::string &p : paths)
            {
                putStr(src, p);
                for (int rounds = 0; rounds < 2; ++rounds)
                {
                    const int32_t n = rounds == 0 ? 64 : 4;
                    clear(kOut, 0x500);
                    // reference
                    size_t d = 0;
                    if (!p.empty() && p[0] == ':')
                        d = 1;
                    else if (!p.empty() && p[0] != '/' && p[0] != '\\')
                        for (size_t i = 1; i < p.size() && p[i] != '/' && p[i] != '\\'; ++i)
                            if (p[i] == ':')
                            {
                                d = i + 1;
                                break;
                            }
                    size_t sl = p.rfind('/');
                    if (sl == std::string::npos)
                        sl = p.rfind('\\');
                    const size_t ns = sl == std::string::npos ? d : sl + 1;
                    size_t dot = std::string::npos;
                    for (size_t i = ns; i < p.size(); ++i)
                        if (p[i] == '.')
                            dot = i;
                    const size_t es = dot == std::string::npos ? p.size() : dot;
                    const bool semi = p.size() >= 2 && p[p.size() - 2] == ';' && p[p.size() - 1] == '1';
                    const size_t ee = semi ? p.size() - 2 : p.size();
                    const bool extOk = ee >= es;
                    if (!extOk)
                    {
                        fp::Machine m;
                        m.stopAtPrint = true;
                        bool stopped = false;
                        try
                        {
                            Axl_SplitPathParts(gptr<const char>(src), gptr<char>(drive), gptr<char>(dir), gptr<char>(name), gptr<char>(ext), gptr<char>(ver), n);
                        }
                        catch (const fp::Stopped &)
                        {
                            stopped = true;
                        }
                        GA2T_CHECK(stopped && m.out == "A|path|120|copy|len;");
                        continue;
                    }
                    const int32_t r = Axl_SplitPathParts(gptr<const char>(src), gptr<char>(drive), gptr<char>(dir), gptr<char>(name), gptr<char>(ext), gptr<char>(ver), n);
                    auto cut = [&](const std::string &s) { return s.size() < static_cast<size_t>(n) ? s : s.substr(0, static_cast<size_t>(n) - 1); };
                    const std::string pd = refPiece(p, 0, d), pdir = refPiece(p, d, ns), pn = refPiece(p, ns, es), pe = refPiece(p, es, ee), pv = refPiece(p, ee, p.size());
                    GA2T_CHECK(getStr(drive) == cut(pd));
                    GA2T_CHECK(getStr(dir) == cut(pdir));
                    GA2T_CHECK(getStr(name) == cut(pn));
                    GA2T_CHECK(getStr(ext) == cut(pe));
                    GA2T_CHECK(getStr(ver) == (pv.size() < 3 ? pv : pv.substr(0, 2)));
                    const bool fits = pd.size() < static_cast<size_t>(n) && pdir.size() < static_cast<size_t>(n) && pn.size() < static_cast<size_t>(n) && pe.size() < static_cast<size_t>(n);
                    GA2T_CHECK(r == (fits ? 1 : 0));
                }
            }
            // n <= 0 and n == 1
            putStr(src, "a/b");
            W8(drive, 'x');
            GA2T_CHECK(Axl_SplitPathParts(gptr<const char>(src), gptr<char>(drive), gptr<char>(dir), gptr<char>(name), gptr<char>(ext), gptr<char>(ver), 0) == 0);
            GA2T_CHECK(R8(drive) == 'x');
            GA2T_CHECK(Axl_SplitPathParts(gptr<const char>(src), gptr<char>(drive), gptr<char>(dir), gptr<char>(name), gptr<char>(ext), gptr<char>(ver), 1) == 0);
            GA2T_CHECK(R8(drive) == 0u);
            // a ";1" suffix without a '.' asserts only when the extension is requested. The original then copies with length -2
            // (some 4 GiB of zeros), so the test stops at the assertion's printf: the pieces before the extension are written.
            putStr(src, "name;1");
            clear(kOut, 0x500);
            W8(drive, 'x');
            W8(ext, 'y');
            {
                fp::Machine m;
                m.stopAtPrint = true;
                bool stopped = false;
                try
                {
                    Axl_SplitPathParts(gptr<const char>(src), gptr<char>(drive), gptr<char>(dir), gptr<char>(name), gptr<char>(ext), gptr<char>(ver), 16);
                }
                catch (const fp::Stopped &)
                {
                    stopped = true;
                }
                GA2T_CHECK(stopped && m.out == "A|path|120|copy|len;");
                GA2T_CHECK(R8(drive) == 0u && getStr(name) == "name;1" && R8(ext) == 'y');
            }
            GA2T_CHECK(Axl_SplitPathParts(gptr<const char>(src), gptr<char>(drive), gptr<char>(dir), gptr<char>(name), gptr<char>(0u), gptr<char>(ver), 16) == 1);
        }

        void testComplexCtor()
        {
            setup();
            const uint32_t self = kObj, owner = kHeap, mid = kHeap + 0x100, inner = kHeap + 0x200;
            W32(owner + 0x10, mid);
            W32(mid + 4, 0);
            struct Case
            {
                int32_t value;
                uint32_t w10, w28, w30;
            };
            const Case cases[] = {{0, 0, 0, 0}, {-5, 0, 0, 0}, {10000, 1, 1, 1}, {20000, 1, 1, 2}, {30000, 1, 1, 0x77}, {10000 + 100000, 0, 0, 0}, {123456, 1, 1, 3 /* digit 3 */}, {212345, 1, 1, 1}};
            (void)inner;
            for (const Case &c : cases)
            {
                W32(mid + 4, static_cast<uint32_t>(c.value));
                W32(self + 0x30, 0x77);
                for (uint32_t i = 0; i < 0x30; i += 4)
                    W32(self + i, 0xdddddddd);
                CAtomicObj_CAtomicObj(gptr<void>(self), 0xaaaa, owner);
                GA2T_CHECK(R32(self) == 2u && R32(self + 4) == 0u && R32(self + 8) == 0u && R32(self + 0xc) == 0u && R32(self + 0x1c) == kData_Vtbl_CAtomicObj);
                GA2T_CHECK(R32(self + 0x24) == 0xaaaau && R32(self + 0x20) == owner && R32(self + 0x14) == 0u && R32(self + 0x18) == 0u && R32(self + 0x2c) == 0u);
                const int32_t v = c.value;
                const int32_t digit = v / 10000 - (v / 100000) * 10;
                if (v <= 0 || digit <= 0)
                {
                    GA2T_CHECK(R32(self + 0x10) == 0u && R32(self + 0x28) == 0u && R32(self + 0x30) == 0u);
                }
                else
                {
                    GA2T_CHECK(R32(self + 0x10) == 1u && R32(self + 0x28) == 1u);
                    GA2T_CHECK(R32(self + 0x30) == ((digit == 1 || digit == 2) ? static_cast<uint32_t>(digit) : 0x77u));
                }
            }
            // a2 == 0: nothing else is touched
            W32(self + 0x30, 0x77);
            CAtomicObj_CAtomicObj(gptr<void>(self), 5, 0);
            GA2T_CHECK(R32(self + 0x30) == 0x77u && R32(self + 0x10) == 0u && R32(self + 0x20) == 0u);
        }

        void testFrameUpdates()
        {
            setup();
            // C04886 with no frames and no groups only checks its header
            const uint32_t clump = kObj, H = kHeap, dst = kHeap + 0x400;
            W32(clump + 0xc, H);
            W16(clump + 8, 0);
            W16(clump + 0xa, 0);
            W32(H + 4, dst);
            W32(H + 8, 0x1234);
            Axl_UpdateClumpFrames(gptr<void>(clump));
            // the header words are asserted non-null, one by one
            const auto update = [&] { Axl_UpdateClumpFrames(gptr<void>(clump)); };
            W32(H + 8, 0);
            expectReport(update, "M|clump|453|getframe|frameidx;fidx 0 0;nl;", {kAddr_Axl_UpdateClumpFrames + 0xf8u}, false, __LINE__);
            W32(H + 8, 0x1234);
            W32(H + 4, 0);
            expectReport(update, "A|clump|452|getframe|frametop;", {kAddr_Axl_UpdateClumpFrames + 0xa0u}, false, __LINE__);
            W32(H + 4, dst);
            W32(clump + 0xc, 0);
            W32(4, dst);
            W32(8, 1);
            expectReport(update, "A|clump|451|getframe|pClump;", {kAddr_Axl_UpdateClumpFrames + 0x68u}, false, __LINE__);
            W32(4, 0);
            W32(8, 0);
            W32(clump + 0xc, H);

            // one frame (flag bit 0 clear): dst + 0x30 = (QuatToMatrix(frame + 0x40) * scale) + translation, dst + 0xb0 = word +4
            const uint32_t frame = kHeap + 0x1000;
            W16(clump + 8, 1);
            W32(clump + 0x14, frame);
            W32(frame, 0);
            W32(frame + 4, 0x5151);
            WF(frame + 0x10, 1.0f);
            WF(frame + 0x14, 2.0f);
            WF(frame + 0x18, 3.0f);
            WF(frame + 0x1c, 1.0f);
            WF(frame + 0x30, 2.0f);
            WF(frame + 0x34, 3.0f);
            WF(frame + 0x38, 4.0f);
            WF(frame + 0x40, 0.0f);
            WF(frame + 0x44, 0.0f);
            WF(frame + 0x48, 0.0f);
            WF(frame + 0x4c, 1.0f);
            Axl_UpdateClumpFrames(gptr<void>(clump));
            // the model: the same natives the original calls
            {
                const uint32_t m = kOut, s = kOut + 0x40, q = kOut + 0x80, prod = kOut + 0xc0, expect = kOut + 0x100;
                sceVu0UnitMatrix(gptr<float>(s));
                sceVu0UnitMatrix(gptr<float>(q));
                W32(s, R32(frame + 0x30));
                W32(s + 0x14, R32(frame + 0x34));
                W32(s + 0x28, R32(frame + 0x38));
                Axl_QuatToMatrix(gptr<float>(q), gptr<float>(frame + 0x40));
                sceVu0MulMatrix(gptr<float>(prod), gptr<float>(q), gptr<float>(s));
                sceVu0TransMatrix(gptr<float>(expect), gptr<float>(prod), gptr<float>(frame + 0x10));
                (void)m;
                for (uint32_t i = 0; i < 16; ++i)
                    GA2T_CHECK(R32(dst + 0x30 + 4 * i) == R32(expect + 4 * i));
                GA2T_CHECK(R32(dst + 0xb0) == 0x5151u);
            }
            // a frame with bit 0 set is skipped
            W32(frame, 1);
            clear(dst + 0x30, 0x40);
            Axl_UpdateClumpFrames(gptr<void>(clump));
            GA2T_CHECK(R32(dst + 0x30) == 0u);

            // groups: a missing group array asserts after loop 1; the group record is then the one at address 0
            const uint32_t g = kHeap + 0x2000, record = kHeap + 0x3000;
            W16(clump + 8, 1);
            W32(frame, 0);
            W16(clump + 0xa, 1);
            W32(clump + 0x18, g);
            clear(g, 0x20);
            W32(g, 0x66);
            clear(0, 0x80);
            W32(H + 0x10, 0);
            W32(H + 0x14, 4);
            W32(dst + 0xb0, 0);
            expectReport(update, "A|clump|469|mattex|top;", {kAddr_Axl_UpdateClumpFrames + 0x2c8u}, false, __LINE__);
            GA2T_CHECK(R32(dst + 0xb0) == 0x5151u && R32(0x10) == 0x66u);
            clear(0, 0x80);
            // a group index not below the header's count asserts and the group is still processed
            clear(record, 0x80);
            W32(H + 0x10, record);
            W32(H + 0x14, 0);
            expectReport(update, "M|clump|470|mattex|index;idx 0 0;nl;", {kAddr_Axl_UpdateClumpFrames + 0x324u}, false, __LINE__);
            GA2T_CHECK(R32(record + 0x10) == 0x66u);
            W32(H + 0x14, 1);
            // an empty group (no elements) copies its quadword
            W32(g + 0x10, 0);
            W32(g, 0x11);
            W32(g + 4, 0x22);
            W32(g + 8, 0x33);
            W32(g + 12, 0x44);
            Axl_UpdateClumpFrames(gptr<void>(clump));
            GA2T_CHECK(R32(kHeap + 0x3000 + 0x10) == 0x11u && R32(kHeap + 0x3000 + 0x1c) == 0x44u);
            // an element whose list (at record + 0x50) is empty is reported; its matrix is stored all the same
            const uint32_t element = kHeap + 0x4000;
            W32(g + 0x10, 1);
            W32(g + 0x14, element);
            W32(kHeap + 0x3000 + 0x50, kHeap + 0x3000 + 0x50);
            W32(kHeap + 0x3000 + 0x58, 0);
            clear(element, 0x40);
            std::memset(mem(element + 0x40), 0x5a, 0x40);
            expectReport(update, "E:list:index 0 -1;", {}, false, __LINE__);
            GA2T_CHECK(R32(element + 0x40) != 0x5a5a5a5au && R32(element + 0x7c) != 0x5a5a5a5au);

            // C00643: an object with no clump words does nothing; a null object too
            const uint32_t X = kObj + 0x800;
            Common_UpdateObjectFrames(gptr<void>(0u));
            W32(X + 4, clump);
            W32(X + 8, 0);
            Common_UpdateObjectFrames(gptr<void>(X));
            // one node: +4 destination frame record, +0xc source frame; loop 1 as the clump's
            const uint32_t node = kHeap + 0x5000, dst2 = kHeap + 0x5400;
            W32(X + 8, node);
            W32(node + 4, dst2);
            W32(node + 0xc, frame);
            W32(node + 0x18, 0);
            W32(frame, 0);
            W16(clump + 0xa, 0);
            W16(clump + 8, 1);
            Common_UpdateObjectFrames(gptr<void>(X));
            GA2T_CHECK(R32(dst2 + 0xb0) == 0x5151u);
            // a group whose element list is empty is reported; the element matrix is stored all the same
            W16(clump + 0xa, 1);
            W32(node + 8, kHeap + 0x6000);
            W32(node + 0x10, g);
            W32(node + 0x14, kHeap + 0x4000);
            // A zero element count still leaves the copied quadword in t9.
            W32(g + 0x10, 0);
            ::ga2::setGpr128(25, _mm_setzero_si128());
            Common_UpdateObjectFrames(gptr<void>(X));
            GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi32(::ga2::gpr128(25), _mm_set_epi32(0x44, 0x33, 0x22, 0x11))) == 0xffff);
            W32(g + 0x10, 1);
            W32(kHeap + 0x6000 + 0x50, kHeap + 0x6000 + 0x50);
            W32(kHeap + 0x6000 + 0x58, 0);
            std::memset(mem(kHeap + 0x4000 + 0x40), 0x5a, 0x40);
            expectReport([&] { Common_UpdateObjectFrames(gptr<void>(X)); }, "E:list:index 0 -1;", {}, false, __LINE__);
            GA2T_CHECK(R32(kHeap + 0x4000 + 0x40) != 0x5a5a5a5au && R32(kHeap + 0x4000 + 0x7c) != 0x5a5a5a5au);
        }
    } // namespace

    int runN6F()
    {
        installArena();
        const int before = counters().failures;
        testChannelKey();
        testRings();
        testFillWrap();
        testPlugInTable();
        testSplitWindow();
        testRegionAlign();
        testRamps();
        testDivisions();
        testNodeList();
        testPool();
        testFrameWorld();
        testAtomicDepth();
        testFrameRings();
        testHeap();
        testTextureEntry();
        testAxo();
        testMotionAndClump();
        testMsFile();
        testMsQueue();
        testStrip();
        testPath();
        testComplexCtor();
        testFrameUpdates();
        return counters().failures - before;
    }
} // namespace tests
GA2_END_DISC_NS
