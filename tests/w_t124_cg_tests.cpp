// t124 art-free tests (compiled once per disc): C03643 and C03644, the two history-manager CG time steps. The callees that only
// read memory (the list sums, the entry lookup, the halfword, the flag bit) are asked in the test about the same synthetic state to
// get their results; every arithmetic step and store of the functions is then modelled here from the instruction listings. The CG
// object is a kind 4 object without parts (the model of tests/w_t48_tests.cpp for Cg_GetEndTime and Cg_SetTime).
#include "ga2gen.h"

#include "ga2/bits.h"

#include "ga2/data_addr_wave_t124.h"
#include "w_t111_stub.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t111test;

    namespace
    {
        constexpr uint32_t kMgr = 0x00a40000u, kList = 0x00a50000u, kNodes = 0x00a60000u, kSelf = 0x00a80000u, kCg = 0x00a90000u,
                           kCgDesc = kCg + 0x100u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffValue = 0x9eu, kWord = 0xcu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kOffValue = 0x6au, kWord = 0xau;
#else
        constexpr uint32_t kOffValue = 0x5eu, kWord = 0xau;
#endif
        constexpr uint32_t kOne60 = 0x3c888888u;

        float fb(uint32_t b) { return ::ga2::floatFromBits(b); }
        uint32_t bf(float f) { return ::ga2::bitsOfFloat(f); }
        int32_t times22(int32_t x) { return x * 22; }

        // the list of the manager: four nodes of the types 1, 2, 1, 1 (halfwords -3, -, 30, 100 for the type 1)
        void buildManager()
        {
            put32(kMgr + 4u, kList);
            put32(kMgr + 0x10u, 7u);
            put32(kList + 0x18u, 4u);
            const uint32_t head = kList + 0x10u;
            put32(head, kNodes);
            put32(head + 4u, kNodes + 0x300u);
            const uint16_t types[4] = {1, 2, 1, 1};
            const int16_t values[4] = {-3, 5, 30, 100};
            for (unsigned i = 0; i < 4u; ++i)
            {
                const uint32_t n = kNodes + 0x100u * i;
                put32(n, i + 1u < 4u ? n + 0x100u : head);
                put32(n + 4u, i == 0u ? head : n - 0x100u);
                put16(n + 0xau, types[i]);
                put16(n + kOffValue, static_cast<uint16_t>(values[i]));
            }
        }

        // a kind 4 CG object without parts, the description at +0x100 with the end halfword (1/60 s units)
        void buildCg(uint16_t endFrames)
        {
            put32(kCg + 8u, 4u);
            put32(kCg + 0x10u, 0x20000000u);
            put32(kCg + 0x28u, kCgDesc);
            put32(kCg + 0x30u, 0x55555555u);
            put32(kCg + 0x34u, 0x66666666u);
            put32(kCgDesc + 0x14u, 0u);
            put16(kCgDesc + 0xcu, 10u);
            put16(kCgDesc + 0xeu, endFrames);
        }

        // the model of the self object: the bytes 0 .. 0x100 and the CG object bytes 0 .. 0x40
        struct Model
        {
            uint32_t self[0x40];
            uint32_t cg[0x10];
            uint32_t w(uint32_t off) const { return self[off / 4u]; }
            void put(uint32_t off, uint32_t v) { self[off / 4u] = v; }
            float f(uint32_t off) const { return fb(self[off / 4u]); }
            void putf(uint32_t off, float v) { self[off / 4u] = bf(v); }
            void load()
            {
                std::memcpy(self, mem(kSelf), sizeof self);
                std::memcpy(cg, mem(kCg), sizeof cg);
            }
            bool same() const
            {
                bool ok = true;
                for (uint32_t i = 0; i < 0x40u; ++i)
                    if (self[i] != get32(kSelf + 4u * i))
                    {
                        ok = false;
                    }
                for (uint32_t i = 0; i < 0x10u; ++i)
                    if (cg[i] != get32(kCg + 4u * i))
                    {
                        ok = false;
                    }
                return ok;
            }
            // the tail both functions end with (the body of C03654)
            void tail(int64_t flag)
            {
                const float end = static_cast<float>(static_cast<int32_t>(static_cast<uint16_t>(cgDescEnd()))) * fb(kOne60);
                const int32_t n = static_cast<int32_t>(w(0xa8));
                const int32_t k = static_cast<int32_t>(w(0xa4));
                float v = 0.0f;
                if (n != 0)
                    v = (static_cast<float>(static_cast<int32_t>(n - k)) / static_cast<float>(n)) * end;
                const float lo = fb(kOne60);
                if (k != 0 && (end - lo) < v)
                    v = end - lo;
                if (k != n && v < lo)
                    v = lo;
                if (flag != 0)
                {
                    put(0xdc, bf(v));
                    put(0xe0, 0x3e800000u);
                    put(0xd8, bf(v));
                    put(0xd4, bf(v));
                    // Cg_SetTime: limited to the end time, bit 0x800 of the flags set
                    const float m = !(v < end) ? end : v;
                    if (m < 0.0f)
                        cg[0x30 / 4u] = 0u;
                    else if (v < end)
                        cg[0x30 / 4u] = bf(v);
                    else
                        cg[0x30 / 4u] = bf(end);
                    cg[0x10 / 4u] |= 0x800u;
                }
                else
                {
                    put(0xdc, w(0xd4));
                    put(0xd8, bf(v));
                    put(0xe0, 0u);
                }
            }
            uint32_t cgDescEnd() const
            {
                uint32_t word;
                std::memcpy(&word, mem(kCgDesc + 0xcu), 4);
                return word >> 16;
            }
        };

        void prepare(int64_t flag, uint32_t k, uint32_t n, uint32_t word48, uint32_t wordEc, uint16_t endFrames, uint32_t manager)
        {
            (void)flag;
            buildManager();
            buildCg(endFrames);
            std::memset(mem(kSelf), 0, 0x100);
            put32(kSelf + 0x48u, word48);
            put32(kSelf + 0x50u, 0x1234u);
            put32(kSelf + 0x5cu, kCg);
            put32(kSelf + 0xa4u, k);
            put32(kSelf + 0xa8u, n);
            put32(kSelf + 0xecu, wordEc);
            for (uint32_t off : {0xacu, 0xb0u, 0xb4u, 0xb8u, 0xbcu, 0xc0u, 0xc8u, 0xccu, 0xd0u, 0xd4u, 0xd8u, 0xdcu, 0xe0u, 0xe4u})
                put32(kSelf + off, 0xa5a50000u + off);
            put32(kData_Ptr_HistoryMgr_t124, manager);
        }

        void invoke(bool guest, Env57 &env, bool second, int64_t flag)
        {
            auto &ctx = env.ctx;
            if (guest)
            {
                set(ctx, 4u, kSelf);
                set(ctx, 5u, static_cast<uint64_t>(flag));
                ctx.pc = second ? kAddr_Game_StepHistoryCgTime_C03644 : kAddr_Game_StepHistoryCgTime_C03643;
                if (second)
                    ::ga2::abi::callin<&Game_StepHistoryCgTime_C03644, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                else
                    ::ga2::abi::callin<&Game_StepHistoryCgTime_C03643, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                GA2T_CHECK(ctx.pc == kReturn);
            }
            else
            {
                ctx.pc = 0x00400100u;
                if (second)
                    Game_StepHistoryCgTime_C03644(gptr<void>(kSelf), flag);
                else
                    Game_StepHistoryCgTime_C03643(gptr<void>(kSelf), flag);
            }
            GA2T_CHECK(callerState(ctx, kStack57));
        }
    }

    int runW124HistoryCgTime()
    {
        const int before = counters().failures;
        const int64_t flags[] = {0, 1, 0x100000000ll, -1};
        const uint32_t ks[] = {0u, 1u, 2u, 3u, 4u, 0xffffffffu, 9u};
        const uint32_t tModes[] = {0u, 1u, 2u, 3u, 4u};
        for (const bool guest : {true, false})
            for (int64_t flag : flags)
                for (uint32_t k : ks)
                {
                    // ---------------------------------------------------------------------------------------- C03643
                    for (uint32_t tMode : tModes)
                    {
                        Env57 env;
                        junkRegisters(env.ctx, kStack57);
                        prepare(flag, k, 4u, 0u, 0u, 120u, kMgr);
                        const int32_t sum = Game_SumListSpanValues_C03998(gptr<void>(kMgr), static_cast<int64_t>(static_cast<int32_t>(k - 1u)));
                        const int32_t e = C04015(Game_C04024(gptr<void>(kMgr), static_cast<int64_t>(static_cast<int32_t>(k))));
                        const float w = static_cast<float>(times22(sum + static_cast<int32_t>(k)));
                        float t;
                        switch (tMode)
                        {
                        case 0: t = w + 1.0f; break;          // w < t
                        case 1: t = w; break;                 // not below: the second test
                        case 2: t = w - 5000.0f; break;       // far below
                        case 3: t = w - 440.0f; break;        // the second test at its edge
                        default: t = fb(0x7fc00000u); break;  // NaN: every compare is false
                        }
                        put32(kSelf + 0xc8u, bf(t));
                        put32(kSelf + 0xccu, 0x40490fdbu);
                        Model m;
                        m.load();
                        if (w < t)
                        {
                            if (flag == 0)
                            {
                                m.putf(0xd0, t);
                                m.putf(0xcc, w);
                                m.put(0xe4, 0u);
                            }
                            else
                            {
                                m.putf(0xcc, w);
                                m.putf(0xc8, w);
                                m.putf(0xd0, w);
                            }
                        }
                        else
                        {
                            const float limit = t + fb(0x43dc0000u);
                            const int32_t v1 = times22(e);
                            const float total = w + static_cast<float>(v1);
                            if (limit < total)
                            {
                                const float adjusted = w - static_cast<float>(0x1b8 - v1);
                                if (flag == 0)
                                {
                                    m.putf(0xd0, t);
                                    m.put(0xe4, 0u);
                                    m.putf(0xcc, adjusted);
                                }
                                else
                                {
                                    m.putf(0xd0, adjusted);
                                    m.putf(0xcc, adjusted);
                                    m.putf(0xc8, adjusted);
                                }
                            }
                        }
                        // ShortC1_C03655(self, e, flag, w): delta = w - +0xcc, step = 22 * e + 10
                        const float delta = w - m.f(0xcc);
                        const float step = static_cast<float>(times22(e)) + 10.0f;
                        m.putf(0xb0, delta);
                        m.putf(0xbc, step);
                        if (flag != 0)
                        {
                            m.putf(0xc0, step);
                            m.putf(0xb4, delta);
                            m.putf(0xac, delta);
                            m.putf(0xb8, step);
                        }
                        else
                        {
                            m.put(0xb4, m.w(0xac));
                            m.put(0xc0, m.w(0xb8));
                        }
                        m.tail(flag);
                        invoke(guest, env, false, flag);
                        GA2T_CHECK(m.same());
                    }
                    // ---------------------------------------------------------------------------------------- C03644
                    for (uint32_t n : {0u, 1u, 3u, 4u, 5u, 6u, 0xffffffffu})
                        for (uint32_t word48 : {0u, 1u})
                            for (uint32_t wordEc : {kWord, 0u})
                            {
                                Env57 env;
                                junkRegisters(env.ctx, kStack57);
                                prepare(flag, k, n, word48, wordEc, 120u, kMgr);
                                put32(kSelf + 0xc8u, 0x3f000001u);
                                put32(kSelf + 0xccu, 0x40490fdbu);
                                const int32_t sum = Game_SumListSpanValues_C03998(gptr<void>(kMgr), static_cast<int64_t>(static_cast<int32_t>(n - 1u)));
                                const int32_t e = C04015(Game_C04024(gptr<void>(kMgr), static_cast<int64_t>(static_cast<int32_t>(n))));
                                const float f20 = static_cast<float>(times22(sum + static_cast<int32_t>(n)));
                                Model m;
                                m.load();
                                const float base = f20 - fb(0x43b00000u);
                                float cc;
                                if (word48 != 0u)
                                    cc = e < 5 ? base : base + static_cast<float>(times22(e) - 0x58);
                                else
                                    cc = wordEc == kWord ? f20 : base;
                                m.putf(0xcc, cc);
                                float f0;
                                if (flag != 0)
                                {
                                    m.put(0xd0, m.w(0xcc));
                                    m.put(0xc8, m.w(0xcc));
                                    f0 = m.f(0xcc);
                                }
                                else
                                {
                                    m.put(0xe4, 0u);
                                    m.put(0xd0, m.w(0xc8));
                                    f0 = m.f(0xcc);
                                }
                                const float d = f20 - f0;
                                const float u = static_cast<float>(times22(e)) + 10.0f;
                                m.putf(0xb0, d);
                                m.putf(0xbc, u);
                                if (flag != 0)
                                {
                                    m.putf(0xb4, d);
                                    m.putf(0xc0, u);
                                    m.putf(0xac, d);
                                    m.putf(0xb8, u);
                                }
                                else
                                {
                                    m.put(0xb4, m.w(0xac));
                                    m.put(0xc0, m.w(0xb8));
                                }
                                m.tail(flag);
                                invoke(guest, env, true, flag);
                                GA2T_CHECK(m.same());
                            }
                }
        // the manager is created on first use (C00059(0x14) and its constructor); the slot is filled, a second call keeps it
        for (const bool guest : {true, false})
            for (const bool second : {false, true})
            {
                Env57 env;
                junkRegisters(env.ctx, kStack57);
                prepare(1, 1u, 4u, 0u, 0u, 120u, 0u);
                put32(kSelf + 0xc8u, 0x3f000001u);
                invoke(guest, env, second, 1);
                const uint32_t created = get32(kData_Ptr_HistoryMgr_t124);
                GA2T_CHECK(created != 0u && created != kMgr);
                prepare(0, 1u, 4u, 0u, 0u, 120u, created);
                invoke(guest, env, second, 0);
                GA2T_CHECK(get32(kData_Ptr_HistoryMgr_t124) == created);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW124HistoryCgTime);
} // namespace tests
GA2_END_DISC_NS
