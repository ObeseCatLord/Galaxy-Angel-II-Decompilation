#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kStack = 0x001f0000u;
        constexpr uint32_t kReturn = 0x00102000u;
        constexpr uint32_t kStrings = 0x00900000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kErrnoGlobal = 0x002d20a0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kErrnoGlobal = 0x002ee6a0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kErrnoGlobal = 0x002d3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kErrnoGlobal = 0x002fc7a0u;
#else
        constexpr uint32_t kErrnoGlobal = 0x002ef760u;
#endif
        uint64_t low(const R5900Context &c, unsigned r)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
        }
        void setup(R5900Context &ctx, uint32_t entry)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ::ga2::abi::setScalarReg(ctx.r[29], kStack);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ::ga2::abi::setScalarReg(ctx.r[16], 0x8877665544332211ull);
        }
    }

    int runCallH6()
    {
        const int before = counters().failures;
        installArena();
        auto &seed = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, seed);
        runtime.eeScheduler().bindMainContextForSyscall(seed, ::ga2::g_arena);
        auto &ctx = *runtime.eeScheduler().currentContext();
        ::ga2::g_env.ctx = &ctx;
        auto *previous = ::ga2::g_env.runtime;
        ::ga2::g_env.runtime = &runtime;

        for (uint32_t i = 0; i < 8; ++i)
        {
            installArena();
            setup(ctx, kAddr_Abi_C05607);
            ::ga2::at<uint32_t>(kStrings) = kStrings + 0x40u;
            ::ga2::at<uint32_t>(kStrings + 4u) = kStrings + 0x80u;
            ::ga2::at<uint32_t>(kStrings + 0x40u) = 0u;
            ::ga2::at<uint32_t>(kStrings + 0x80u) = 0u;
            Abi_C05607(::ga2::gptr<const void>(kStrings), ::ga2::gptr<const void>(kStrings + 4u));
            GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 29u) == kStack);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Abi_C05607 + 0x1cu);

            installArena();
            setup(ctx, kAddr_Abi_C05516);
            ::ga2::at<uint32_t>(kStrings) = 0x41414141u;
            ::ga2::at<uint32_t>(kStrings + 4u) = 0u;
            ::ga2::at<uint32_t>(kStrings + 8u) = 0x41414141u;
            ::ga2::at<uint32_t>(kStrings + 12u) = 0u;
            Abi_C05516(::ga2::gptr<const char>(kStrings), ::ga2::gptr<const char>(kStrings + 8u), 0x123456789abcdef0ull);
            GA2T_CHECK(low(ctx, 2u) == 0x123456789abcdef0ull);
            GA2T_CHECK(low(ctx, 16u) == 0x8877665544332211ull);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Abi_C05516 + 0x24u);

            installArena();
            setup(ctx, kAddr_Abi_C05806);
            ::ga2::at<uint32_t>(kErrnoGlobal) = kStrings;
            Abi_C05806();
            GA2T_CHECK(low(ctx, 2u) == 0xffffffffffffffffull);
            GA2T_CHECK(low(ctx, 3u) == 5u && ::ga2::at<uint32_t>(kStrings) == 5u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Abi_C05806 + 0x20u);

            installArena();
            setup(ctx, kAddr_Abi_C05807);
            ::ga2::at<uint32_t>(kErrnoGlobal) = kStrings + 4u;
            Abi_C05807();
            GA2T_CHECK(low(ctx, 2u) == 0xffffffffffffffffull);
            GA2T_CHECK(low(ctx, 3u) == 5u && ::ga2::at<uint32_t>(kStrings + 4u) == 5u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Abi_C05807 + 0x20u);
        }

        ::ga2::g_env.runtime = previous;
        ::ga2::g_env.ctx = &seed;
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallH6);
} // namespace tests
GA2_END_DISC_NS
