// t155: art-free tests of C01672 (Game_DirectionToRandomEntry_C01672, mugen-1, eigou-1, eigou-2). The success path is checked
// against entry vector - object vector (identity matrices make C02352 return the entry vector); the fallback is compared with a
// direct call of C01673 on the same start state. The layout of the C01673 inputs follows tests/w_t87_tests.cpp.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCountW = 0x224u, kLimit = 0x228u, kSecond = 0x2ecu, kState = 0x14u, kScaleOff = 0x7c0u, kLink = 0x360u,
                           kHolderOff = 0x764u;
#else
        constexpr uint32_t kCountW = 0x218u, kLimit = 0x21cu, kSecond = 0x2d8u, kState = 0xAu, kScaleOff = 0x6e0u, kLink = 0x340u,
                           kHolderOff = 0x684u;
#endif
        constexpr uint32_t kA = 0x00180000u, kB = 0x00181000u, kOut = 0x00182000u, kHolder = 0x00185000u, kTable = 0x00186000u,
                           kEntry = 0x00190000u, kMatrix = 0x001a0000u;
        constexpr uint32_t kWords[13] = {0, 0, 0, 2, 0, 0, 60, 2, 80, 2, 100, 0, 140};

        void putF(uint32_t at, float v) { put32(at, floatBitsOf(v)); }

        // count entries of the table; `good` marks those with a positive count word
        void seed(uint32_t count, uint32_t good, uint32_t firstWord, uint32_t state)
        {
            put32(kData_RandomIndex, 0xffffffffu);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kData_RandomState + 4u * i, i < 13u ? kWords[i] : 0u);
            put32(kData_RandomState, firstWord);
            for (uint32_t i = 1u; i < 13u; ++i)
                put32(kData_RandomState + 4u * i, kWords[i - 1u] + 60u);
            putF(kA + 0x190, 1000.0f);
            putF(kA + 0x194, 0.0f);
            putF(kA + 0x198, 0.0f);
            putF(kA + 0x19c, 5.0f);
            putF(kB + 0x190, 0.5f);
            putF(kB + 0x194, -2.0f);
            putF(kB + 0x198, 3.0f);
            putF(kB + 0x19c, 2.0f);
            put32(kA + kCountW, 10u);
            put32(kA + kLimit, 10u);
            put32(kA + kSecond, 5u);
            put32(kB + 0x16c, state);
            putF(kB + kScaleOff, 8.0f);
            put32(kA + kLink, kB);
            put32(kB + kHolderOff, kHolder);
            put32(kHolder + 8u, kTable);
            put32(kHolder + 12u, kTable + 4u * count);
            for (uint32_t k = 0; k < 8u; ++k)
            {
                const uint32_t e = kEntry + 0x100u * k, m = kMatrix + 0x100u * k;
                put32(kTable + 4u * k, e);
                put32(e + 0x8Cu, (good >> k) & 1u);
                put32(e + 8u, m);
                for (uint32_t i = 0; i < 16u; ++i)
                    putF(m + 0x90u + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
                for (uint32_t i = 0; i < 4u; ++i)
                    putF(e + 0xD0u + 4u * i, 100.0f * static_cast<float>(k + 1u) + static_cast<float>(i));
            }
            put32(kOut + 12u, 0x12345678u);
        }

        // Both runs start from the same VU0 state (C01673 reads registers it leaves changed).
        void resetVu(R5900Context &ctx)
        {
            for (int i = 1; i < 32; ++i)
                ctx.vu0_vf[i] = _mm_setzero_ps();
            ctx.vu0_acc = _mm_setzero_ps();
            ctx.vu0_q = 1.0f;
        }

        const std::vector<Range> kRanges = {{kA, 0x800u}, {kB, 0x800u}, {kOut, 0x40u}, {kData_RandomIndex, 4u}, {kData_RandomState, 0x828u}};

        // success: entry `k` is taken
        void foundCase(uint32_t count, uint32_t good, uint32_t firstWord, uint32_t k, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            seed(count, good, firstWord, kState);
            env.prepare();
            invoke<&Game_DirectionToRandomEntry_C01672>(env, guest, kAddr_Game_DirectionToRandomEntry_C01672, 0xdeadbeefu,
                                                        gptr<void>(kOut), gptr<void>(kA), int32_t{20});
            const float object[4] = {0.5f, -2.0f, 3.0f, 2.0f};
            for (uint32_t i = 0; i < 4u; ++i)
            {
                const float entry = 100.0f * static_cast<float>(k + 1u) + static_cast<float>(i);
                GA2T_CHECK(get32(kOut + 4u * i) == floatBitsOf(entry - object[i]));
            }
            GA2T_CHECK(get32(kData_RandomIndex) == 0u); // one draw
            GA2T_CHECK(get32(kStack - 0x70u + 0x10u) == 20u);
            GA2T_CHECK(get64(kStack - 0x70u + 0x20u) == pattern(16) && get64(kStack - 0x70u + 0x60u) == pattern(30) &&
                       get64(kStack - 0x70u + 0x68u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

        // fallback: C01673 on the same state, after the draws the function has made
        void fallbackCase(uint32_t count, uint32_t good, uint32_t firstWord, uint32_t state, uint32_t draws, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            seed(count, good, firstWord, state);
            const std::vector<uint8_t> start = grab(kRanges);
            env.prepare();
            resetVu(env.ctx);
            for (uint32_t i = 0; i < draws; ++i)
                (void)Common_RandomNext31();
            Game_RandomDirection_C01673(0xdeadbeefu, gptr<void>(kOut), gptr<void>(kA), gptr<void>(kB), -100);
            const std::vector<uint8_t> expected = grab(kRanges);
            GA2T_CHECK(expected != start);
            restore(kRanges, start);
            env.prepare();
            resetVu(env.ctx);
            invoke<&Game_DirectionToRandomEntry_C01672>(env, guest, kAddr_Game_DirectionToRandomEntry_C01672, 0xdeadbeefu,
                                                        gptr<void>(kOut), gptr<void>(kA), int32_t{-100});
            GA2T_CHECK(grab(kRanges) == expected);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW155Target()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            // n = 5: divisor 4, draw = word >> 1
            foundCase(5u, 0xffu, 2u * 2u, 2u, guest);          // draw 2: entry 2 at once
            foundCase(5u, 0x01u, 2u * 7u, 0u, guest);          // draw 7 -> 3, searched downward to 0
            foundCase(5u, 0x04u, 2u * 4u, 2u, guest);          // draw 4 -> 0: tries 0, 1, then 2
            foundCase(5u, 0x02u, 0x80000001u, 1u, guest);      // the draw is the word >> 1 (non-negative): 0x40000000 -> 0
            fallbackCase(5u, 0x10u, 2u * 2u, kState, 1u, guest); // only an entry past the divisor: four tries fail
            fallbackCase(5u, 0xffu, 2u * 2u, kState + 1u, 0u, guest); // another state: no draw
#if GA2_DISC_IS(EIGOU_1)
            // n - 1 < 2: divisor 1, entry 0 (also for n = 1 and n = 0)
            foundCase(1u, 0x01u, 2u * 9u, 0u, guest);
            foundCase(2u, 0x01u, 2u * 9u, 0u, guest);
            foundCase(0u, 0x01u, 2u * 9u, 0u, guest);
            fallbackCase(3u, 0x04u, 2u * 9u, kState, 1u, guest); // divisor 2: entries 1 and 0 (only 2 is good)
#else
            foundCase(2u, 0x01u, 2u * 9u, 0u, guest); // divisor 1
            fallbackCase(3u, 0x04u, 2u * 9u, kState, 1u, guest);
            fallbackCase(1u, 0xffu, 2u * 9u, kState, 1u, guest); // divisor 0: the break, then the fallback
#endif
        }
#if !GA2_DISC_IS(EIGOU_1)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                seed(1u, 0xffu, 2u * 9u, kState);
                env.prepare();
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_status = 0u;
                invoke<&Game_DirectionToRandomEntry_C01672>(env, false, kAddr_Game_DirectionToRandomEntry_C01672, 0u, gptr<void>(kOut),
                                                            gptr<void>(kA), int32_t{0});
                GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u); // breakpoint
                GA2T_CHECK(env.ctx.cop0_epc == kAddr_Game_DirectionToRandomEntry_C01672 + 0x6Cu);
            }
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155Target);
}
GA2_END_DISC_NS
#endif
