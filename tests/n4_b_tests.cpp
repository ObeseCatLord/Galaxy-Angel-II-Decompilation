// Art-free tests of the N4 batch, group B (compiled once per disc): the size tree and the queue insert against
// invariants and a list model, the text helpers against independently written models (Shift-JIS rules, a small line
// parser), the float helpers against hand-computed values and the images' state machines on synthetic objects.
// The real check against the original code is the lockstep harness (L1).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_b.h"
#include "ga2/fpu.h"
#include "test_support.h"

#include <algorithm>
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
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kBlocks = 0x00810000u;
        constexpr uint32_t kText = 0x00a00000u;
        constexpr uint32_t kOut = 0x00a10000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint32_t v) { const uint16_t x = static_cast<uint16_t>(v); std::memcpy(mem(a), &x, 2); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void W8(uint32_t a, uint32_t v) { *mem(a) = static_cast<uint8_t>(v); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        void putBytes(uint32_t at, const std::vector<uint8_t> &s)
        {
            for (size_t i = 0; i < s.size(); ++i)
                W8(at + static_cast<uint32_t>(i), s[i]);
            W8(at + static_cast<uint32_t>(s.size()), 0);
        }
        // the constant the original multiplies frame counts by (1/60 rounded to a float)
        float frames(uint32_t n) { return static_cast<float>(static_cast<int32_t>(n)) * ::ga2::floatFromBits(0x3c888888u); }

        // ---------------------------------------------------------------------------------------- small accessors

        void testAccessors()
        {
            for (uint32_t i = 0; i < 64; ++i)
                W32(kObj + i * 4, 0x1000u + i);
            GA2T_CHECK(Common_GetWord0C(gptr<void>(kObj)) == 0x1003u);
            GA2T_CHECK(Common_GetWord80(gptr<void>(kObj)) == 0x1000u + 0x20u);
            Common_GetWords34And24(gptr<void>(kObj), gptr<uint32_t>(kOut), gptr<uint32_t>(kOut + 4));
            GA2T_CHECK(R32(kOut) == 0x1000u + 0xdu && R32(kOut + 4) == 0x1000u + 9u);

            // CDeviceController::vfn_2: mask & tableA[i] & ~tableB[i], i = word at +4
            W32(kData_DeviceControllerTableA, 0xf0f0f0ffu);
            W32(kData_DeviceControllerTableA + 4, 0x0000ffffu);
            W32(kData_DeviceControllerTableB, 0x000000f0u);
            W32(kData_DeviceControllerTableB + 4, 0xff00ff00u);
            W32(kObj + 4, 0);
            GA2T_CHECK(CDeviceController_vfn_2(gptr<void>(kObj), 0xffffffffu) == (0xf0f0f0ffu & ~0xf0u));
            GA2T_CHECK(CDeviceController_vfn_2(gptr<void>(kObj), 0x0000000fu) == 0xfu);
            GA2T_CHECK(CDeviceController_vfn_2(gptr<void>(kObj), 0x000000f0u) == 0u);
            W32(kObj + 4, 1);
            GA2T_CHECK(CDeviceController_vfn_2(gptr<void>(kObj), 0xffffffffu) == 0x000000ffu);
            GA2T_CHECK(CDeviceController_vfn_2(gptr<void>(kObj), 0x00000f00u) == 0u);

            // Common_CurrentEntryWord: entry array +0x44 / index +0x50, records +0x58, table = record word +4
            const uint32_t arr = kObj + 0x1000, recs = kObj + 0x2000, ent = kObj + 0x3000, rec = kObj + 0x4000, tab = kObj + 0x5000;
            W32(kObj + 0x44, arr);
            W32(kObj + 0x50, 2);
            W32(kObj + 0x58, recs);
            W32(arr + 8, ent);
            W32(ent, 3);
            W32(recs + 12, rec);
            W32(rec + 4, tab);
            for (uint32_t i = 0; i < 8; ++i)
                W32(tab + i * 4, 0x5000u + i);
            GA2T_CHECK(Common_CurrentEntryWord(gptr<void>(kObj), 0) == 0x5000u);
            GA2T_CHECK(Common_CurrentEntryWord(gptr<void>(kObj), 5) == 0x5005u);

            // Common_SetWordECAndPackedF0
            Common_SetWordECAndPackedF0(gptr<void>(kObj + 0x100), 0xdeadbeefu, 0x1ff, 0x2a, 0x77777701u);
            GA2T_CHECK(R32(kObj + 0x100 + 0xec) == 0xdeadbeefu && R32(kObj + 0x100 + 0xf0) == 0x00ff2a01u);

            // Common_SetKeyedFloat1C: table of 512 slots
            const uint32_t T = kObj + 0x10000;
            W32(kData_KeyedEntryTablePtr, T);
            for (uint32_t s = 0; s < 512; ++s)
            {
                W32(T + 0x2c + s * 4, kObj + 0x20000 + s * 0x40);
                W32(T + 0x82c + s * 4, 0xffffffffu);
            }
            W32(T + 0x82c + 5 * 4, 0x205u); // key 0x205 lives in slot 5
            GA2T_CHECK(Common_SetKeyedFloat1C(2.5f, 0x1234, 0x205) == 1u);
            GA2T_CHECK(bitsOf(RF(kObj + 0x20000 + 5 * 0x40 + 0x1c)) == bitsOf(2.5f));
            GA2T_CHECK(Common_SetKeyedFloat1C(7.0f, 0, 5) == 0u); // slot 5 holds another key
            GA2T_CHECK(bitsOf(RF(kObj + 0x20000 + 5 * 0x40 + 0x1c)) == bitsOf(2.5f));
            GA2T_CHECK(Common_SetKeyedFloat1C(7.0f, 0, 0x205 + 0x200) == 0u);
            GA2T_CHECK(Common_SetKeyedFloat1C(7.0f, 0, 6) == 0u);
            W32(T + 0x82c + 7 * 4, 7u);
            GA2T_CHECK(Common_SetKeyedFloat1C(-1.0f, 0, 7) == 1u && bitsOf(RF(kObj + 0x20000 + 7 * 0x40 + 0x1c)) == bitsOf(-1.0f));
        }

        // ---------------------------------------------------------------------------------------- the float accumulator

        // A model of Common_AdvanceFloat104 written from the description; every value used is a multiple of 1/4, so the
        // float arithmetic is exact.
        uint32_t modelAdvance(float &cur, float delta, float limit, int32_t wrap)
        {
            float s = cur + delta;
            if (wrap == 0)
            {
                if (delta >= 0.0f)
                {
                    if (s >= limit) { cur = limit; return 0; }
                    cur = s; return 1;
                }
                if (s <= 0.0f) { cur = 0.0f; return 0; }
                cur = s; return 1;
            }
            if (delta >= 0.0f)
            {
                while (s >= limit)
                    s -= limit;
            }
            else
            {
                while (s <= 0.0f)
                    s += limit;
            }
            cur = s;
            return 1;
        }

        void testAdvance()
        {
            Rng rng(11);
            for (int iter = 0; iter < 3000; ++iter)
            {
                float cur = static_cast<float>(static_cast<int32_t>(rng.below(33)) - 8) * 0.25f;
                const float delta = static_cast<float>(static_cast<int32_t>(rng.below(33)) - 16) * 0.25f;
                const float limit = static_cast<float>(rng.below(12) + 1) * 0.25f;
                const int32_t wrap = static_cast<int32_t>(rng.below(2));
                WF(kObj + 0x104, cur);
                float want = cur;
                const uint32_t wantRet = modelAdvance(want, delta, limit, wrap);
                const uint32_t got = Common_AdvanceFloat104(delta, limit, gptr<void>(kObj), wrap);
                // the wrap loop of a start already in the range and delta 0 is the one place the two differ in structure:
                // for delta == 0 the original takes the "delta >= 0" arm in both modes
                GA2T_CHECK(got == wantRet);
                GA2T_CHECK(bitsOf(RF(kObj + 0x104)) == bitsOf(want));
            }
            // hand cases
            WF(kObj + 0x104, 0.5f);
            GA2T_CHECK(Common_AdvanceFloat104(0.25f, 1.0f, gptr<void>(kObj), 0) == 1u && RF(kObj + 0x104) == 0.75f);
            GA2T_CHECK(Common_AdvanceFloat104(0.5f, 1.0f, gptr<void>(kObj), 0) == 0u && RF(kObj + 0x104) == 1.0f);
            GA2T_CHECK(Common_AdvanceFloat104(-2.0f, 1.0f, gptr<void>(kObj), 0) == 0u && RF(kObj + 0x104) == 0.0f);
            WF(kObj + 0x104, 0.5f);
            GA2T_CHECK(Common_AdvanceFloat104(2.75f, 1.0f, gptr<void>(kObj), 1) == 1u && RF(kObj + 0x104) == 0.25f);
            WF(kObj + 0x104, 0.5f);
            GA2T_CHECK(Common_AdvanceFloat104(-2.25f, 1.0f, gptr<void>(kObj), 1) == 1u && RF(kObj + 0x104) == 0.25f);
        }

        // ---------------------------------------------------------------------------------------- the size tree

        struct Blk { uint32_t addr; uint32_t size; };

        // walks the tree in order and checks the links; returns false on a broken structure
        bool walkTree(uint32_t node, uint32_t parent, std::vector<Blk> &order, int depth)
        {
            if (node == 0)
                return true;
            if (depth > 64)
                return false;
            if (R32(node) != parent)
                return false;
            if (!walkTree(R32(node + 4), node, order, depth + 1))
                return false;
            order.push_back({node - 0x10, R32(node + 0xc)});
            return walkTree(R32(node + 8), node, order, depth + 1);
        }

        void checkTree(const std::vector<Blk> &model, const char *what, int line)
        {
            std::vector<Blk> order;
            const bool linksOk = walkTree(R32(kObj + 0x28), 0, order, 0);
            ::ga2test::check(linksOk, what, GA2_DISC_NAME, line);
            std::vector<Blk> want = model;
            std::sort(want.begin(), want.end(), [](const Blk &a, const Blk &b) { return a.size != b.size ? a.size < b.size : a.addr < b.addr; });
            bool same = order.size() == want.size();
            for (size_t i = 0; same && i < want.size(); ++i)
                same = order[i].addr == want[i].addr && order[i].size == want[i].size;
            ::ga2test::check(same, "tree in order by (size, address)", GA2_DISC_NAME, line);
            uint32_t sum = 0, sum16 = 0, mx = 0;
            for (const Blk &b : model)
            {
                sum += b.size;
                sum16 += b.size + 0x10;
                mx = std::max(mx, b.size);
            }
            ::ga2test::check(R32(kObj + 0x48) == model.size() && R32(kObj + 0x3c) == sum && R32(kObj + 0x40) == sum16 && R32(kObj + 0x44) == mx,
                             "tree counters", GA2_DISC_NAME, line);
        }

        void testSizeTree()
        {
            Rng rng(5);
            for (int round = 0; round < 60; ++round)
            {
                std::memset(mem(kObj), 0, 0x100);
                std::vector<Blk> model;
                std::vector<uint32_t> freeList;
                for (uint32_t i = 0; i < 16; ++i)
                {
                    freeList.push_back(kBlocks + i * 0x100);
                    W32(kBlocks + i * 0x100 + 8, 0xaa00000fu);
                }
                for (int step = 0; step < 80; ++step)
                {
                    const bool insert = model.empty() || (!freeList.empty() && rng.below(100) < 55);
                    if (insert)
                    {
                        const uint32_t pick = rng.below(static_cast<uint32_t>(freeList.size()));
                        const uint32_t addr = freeList[pick];
                        freeList.erase(freeList.begin() + pick);
                        const uint32_t size = (rng.below(5) + 1) * 0x10u + (rng.below(4) == 0 ? rng.below(0x80) : 0u);
                        W32(addr + 0xc, size);
                        Common_SizeTreeInsert(gptr<void>(kObj), gptr<void>(addr));
                        model.push_back({addr, size});
                        GA2T_CHECK(R32(addr + 8) == 0x00000003u + 0u); // (flags 0xaa00000f: low nibble 3, top byte cleared)
                    }
                    else
                    {
                        const uint32_t pick = rng.below(static_cast<uint32_t>(model.size()));
                        const Blk b = model[pick];
                        model.erase(model.begin() + pick);
                        Common_SizeTreeRemove(gptr<void>(kObj), gptr<void>(b.addr));
                        freeList.push_back(b.addr);
                        GA2T_CHECK((R32(b.addr + 8) & 0xfu) == 2u);
                        W32(b.addr + 8, 0xaa00000fu);
                    }
                    checkTree(model, "tree links", __LINE__);
                }
                // empty it
                while (!model.empty())
                {
                    const Blk b = model.back();
                    model.pop_back();
                    Common_SizeTreeRemove(gptr<void>(kObj), gptr<void>(b.addr));
                    checkTree(model, "tree emptied", __LINE__);
                }
                GA2T_CHECK(R32(kObj + 0x28) == 0u && R32(kObj + 0x44) == 0u);
            }
            // hand case: insert 0x30, 0x10, 0x50: the root is the first, the others hang left and right
            std::memset(mem(kObj), 0, 0x100);
            const uint32_t b0 = kBlocks, b1 = kBlocks + 0x100, b2 = kBlocks + 0x200;
            W32(b0 + 0xc, 0x30); W32(b1 + 0xc, 0x10); W32(b2 + 0xc, 0x50);
            Common_SizeTreeInsert(gptr<void>(kObj), gptr<void>(b0));
            Common_SizeTreeInsert(gptr<void>(kObj), gptr<void>(b1));
            Common_SizeTreeInsert(gptr<void>(kObj), gptr<void>(b2));
            GA2T_CHECK(R32(kObj + 0x28) == b0 + 0x10 && R32(b0 + 0x10 + 4) == b1 + 0x10 && R32(b0 + 0x10 + 8) == b2 + 0x10);
            GA2T_CHECK(R32(kObj + 0x44) == 0x50u && R32(kObj + 0x48) == 3u);
            Common_SizeTreeRemove(gptr<void>(kObj), gptr<void>(b2));
            GA2T_CHECK(R32(b0 + 0x10 + 8) == 0u && R32(kObj + 0x44) == 0x30u);
            Common_SizeTreeRemove(gptr<void>(kObj), gptr<void>(b0));
            GA2T_CHECK(R32(kObj + 0x28) == b1 + 0x10 && R32(b1 + 0x10) == 0u && R32(kObj + 0x44) == 0x10u);
        }

        // ---------------------------------------------------------------------------------------- the queue

        struct Ent { uint32_t link; float key; uint32_t w0c; uint32_t o14; uint32_t o18; };

        void writeEnt(const Ent &e)
        {
            WF(e.link + 8, e.key);
            W32(e.link + 0xc, e.w0c);
            W32(e.link + 0x10, e.o14);
            W32(e.link + 0x14, e.o18);
        }

        // writes a circular list with its sentinel at s (word 0 next, word 1 previous)
        void writeList(uint32_t s, const std::vector<Ent> &list)
        {
            uint32_t prev = s;
            for (const Ent &e : list)
            {
                writeEnt(e);
                W32(prev, e.link);
                W32(e.link + 4, prev);
                prev = e.link;
            }
            W32(prev, s);
            W32(s + 4, prev);
        }

        bool readList(uint32_t s, std::vector<uint32_t> &out)
        {
            out.clear();
            uint32_t prev = s;
            uint32_t cur = R32(s);
            int guard = 0;
            while (cur != s)
            {
                if (++guard > 64 || R32(cur + 4) != prev)
                    return false;
                out.push_back(cur);
                prev = cur;
                cur = R32(cur);
            }
            return R32(s + 4) == prev;
        }

        void testQueue()
        {
            Rng rng(21);
            const float keys[] = {-1.0f, 0.25f, 0.5f, 1.0f, 2.5f, 5.0f};
            for (int iter = 0; iter < 4000; ++iter)
            {
                std::vector<Ent> A, B;
                uint32_t nextLink = kBlocks + 4;
                auto fresh = [&]() {
                    Ent e;
                    e.link = nextLink;
                    nextLink += 0x40;
                    e.key = keys[rng.below(6)];
                    e.w0c = rng.below(2);
                    e.o14 = rng.below(8) == 0 ? 1u : 0u;
                    e.o18 = rng.below(3) == 0 ? 1u : 0u;
                    return e;
                };
                for (uint32_t i = rng.below(4); i > 0; --i)
                    A.push_back(fresh());
                for (uint32_t i = rng.below(5); i > 0; --i)
                    B.push_back(fresh());
                const Ent n = fresh();
                // the model, from the rules in the source's description
                std::vector<Ent> wantA = A, wantB = B;
                if (n.o14 != 0)
                    wantA.insert(wantA.begin(), n);
                else if (n.o18 != 0)
                    wantB.push_back(n);
                else if (n.w0c == 0)
                    wantA.push_back(n);
                else if (n.key == -1.0f)
                    wantB.insert(wantB.begin(), n);
                else
                {
                    size_t i = 0;
                    for (; i < wantB.size(); ++i)
                        if (wantB[i].key <= n.key || wantB[i].o18 != 0)
                            break;
                    wantB.insert(wantB.begin() + static_cast<std::ptrdiff_t>(i), n);
                }
                writeList(kObj + 0x30, A);
                writeList(kObj + 0x38, B);
                writeEnt(n);
                Common_QueueInsert(gptr<void>(kObj), gptr<void>(n.link));
                std::vector<uint32_t> gotA, gotB;
                GA2T_CHECK(readList(kObj + 0x30, gotA) && readList(kObj + 0x38, gotB));
                bool same = gotA.size() == wantA.size() && gotB.size() == wantB.size();
                for (size_t i = 0; same && i < wantA.size(); ++i)
                    same = gotA[i] == wantA[i].link;
                for (size_t i = 0; same && i < wantB.size(); ++i)
                    same = gotB[i] == wantB[i].link;
                GA2T_CHECK(same);
            }
        }

        // ---------------------------------------------------------------------------------------- Shift-JIS text

        bool isLead(uint32_t b) { return (b >= 0x81 && b <= 0x9f) || (b >= 0xe0 && b <= 0xfc); }

        uint32_t modelEnds(const std::vector<uint8_t> &s)
        {
            size_t i = 0, last = 0;
            if (s.empty())
                return 0;
            while (i < s.size())
            {
                last = i;
                if (isLead(s[i]))
                {
                    if (i + 1 >= s.size() || s[i + 1] == 0)
                        return 0;
                    i += 2;
                }
                else
                    i += 1;
            }
            return (s[last] == '/' || s[last] == '\\') ? 1u : 0u;
        }

        std::vector<uint8_t> randomText(Rng &rng, uint32_t maxLen)
        {
            static const uint8_t pool[] = {'a', 'b', 'Q', 'Z', 'z', '/', '\\', '.', ' ', '5', 0x81, 0x9f, 0xe0, 0xfc, 0x40, 0x5c, 0x2f, 0xa0, 0xdf};
            std::vector<uint8_t> s;
            const uint32_t n = rng.below(maxLen + 1);
            for (uint32_t i = 0; i < n; ++i)
                s.push_back(pool[rng.below(sizeof(pool))]);
            return s;
        }

        void testPathEnds()
        {
            Rng rng(31);
            for (int iter = 0; iter < 5000; ++iter)
            {
                const std::vector<uint8_t> s = randomText(rng, 7);
                putBytes(kText, s);
                GA2T_CHECK(Sjis_EndsWithPathSeparator(gptr<const char>(kText)) == modelEnds(s));
            }
            putBytes(kText, {'a', '/'});
            GA2T_CHECK(Sjis_EndsWithPathSeparator(gptr<const char>(kText)) == 1u);
            putBytes(kText, {'a', '\\'});
            GA2T_CHECK(Sjis_EndsWithPathSeparator(gptr<const char>(kText)) == 1u);
            // 0x5c as the trail byte of a double byte character is not a separator
            putBytes(kText, {'a', 0x83, 0x5c});
            GA2T_CHECK(Sjis_EndsWithPathSeparator(gptr<const char>(kText)) == 0u);
            putBytes(kText, {});
            GA2T_CHECK(Sjis_EndsWithPathSeparator(gptr<const char>(kText)) == 0u);
        }

        // model of Sjis_NormalizePath: -1 when a character does not fit, else the output text
        int32_t modelNormalize(const std::vector<uint8_t> &src, int32_t size, std::vector<uint8_t> &out)
        {
            out.clear();
            size_t i = 0;
            if (!src.empty() && src[0] == '.' && src.size() > 1 && (src[1] == '/' || src[1] == '\\'))
                i = 2;
            while (i < src.size())
            {
                const uint8_t c = src[i];
                if (isLead(c))
                {
                    if (!(static_cast<int32_t>(out.size()) + 2 < size))
                        return -1;
                    out.push_back(c);
                    out.push_back(i + 1 < src.size() ? src[i + 1] : 0);
                    i += 2;
                }
                else
                {
                    if (!(static_cast<int32_t>(out.size()) + 1 < size))
                        return -1;
                    out.push_back(c >= 'A' && c <= 'Z' ? static_cast<uint8_t>(c + 0x20) : (c == '\\' ? '/' : c));
                    i += 1;
                }
            }
            return static_cast<int32_t>(out.size());
        }

        void testNormalize()
        {
            Rng rng(41);
            for (int iter = 0; iter < 6000; ++iter)
            {
                std::vector<uint8_t> src = randomText(rng, 8);
                // a double byte lead at the end is followed by the NUL (the original copies it as the trail byte)
                if (rng.below(4) == 0 && src.size() >= 2)
                {
                    src[0] = '.';
                    src[1] = rng.below(2) ? '/' : '\\';
                }
                for (auto &b : src)
                    if (b == 0)
                        b = 'x';
                // a double byte lead byte at the end would run the original past the terminator: not a valid input
                for (size_t i = 0; i < src.size();)
                {
                    if (isLead(src[i]))
                    {
                        if (i + 1 >= src.size())
                            src.pop_back();
                        else
                            i += 2;
                    }
                    else
                        i += 1;
                }
                putBytes(kText, src);
                const int32_t size = static_cast<int32_t>(rng.below(14)) - 1;
                for (uint32_t i = 0; i < 24; ++i)
                    W8(kOut + i, 0xee);
                std::vector<uint8_t> want;
                int32_t wantLen = modelNormalize(src, size, want);
                if (wantLen == 0 && src.size() <= 0)
                    wantLen = 0;
                const int32_t got = Sjis_NormalizePath(gptr<char>(kOut), gptr<const char>(kText), size);
                GA2T_CHECK(got == wantLen);
                if (wantLen >= 0)
                {
                    bool ok = true;
                    for (int32_t i = 0; i < wantLen; ++i)
                        ok = ok && R8(kOut + static_cast<uint32_t>(i)) == want[static_cast<size_t>(i)];
                    ok = ok && R8(kOut + static_cast<uint32_t>(wantLen)) == 0u;
                    GA2T_CHECK(ok);
                }
            }
            const char *s = ".\\Dir\\File.TXT";
            putBytes(kText, std::vector<uint8_t>(s, s + std::strlen(s)));
            GA2T_CHECK(Sjis_NormalizePath(gptr<char>(kOut), gptr<const char>(kText), 64) == 12);
            GA2T_CHECK(std::memcmp(mem(kOut), "dir/file.txt", 13) == 0);
            GA2T_CHECK(Sjis_NormalizePath(gptr<char>(kOut), gptr<const char>(kText), 12) == -1);
            GA2T_CHECK(Sjis_NormalizePath(gptr<char>(kOut), gptr<const char>(kText), 13) == 12);
        }

        // model of Sjis_FindGlyphRecord: the JIS-style index of a Shift-JIS pair, compacted by three ranges
        uint32_t modelGlyph(uint32_t lead, uint32_t trail, uint32_t table)
        {
            if (lead >= 0xa0 && lead < 0xe0)
                return 0;
            if (trail < 0x40 || trail == 0x7f || trail >= 0xfd)
                return 0;
            const int32_t row = lead < 0xa0 ? static_cast<int32_t>(lead) - 0x81 : static_cast<int32_t>(lead) - 0xc1;
            const int32_t col = static_cast<int32_t>(trail) - 0x40 - (trail > 0x7f ? 1 : 0);
            const uint32_t idx = static_cast<uint32_t>(row * 188 + col) & 0xffffu;
            if (idx == 0xffffu)
                return 0;
            uint32_t rec;
            if (idx < 0x2b2)
                rec = idx;
            else if (idx >= 0x582 && idx < 0x582 + 0xb95)
                rec = idx - 0x2d0;
            else if (idx >= 0x1142 && idx < 0x1142 + 0xd3e)
                rec = idx - 0x2fb;
            else
                rec = 0xbe;
            return table + rec * 0x120u;
        }

        void testGlyph()
        {
            const uint32_t table = 0x00400000u;
            for (uint32_t lead = 0; lead < 256; ++lead)
                for (uint32_t trail = 0; trail < 256; ++trail)
                {
                    W8(kText, lead);
                    W8(kText + 1, trail);
                    GA2T_CHECK(Sjis_FindGlyphRecord(gptr<const uint8_t>(kText), gptr<void>(table)).addr == modelGlyph(lead, trail, table));
                }
            // 0x8140 (the first double byte code) is record 0; 0x889f follows 0x81fc + the rows between
            W8(kText, 0x81); W8(kText + 1, 0x40);
            GA2T_CHECK(Sjis_FindGlyphRecord(gptr<const uint8_t>(kText), gptr<void>(table)).addr == table);
            W8(kText + 1, 0x41);
            GA2T_CHECK(Sjis_FindGlyphRecord(gptr<const uint8_t>(kText), gptr<void>(table)).addr == table + 0x120u);
            W8(kText + 1, 0x80);
            GA2T_CHECK(Sjis_FindGlyphRecord(gptr<const uint8_t>(kText), gptr<void>(table)).addr == table + 0x3fu * 0x120u);
            W8(kText, 0xa5);
            GA2T_CHECK(Sjis_FindGlyphRecord(gptr<const uint8_t>(kText), gptr<void>(table)).addr == 0u);
        }

        // ---------------------------------------------------------------------------------------- the line parser

        struct Parsed { bool ok; std::string key; std::string value; };

        // A reimplementation from the description in the source (index based, no registers).
        Parsed modelParse(const std::string &line)
        {
            auto at = [&](size_t i) -> int { return i < line.size() ? static_cast<signed char>(line[i]) : 0; };
            auto ends = [&](size_t i) { const int c = at(i); return c == '\r' || c == '\n' || c == 0 || c == ';' || (c == '/' && at(i + 1) == '/'); };
            auto blank = [&](size_t i) { return at(i) == ' ' || at(i) == '\t'; };
            Parsed r{false, "", ""};
            size_t i = 0;
            while (!ends(i) && blank(i))
                ++i;
            if (ends(i))
                return r;
            const size_t keyStart = i;
            size_t keyEnd = 0;
            while (!ends(i))
            {
                if (at(i) == '=')
                {
                    keyEnd = i;
                    break;
                }
                if (blank(i))
                {
                    keyEnd = i;
                    while (at(i) != '=')
                    {
                        if (ends(i))
                            return r;
                        ++i;
                    }
                    break;
                }
                ++i;
            }
            if (keyEnd == 0 || !(keyStart < keyEnd))
                return r;
            const std::string key = line.substr(keyStart, keyEnd - keyStart);
            if (std::string("#end").compare(0, key.size(), key) == 0 && key.size() <= 5)
            {
                // strncmp(key, "#end", len) == 0: the key is a prefix of "#end" (comparison stops at the NUL)
                if (std::string("#end").substr(0, key.size()) == key || key == "#end")
                    return r;
            }
            i += 1; // past the '='
            r.ok = true;
            r.key = key;
            if (at(i) != '"')
            {
                const size_t start = i;
                while (!ends(i) && !blank(i))
                    ++i;
                r.value = line.substr(start, i - start);
                return r;
            }
            const size_t start = i + 1;
            i = start;
            bool escape = false;
            for (;;)
            {
                const int c = at(i);
                if (c == '\r' || c == '\n' || c == 0)
                    break;
                if (!escape && c == '"')
                    break;
                if (c == '\\')
                {
                    escape = true;
                }
                else
                {
                    escape = false;
                    if (isLead(static_cast<uint8_t>(c)))
                        ++i;
                }
                ++i;
            }
            r.value = line.substr(start, i - start);
            return r;
        }

        void checkParse(const std::string &line, int srcLine)
        {
            std::memcpy(mem(kText), line.c_str(), line.size() + 1);
            W32(kOut, 0xdeadbeefu);
            W32(kOut + 4, 0xdeadbeefu);
            W32(kOut + 8, 0xdeadbeefu);
            const gptr<char> r = Common_ParseKeyValueLine(gptr<const char>(kText), gptr<int32_t>(kOut), gptr<gptr<const char>>(kOut + 4), gptr<int32_t>(kOut + 8));
            const Parsed want = modelParse(line);
            ::ga2test::check((r.addr != 0u) == want.ok, line.c_str(), GA2_DISC_NAME, srcLine);
            if (!want.ok)
            {
                ::ga2test::check(R32(kOut) == 0xdeadbeefu && R32(kOut + 4) == 0xdeadbeefu && R32(kOut + 8) == 0xdeadbeefu, "outputs untouched", GA2_DISC_NAME, srcLine);
                return;
            }
            if (r.addr == 0u)
                return;
            const std::string key(reinterpret_cast<const char *>(mem(r.addr)), R32(kOut));
            const std::string value(reinterpret_cast<const char *>(mem(R32(kOut + 4))), R32(kOut + 8));
            ::ga2test::check(key == want.key && value == want.value, line.c_str(), GA2_DISC_NAME, srcLine);
        }

        void testParse()
        {
            // the keyword the original compares the key with is in the program's data
            const char *endKey = "#end";
            std::memcpy(mem(kData_ParseEndKeyString), endKey, 5);
            const char *hand[] = {
                "key = value\n", "key=value", "  name = \"a b\\\"c\" x", "k=v;comment", "k=v // c", "\tk\t=\tv", "k = \"quoted;text\"",
                ";comment", "// comment", "", "   ", "key", "key  \n", "=value", "#end", "#e = 1", "#endx = 1", "#end = 1", "k = ", "k = \"unterminated",
                "k = \"a\\\\\" tail", "key x = 1", "key x y\n", "a=b=c", "k = v\r\n", "名 = \"\x83\x5c\x22\"", "k = \"\x81\x5c\" z",
            };
            for (const char *l : hand)
                checkParse(l, __LINE__);
            // checked values
            std::memcpy(mem(kText), "  key=value ; c", 16);
            const gptr<char> r = Common_ParseKeyValueLine(gptr<const char>(kText), gptr<int32_t>(kOut), gptr<gptr<const char>>(kOut + 4), gptr<int32_t>(kOut + 8));
            GA2T_CHECK(r.addr == kText + 2 && R32(kOut) == 3u && R32(kOut + 4) == kText + 6 && R32(kOut + 8) == 5u);
            Rng rng(51);
            static const char *pieces[] = {" ", "\t", "=", "\"", "\\", ";", "//", "/", "#end", "#", "key", "a", "b5", "\r", "\n", "\x81\x40", "\x82", "x y"};
            for (int iter = 0; iter < 8000; ++iter)
            {
                std::string line;
                const uint32_t n = rng.below(8);
                for (uint32_t i = 0; i < n; ++i)
                    line += pieces[rng.below(sizeof(pieces) / sizeof(pieces[0]))];
                checkParse(line, __LINE__);
            }
        }

        // ---------------------------------------------------------------------------------------- colours and the setters

        uint32_t byteOf(uint32_t c, uint32_t shift) { return (c >> shift) & 0xffu; }

        void testLerp()
        {
            const float ts[] = {0.0f, 0.25f, 0.5f, 0.75f, 1.0f, -0.5f, 1.5f, 2.0f};
            Rng rng(61);
            for (int iter = 0; iter < 4000; ++iter)
            {
                const uint32_t c0 = rng.next() * 2654435761u + rng.next();
                const uint32_t c1 = rng.next() * 40503u + rng.next();
                const float t = ts[rng.below(8)];
                // every value is a small multiple of 1/4 (exact in float): the byte is the truncated exact value
                uint32_t res[4] = {0, 0, 0, 0}; // shifts 16, 8, 0, 24
                const uint32_t shifts[4] = {16, 8, 0, 24};
                for (int k = 0; k < 4; ++k)
                {
                    const double v = static_cast<double>(byteOf(c0, shifts[k])) * (1.0 - t) + static_cast<double>(byteOf(c1, shifts[k])) * t;
                    res[k] = static_cast<uint32_t>(static_cast<int32_t>(v));
                }
                const uint32_t want = ((res[0] << 16) | (res[3] << 24)) | (res[2] | (res[1] << 8));
                GA2T_CHECK(Common_LerpColor(t, c0, c1) == want);
            }
            GA2T_CHECK(Common_LerpColor(0.0f, 0x11223344u, 0xaabbccddu) == 0x11223344u);
            GA2T_CHECK(Common_LerpColor(1.0f, 0x11223344u, 0xaabbccddu) == 0xaabbccddu);
            GA2T_CHECK(Common_LerpColor(0.5f, 0x00ff0010u, 0x00000030u) == 0x007f0020u);
        }

        void makeKind(uint32_t obj, int32_t kind)
        {
            std::memset(mem(obj), 0, 0x200);
            W32(obj + 8, static_cast<uint32_t>(kind));
            W32(obj + 0x28, obj + 0x100);
            W16(obj + 0x100 + 0xe, 90);
            W32(obj + 0x38, 0x80402010u);
        }

        void testSetters()
        {
            const uint32_t obj = kObj + 0x400;
            // Cg_GetEndTime: kind 4 only
            for (int32_t kind = 0; kind < 7; ++kind)
            {
                makeKind(obj, kind);
                const float t = Cg_GetEndTime(gptr<void>(0u), gptr<void>(obj));
                GA2T_CHECK(bitsOf(t) == bitsOf(kind == 4 ? frames(90) : 0.0f));
            }
            GA2T_CHECK(bitsOf(Cg_GetEndTime(gptr<void>(0u), gptr<void>(0u))) == 0u);
            // Cg_SetPosition: kinds 0 and 2
            for (int32_t kind = 0; kind < 7; ++kind)
            {
                makeKind(obj, kind);
                const uint32_t ok = Cg_SetPosition(1.5f, -2.5f, gptr<void>(0u), gptr<void>(obj));
                GA2T_CHECK(ok == ((kind == 0 || kind == 2) ? 1u : 0u));
                GA2T_CHECK(bitsOf(RF(obj + 0x3c)) == bitsOf(ok ? 1.5f : 0.0f) && bitsOf(RF(obj + 0x40)) == bitsOf(ok ? -2.5f : 0.0f));
            }
            GA2T_CHECK(Cg_SetPosition(1.0f, 2.0f, gptr<void>(0u), gptr<void>(0u)) == 0u);
            // Cg_SetFloats54, Cg_SetColorBytes, Cg_GetColor: kinds 0, 1 and 2
            for (int32_t kind = 0; kind < 7; ++kind)
            {
                const uint32_t want = (kind <= 2) ? 1u : 0u;
                makeKind(obj, kind);
                GA2T_CHECK(Cg_SetFloats54(1.0f, 2.0f, 3.0f, gptr<void>(0u), gptr<void>(obj)) == want);
                GA2T_CHECK(bitsOf(RF(obj + 0x54)) == bitsOf(want ? 1.0f : 0.0f) && bitsOf(RF(obj + 0x58)) == bitsOf(want ? 2.0f : 0.0f) &&
                           bitsOf(RF(obj + 0x5c)) == bitsOf(want ? 3.0f : 0.0f));
                makeKind(obj, kind);
                GA2T_CHECK(Cg_SetColorBytes(gptr<void>(0u), gptr<void>(obj), 0x44332211u) == want);
                GA2T_CHECK(R32(obj + 0x38) == (want ? 0x44112233u : 0x80402010u));
                makeKind(obj, kind);
                for (uint32_t i = 0; i < 4; ++i)
                    W8(kOut + i, 0x99);
                GA2T_CHECK(Cg_GetColor(gptr<void>(0u), gptr<void>(obj), gptr<uint8_t>(kOut)) == want);
                if (want)
                    GA2T_CHECK(R8(kOut) == 0x40u && R8(kOut + 1) == 0x20u && R8(kOut + 2) == 0x10u && R8(kOut + 3) == 0x80u);
                else
                    GA2T_CHECK(R32(kOut) == 0x99999999u);
            }
            GA2T_CHECK(Cg_SetFloats54(1.0f, 2.0f, 3.0f, gptr<void>(0u), gptr<void>(0u)) == 0u);
            GA2T_CHECK(Cg_SetColorBytes(gptr<void>(0u), gptr<void>(0u), 5) == 0u);
            GA2T_CHECK(Cg_GetColor(gptr<void>(0u), gptr<void>(0u), gptr<uint8_t>(kOut)) == 0u);
        }

        // ---------------------------------------------------------------------------------------- fades

        void testFadeCommon()
        {
            const uint32_t s = kObj + 0x600;
            // state 1: the time at +0x10 grows by dt up to the length at +0xc, then the state is 2
            W32(s + 0, 1); W32(s + 4, 1); WF(s + 0xc, 1.0f); WF(s + 0x10, 0.25f);
            Common_UpdateFade(0.25f, gptr<void>(s));
            GA2T_CHECK(RF(s + 0x10) == 0.5f && R32(s + 4) == 1u);
            Common_UpdateFade(0.5f, gptr<void>(s));
            GA2T_CHECK(RF(s + 0x10) == 1.0f && R32(s + 4) == 2u);
            Common_UpdateFade(0.5f, gptr<void>(s)); // state 2 with mode 1: back to state 0 and Common_InitFade
            GA2T_CHECK(R32(s + 4) == 0u && R32(s + 0) == 0u && R32(s + 8) == 0x80000000u && R32(s + 0xc) == 0x3f000000u && R32(s + 0x10) == 0u);
            W32(s + 4, 2); W32(s + 0, 0); W32(s + 8, 0x1234);
            Common_UpdateFade(0.5f, gptr<void>(s)); // mode 0: only the state
            GA2T_CHECK(R32(s + 4) == 0u && R32(s + 8) == 0x1234u);
            W32(s + 4, 3); W32(s + 0, 1); WF(s + 0x10, 7.0f);
            Common_UpdateFade(0.5f, gptr<void>(s)); // another state: nothing
            GA2T_CHECK(R32(s + 4) == 3u && RF(s + 0x10) == 7.0f && R32(s) == 1u);
            W32(s + 4, 1); WF(s + 0xc, 1.0f); WF(s + 0x10, 3.0f);
            Common_UpdateFade(0.5f, gptr<void>(s)); // beyond the length: clamped
            GA2T_CHECK(RF(s + 0x10) == 1.0f && R32(s + 4) == 2u);
        }

        void setFade(uint32_t obj, int32_t kind, uint32_t flags, float time, float length, uint32_t color)
        {
            makeKind(obj, kind);
            W32(obj + 0x10, flags);
            WF(obj + 0x70, time);
            WF(obj + 0x74, length);
            W32(obj + 0x38, color);
        }

        void testFade()
        {
            const uint32_t obj = kObj + 0x800;
            for (int32_t kind : {0, 2})
            {
                // fade in (bit 0): alpha = time / length * 255
                setFade(obj, kind, 0x20000001u, 0.5f, 2.0f, 0x00a1b2c3u);
                Cg_UpdateFade(0.5f, gptr<void>(0u), gptr<void>(obj));
                GA2T_CHECK(RF(obj + 0x70) == 1.0f && R32(obj + 0x38) == 0x7fa1b2c3u && R32(obj + 0x10) == 0x20000001u);
                Cg_UpdateFade(0.25f, gptr<void>(0u), gptr<void>(obj)); // 1.25 / 2 * 255 = 159.375
                GA2T_CHECK(R32(obj + 0x38) == 0x9fa1b2c3u);
                Cg_UpdateFade(0.75f, gptr<void>(0u), gptr<void>(obj)); // 2.0: the end
                GA2T_CHECK(R32(obj + 0x38) == 0xffa1b2c3u && R32(obj + 0x10) == 0x20000000u && RF(obj + 0x70) == 2.0f);
                Cg_UpdateFade(0.75f, gptr<void>(0u), gptr<void>(obj)); // nothing more to do (neither bit set)
                GA2T_CHECK(RF(obj + 0x70) == 2.0f && R32(obj + 0x10) == 0x20000000u);
                // fade out (bit 1): alpha = (1 - time / length) * 255
                setFade(obj, kind, 0x20000002u, 0.5f, 2.0f, 0xffa1b2c3u);
                Cg_UpdateFade(0.5f, gptr<void>(0u), gptr<void>(obj)); // 1.0 / 2.0: 127.5
                GA2T_CHECK(R32(obj + 0x38) == 0x7fa1b2c3u && R32(obj + 0x10) == 0x20000002u);
                Cg_UpdateFade(1.0f, gptr<void>(0u), gptr<void>(obj)); // 2.0: the end, the object is hidden
                GA2T_CHECK(R32(obj + 0x38) == 0x00a1b2c3u && R32(obj + 0x10) == 0u);
                // both bits: the fade in wins
                setFade(obj, kind, 0x20000003u, 0.0f, 4.0f, 0u);
                Cg_UpdateFade(1.0f, gptr<void>(0u), gptr<void>(obj));
                GA2T_CHECK(R32(obj + 0x38) == 0x3f000000u);
                // no bit: nothing; not visible: nothing
                setFade(obj, kind, 0x20000000u, 0.5f, 4.0f, 0x11223344u);
                Cg_UpdateFade(1.0f, gptr<void>(0u), gptr<void>(obj));
                GA2T_CHECK(RF(obj + 0x70) == 0.5f && R32(obj + 0x38) == 0x11223344u);
                setFade(obj, kind, 0x00000001u, 0.5f, 4.0f, 0x11223344u);
                Cg_UpdateFade(1.0f, gptr<void>(0u), gptr<void>(obj));
                GA2T_CHECK(RF(obj + 0x70) == 0.5f && R32(obj + 0x38) == 0x11223344u);
                // a zero length: the end is reached at once (no division)
                setFade(obj, kind, 0x20000001u, 0.0f, 0.0f, 0x00000001u);
                Cg_UpdateFade(0.0f, gptr<void>(0u), gptr<void>(obj));
                GA2T_CHECK(R32(obj + 0x38) == 0xff000001u);
            }
        }

        // ---------------------------------------------------------------------------------------- keyframes and the timed update

        constexpr uint32_t kPartObj = 0x00900000u;
        constexpr uint32_t kKeys = 0x00901000u;

        void setCurves()
        {
            for (uint32_t i = 0; i < 100; ++i)
            {
                W16(kData_CurveTable + (0 * 100 + i) * 2, 2048); // curve 0: constant 0.5
                W16(kData_CurveTable + (1 * 100 + i) * 2, 4096); // curve 1: constant 1.0
                W16(kData_CurveTable + (2 * 100 + i) * 2, 0);    // curve 2: constant 0.0
            }
        }

        void writeKey(uint32_t key, int32_t frame, uint32_t color, const int32_t v[8], uint32_t c28, uint32_t c29, uint32_t c2a, uint32_t c2b)
        {
            W32(key, static_cast<uint32_t>(frame));
            W32(key + 4, color);
            for (uint32_t i = 0; i < 8; ++i)
                W32(key + 8 + i * 4, static_cast<uint32_t>(v[i]));
            W8(key + 0x28, c28); W8(key + 0x29, c29); W8(key + 0x2a, c2a); W8(key + 0x2b, c2b);
        }

        // one object with one part: description at +0x28 (count at +0x14, part description at +0x18 with its flags at +0x40),
        // part pointer array at +0x2c, the part's keyframe list at +0x68
        void makeTimed(uint32_t obj, uint32_t flags, float t0, float t1, uint32_t nparts)
        {
            std::memset(mem(obj), 0, 0x400);
            const uint32_t desc = obj + 0x100;
            W32(obj + 8, 4);
            W32(obj + 0x10, flags);
            W32(obj + 0x28, desc);
            W32(obj + 0x2c, obj + 0x300);
            WF(obj + 0x30, t0);
            WF(obj + 0x34, t1);
            WF(obj + 0x38, 10.0f);
            WF(obj + 0x3c, 20.0f);
            W16(desc + 0xc, 30);
            W16(desc + 0xe, 90);
            W32(desc + 0x14, nparts);
        }

        void testKeyframes()
        {
            setCurves();
            const uint32_t obj = kObj + 0xa00;
            makeTimed(obj, 0x20000000u, 0.5f, 0.0f, 1);
            std::memset(mem(kPartObj), 0, 0x100);
            std::memset(mem(kKeys), 0, 0x200);
            W32(obj + 0x300, kPartObj);
            W32(kPartObj + 0x68, kKeys);
            W32(kKeys + 4, 2); // two keys
            const int32_t v0[8] = {100, 200, 300, 400, 500, 600, 40, 60};      // +8 +c +10 +14 +18 +1c +20 +24
            const int32_t v1[8] = {300, 100, 500, 800, 100, 200, 140, 260};
            // curves of the later key: +0x28 0 (0.5), +0x29 1 (1.0), +0x2a 2 (0.0), +0x2b 1 (1.0)
            writeKey(kKeys + 8, 0, 0x10203040u, v0, 0, 1, 2, 1);
            writeKey(kKeys + 8 + 0x2c, 60, 0xf0e0d0c0u, v1, 0, 1, 2, 1);
            const float k60 = ::ga2::floatFromBits(0x42700000u);
            const float f22 = ::ga2::floatFromBits(0x3c23d70au), f21 = ::ga2::floatFromBits(0x3c8efa34u);
            // frame 30: the keys 0 and 60; the ratio is (0.5 - 0 * k) / (60 * k - 0 * k) in float
            Cg_ApplyKeyframes(gptr<void>(obj), 0);
            {
                const float tp = frames(0), tn = frames(60);
                const float ratio = (0.5f - tp) / (tn - tp);
                const float cPos = Cg_SampleCurve(ratio, 0);   // 0.5
                const float cCol = Cg_SampleCurve(ratio, 1);   // 1.0
                const float cScl = Cg_SampleCurve(ratio, 1);
                const float cAng = Cg_SampleCurve(ratio, 2);   // 0.0
                (void)k60;
                GA2T_CHECK(R32(kPartObj + 0x38) == Common_LerpColor(cCol, 0x10203040u, 0xf0e0d0c0u));
                // position: (key +0x20 / +0x24 interpolated by the first curve) + the object's +0x38 / +0x3c
                const float x = (40.0f * (1.0f - cPos) + 140.0f * cPos) + 10.0f;
                const float y = (60.0f * (1.0f - cPos) + 260.0f * cPos) + 20.0f;
                GA2T_CHECK(bitsOf(RF(kPartObj + 0x3c)) == bitsOf(x) && bitsOf(RF(kPartObj + 0x40)) == bitsOf(y));
                const float sx = (400.0f * f22 * (1.0f - cScl)) + (800.0f * f22 * cScl);
                const float sy = (500.0f * f22 * (1.0f - cScl)) + (100.0f * f22 * cScl);
                GA2T_CHECK(bitsOf(RF(kPartObj + 0x60)) == bitsOf(sx) && bitsOf(RF(kPartObj + 0x64)) == bitsOf(sy));
                const float a0 = (200.0f * f21 * (1.0f - cAng)) + (100.0f * f21 * cAng);
                GA2T_CHECK(bitsOf(RF(kPartObj + 0x54)) == bitsOf(a0));
            }
            // past the last key (frame 150 > 60): its values
            WF(obj + 0x30, 2.5f);
            Cg_ApplyKeyframes(gptr<void>(obj), 0);
            GA2T_CHECK(R32(kPartObj + 0x38) == 0xf0e0d0c0u);
            GA2T_CHECK(bitsOf(RF(kPartObj + 0x3c)) == bitsOf(140.0f + 10.0f) && bitsOf(RF(kPartObj + 0x40)) == bitsOf(260.0f + 20.0f));
            GA2T_CHECK(bitsOf(RF(kPartObj + 0x60)) == bitsOf(800.0f * f22) && bitsOf(RF(kPartObj + 0x64)) == bitsOf(100.0f * f22));
            GA2T_CHECK(bitsOf(RF(kPartObj + 0x54)) == bitsOf(100.0f * f21) && bitsOf(RF(kPartObj + 0x58)) == bitsOf(300.0f * f21) &&
                       bitsOf(RF(kPartObj + 0x5c)) == bitsOf(500.0f * f21));
            // before the first key (frame -30): the pair is key 0 with key 0, the ratio 1
            WF(obj + 0x30, -0.5f);
            Cg_ApplyKeyframes(gptr<void>(obj), 0);
            GA2T_CHECK(R32(kPartObj + 0x38) == Common_LerpColor(Cg_SampleCurve(1.0f, 1), 0x10203040u, 0x10203040u));
            // the part description's bit 3 picks the second time (+0x34, here 0.0: frame 0, at the first key's time)
            W32(obj + 0x100 + 0x18 + 0x28, 8);
            WF(obj + 0x34, 2.5f);
            WF(obj + 0x30, -0.5f);
            Cg_ApplyKeyframes(gptr<void>(obj), 0);
            GA2T_CHECK(R32(kPartObj + 0x38) == 0xf0e0d0c0u);
            // flag != 0 skips a part whose bit 3 is clear
            W32(obj + 0x100 + 0x18 + 0x28, 0);
            W32(kPartObj + 0x38, 0x12345678u);
            Cg_ApplyKeyframes(gptr<void>(obj), 1);
            GA2T_CHECK(R32(kPartObj + 0x38) == 0x12345678u);
            W32(obj + 0x100 + 0x18 + 0x28, 8);
            Cg_ApplyKeyframes(gptr<void>(obj), 1);
            GA2T_CHECK(R32(kPartObj + 0x38) == 0xf0e0d0c0u);
            // a null part pointer and a part without keys
            W32(obj + 0x300, 0);
            W32(kPartObj + 0x38, 0x12345678u);
            Cg_ApplyKeyframes(gptr<void>(obj), 0);
            GA2T_CHECK(R32(kPartObj + 0x38) == 0x12345678u);
            W32(obj + 0x300, kPartObj);
            W32(kKeys + 4, 0);
            Cg_ApplyKeyframes(gptr<void>(obj), 0); // no keys: reads the "last key" before the list (UNVERIFIED in the game)
            W32(obj + 0x100 + 0x14, 0);
            W32(kPartObj + 0x38, 0x12345678u);
            Cg_ApplyKeyframes(gptr<void>(obj), 0); // no parts: nothing
            GA2T_CHECK(R32(kPartObj + 0x38) == 0x12345678u);
        }

        void testTimed()
        {
            const uint32_t obj = kObj + 0xe00;
            const float start = frames(30), end = frames(90);
            // not visible: nothing at all
            makeTimed(obj, 0x00000100u, 0.5f, 0.25f, 0);
            Cg_UpdateTimed(0.1f, gptr<void>(obj));
            GA2T_CHECK(RF(obj + 0x30) == 0.5f && RF(obj + 0x34) == 0.25f && R32(obj + 0x10) == 0x00000100u);
            // visible, no 0x100: the second time advances and wraps into 0 .. end
            makeTimed(obj, 0x20000000u, 0.5f, 0.25f, 0);
            Cg_UpdateTimed(0.5f, gptr<void>(obj));
            GA2T_CHECK(RF(obj + 0x30) == 0.5f && RF(obj + 0x34) == 0.75f);
            makeTimed(obj, 0x20000000u, 0.5f, end - 0.25f, 0);
            Cg_UpdateTimed(0.5f, gptr<void>(obj));
            GA2T_CHECK(bitsOf(RF(obj + 0x34)) == bitsOf((end - 0.25f + 0.5f) - end));
            // bit 0x1000 freezes the second time
            makeTimed(obj, 0x20001000u, 0.5f, 0.25f, 0);
            Cg_UpdateTimed(0.5f, gptr<void>(obj));
            GA2T_CHECK(RF(obj + 0x34) == 0.25f);
            // 0x100: the first time follows dt until the end
            makeTimed(obj, 0x20000100u, 0.5f, 0.0f, 0);
            Cg_UpdateTimed(0.25f, gptr<void>(obj));
            GA2T_CHECK(RF(obj + 0x30) == 0.75f && R32(obj + 0x10) == 0x20000100u);
            // the end: time = end, bits 0 .. 2 and 8 .. 10 cleared (the object stays visible without 0x400)
            makeTimed(obj, 0x20000b07u, end - 0.25f, 0.0f, 0);
            Cg_UpdateTimed(0.5f, gptr<void>(obj));
            GA2T_CHECK(bitsOf(RF(obj + 0x30)) == bitsOf(end) && R32(obj + 0x10) == 0x20000004u);
            // with 0x400 the object and its parts are hidden
            makeTimed(obj, 0x20000500u, end - 0.25f, 0.0f, 2);
            W32(obj + 0x300, kObj + 0x1200);
            W32(obj + 0x304, 0);
            W32(kObj + 0x1200 + 0x10, 0xffffffffu);
            W32(kObj + 0x1200 + 0x68, kKeys + 0x100);
            Cg_UpdateTimed(0.5f, gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 0u && R32(kObj + 0x1200 + 0x10) == 0xdfffffffu && bitsOf(RF(obj + 0x30)) == bitsOf(end));
            // 0x100 | 0x200 from before the start across it: jumps to the start, sets bit 2
            makeTimed(obj, 0x20000300u, 0.25f, 0.0f, 0);
            Cg_UpdateTimed(start, gptr<void>(obj));
            GA2T_CHECK(bitsOf(RF(obj + 0x30)) == bitsOf(start) && R32(obj + 0x10) == 0x20000004u);
            // 0x800 is cleared
            makeTimed(obj, 0x20000800u, 0.5f, 0.0f, 0);
            Cg_UpdateTimed(0.25f, gptr<void>(obj));
            GA2T_CHECK(R32(obj + 0x10) == 0x20000000u);
            // the keyframes are applied afterwards: a part gets its colour
            setCurves();
            makeTimed(obj, 0x20000000u, 0.5f, 0.0f, 1);
            std::memset(mem(kPartObj), 0, 0x100);
            std::memset(mem(kKeys), 0, 0x200);
            W32(obj + 0x300, kPartObj);
            W32(kPartObj + 0x68, kKeys);
            W32(kKeys + 4, 1);
            const int32_t v[8] = {0, 0, 0, 0, 0, 0, 0, 0};
            writeKey(kKeys + 8, 0, 0xcafebabeu, v, 0, 0, 0, 0);
            Cg_UpdateTimed(0.0f, gptr<void>(obj)); // flag 1 skips the part (bit 3 of its description is clear)
            GA2T_CHECK(R32(kPartObj + 0x38) == 0u);
            W32(obj + 0x100 + 0x18 + 0x28, 8);
            Cg_UpdateTimed(0.0f, gptr<void>(obj));
            GA2T_CHECK(R32(kPartObj + 0x38) == 0xcafebabeu);
        }

        void testUpdateAll()
        {
            setCurves();
            const uint32_t head = kObj + 0x1400;
            const uint32_t nodes[6] = {kObj + 0x2000, kObj + 0x2400, kObj + 0x2800, kObj + 0x2c00, kObj + 0x3000, kObj + 0x3400};
            // an empty list: nothing happens
            W32(head, head);
            W32(head + 4, head);
            Cg_UpdateAll(1.0f, gptr<void>(head));
            // kinds 0 .. 5: only 0 and 2 fade and only 4 advances its time
            for (int k = 0; k < 6; ++k)
            {
                if (k == 4)
                {
                    makeTimed(nodes[k], 0x20000000u, 0.0f, 0.5f, 0);
                }
                else
                {
                    setFade(nodes[k], k, 0x20000001u, 0.0f, 2.0f, 0x00112233u);
                }
            }
            uint32_t prev = head;
            for (int k = 0; k < 6; ++k)
            {
                W32(prev, nodes[k]);
                W32(nodes[k] + 4, prev);
                prev = nodes[k];
            }
            W32(prev, head);
            W32(head + 4, prev);
            Cg_UpdateAll(0.5f, gptr<void>(head));
            for (int k = 0; k < 6; ++k)
            {
                if (k == 0 || k == 2)
                {
                    GA2T_CHECK(RF(nodes[k] + 0x70) == 0.5f && R32(nodes[k] + 0x38) == 0x3f112233u);
                }
                else if (k == 4)
                {
                    GA2T_CHECK(RF(nodes[k] + 0x34) == 1.0f);
                }
                else
                {
                    GA2T_CHECK(RF(nodes[k] + 0x70) == 0.0f && R32(nodes[k] + 0x38) == 0x00112233u);
                }
            }
        }
    }

    int runN4B()
    {
        installArena();
        const int before = counters().failures;
        testAccessors();
        testAdvance();
        testSizeTree();
        testQueue();
        testPathEnds();
        testNormalize();
        testGlyph();
        testParse();
        testLerp();
        testSetters();
        testFadeCommon();
        testFade();
        testKeyframes();
        testTimed();
        testUpdateAll();
        return counters().failures - before;
    }
}
GA2_END_DISC_NS
