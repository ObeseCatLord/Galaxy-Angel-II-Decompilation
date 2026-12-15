#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        uint64_t testReg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        uint64_t signWord(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        void setTestReg(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[index], value);
        }

        template <typename Call>
        void checkChildBitWrapper(Call call, uint32_t entry, uint32_t callee, uint32_t bit)
        {
            constexpr uint32_t object = 0x00900000u;
            constexpr uint32_t child = 0x00b00000u;
            constexpr uint32_t returnPc = 0x00123450u;
            constexpr uint32_t stack = 0x00f00000u;
            const uint32_t patterns[8] = {
                0u, 0xffffffffu, 1u << bit, (1u << bit) - 1u,
                (1u << bit) | 0x80000000u, 0x80000000u,
                0xffffffffu ^ (1u << bit), (1u << bit) | 0x35u};

            for (uint32_t i = 0; i < 8; ++i)
            {
                installArena();
                auto *const previousContext = ::ga2::g_env.ctx;
                auto *const previousRdram = ::ga2::g_env.rdram;
                auto *const previousArena = ::ga2::g_arena;
                auto *const previousRuntime = ::ga2::g_env.runtime;
                ::ga2::g_env.runtime = nullptr;

                R5900Context &ctx = installContext();
                ctx.pc = entry;
                ctx.branch_pc = 0xdeadbeefu;
                ctx.in_delay_slot = true;
                ctx.hi = 0x123456789abcdef0ull;
                ctx.lo = 0xfedcba9876543210ull;
                ctx.fcr31 = 0x00800003u;
                for (unsigned r = 1; r < 32; ++r)
                    setTestReg(ctx, r, 0x1122334455660000ull + r);
                setTestReg(ctx, 4, object);
                setTestReg(ctx, 29, stack);
                setTestReg(ctx, 31, returnPc);
                PS2Runtime runtime;
                runtime.eeScheduler().reset(::ga2::g_arena, ctx);
                ::ga2::g_env.runtime = &runtime;
                const uint64_t cycles = runtime.eeScheduler().eeCycleCount();

                const uint32_t liveChild = (i == 0 || i == 7) ? 0u : child;
                ::ga2::store<uint32_t>(object + 0x10u, liveChild);
                ::ga2::store<uint32_t>(child, patterns[i]);
                const uint32_t expected = liveChild == 0u ? 0u : ((patterns[i] >> bit) & 1u);
                GA2T_CHECK(call(gptr<void>(object)) == expected);
                GA2T_CHECK(testReg(ctx, 2) == expected);
                GA2T_CHECK(testReg(ctx, 4) == signWord(liveChild));
                GA2T_CHECK(testReg(ctx, 29) == stack);
                GA2T_CHECK(testReg(ctx, 31) == returnPc);
                GA2T_CHECK(ctx.pc == returnPc && !ctx.in_delay_slot);
                GA2T_CHECK(ctx.branch_pc == (liveChild == 0u ? entry + 0x28u : callee + 8u));
                GA2T_CHECK(ctx.hi == 0x123456789abcdef0ull && ctx.lo == 0xfedcba9876543210ull);
                GA2T_CHECK(ctx.fcr31 == 0x00800003u);
                GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == cycles);
                for (unsigned r = 1; r < 32; ++r)
                {
                    if (r == 2u || r == 4u || r == 29u || r == 31u)
                        continue;
                    GA2T_CHECK(testReg(ctx, r) == 0x1122334455660000ull + r);
                }
                GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == returnPc);

                ::ga2::g_env.ctx = previousContext;
                ::ga2::g_env.rdram = previousRdram;
                ::ga2::g_arena = previousArena;
                ::ga2::g_env.runtime = previousRuntime;
            }
        }
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runC03439()
    {
        checkChildBitWrapper(Game_GetBit1OfChildAt10_C03439, kAddr_Game_GetBit1OfChildAt10_C03439,
                            kAddr_Game_GetBit1OfWord0, 1u);
        return 0;
    }
    GA2T_REGISTER(runC03439);

    int runC03441()
    {
        checkChildBitWrapper(Game_GetBit4OfChildAt10_C03441, kAddr_Game_GetBit4OfChildAt10_C03441,
                            kAddr_Game_GetBit4OfWord0, 4u);
        return 0;
    }
    GA2T_REGISTER(runC03441);

    int runC03443()
    {
        checkChildBitWrapper(Game_GetBit2OfChildAt10_C03443, kAddr_Game_GetBit2OfChildAt10_C03443,
                            kAddr_Game_GetBit2, 2u);
        return 0;
    }
    GA2T_REGISTER(runC03443);
#endif

#if GA2_DISC_IS(EIGOU_1)
    int runC03445()
    {
        checkChildBitWrapper(Game_GetBit5OfChildAt10_C03445, kAddr_Game_GetBit5OfChildAt10_C03445,
                            kAddr_Game_GetBit5OfWord0, 5u);
        return 0;
    }
    GA2T_REGISTER(runC03445);
#endif
}
GA2_END_DISC_NS
