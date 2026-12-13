#include "ga2gen.h"

#include "ga2/data_addr_wave_libc_sbrk.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kStack = 0x01fe0000u;
        constexpr uint32_t kReturnPc = 0x00123450u;
        constexpr uint32_t kErrno = 0x00110080u;
        constexpr uint32_t kEnd = 0x00900020u;
        constexpr uint32_t kStatusBase = 0x4a020003u;
        constexpr int64_t kHigh = 0x4545000000000000ll;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kGlobalWord = 0x002d20a0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kGlobalWord = 0x002ee6a0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kGlobalWord = 0x002d3ba0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kGlobalWord = 0x002fc7a0u;
#else
        constexpr uint32_t kGlobalWord = 0x002ef760u;
#endif

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        uint64_t upper(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
        }

        void runCase(PS2Runtime &runtime, R5900Context &ctx, uint32_t oldBreak, int32_t increment,
                     uint32_t initialStatus, uint32_t expectedResult, uint32_t expectedNewBreak,
                     uint32_t expectedErrno, uint64_t expectedDispatches)
        {
            auto *const ram = runtime.memory().getRDRAM();
            ::ga2::store<uint32_t>(kData_Word_Brk_C05801, oldBreak);
            ::ga2::store<uint32_t>(kGlobalWord, kErrno);
            ::ga2::store<uint32_t>(kErrno, 0x7f7f7f7fu);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(kHigh + static_cast<int64_t>(reg), 0x100u + reg);
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<uint64_t>(static_cast<int64_t>(increment)));
            ::ga2::abi::setScalarReg(ctx.r[29], kStack);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturnPc);
            ctx.pc = kAddr_Libc_Sbrk;
            ctx.branch_pc = 0x00123300u;
            ctx.in_delay_slot = false;
            ctx.cop0_status = initialStatus;
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();

            ::ga2::abi::callin<&Libc_Sbrk, 0u>(ram, &ctx, &runtime);

            GA2T_CHECK(static_cast<uint32_t>(low(ctx, 2)) == expectedResult);
            GA2T_CHECK(low(ctx, 3) == (expectedErrno == 0u ? 0x3eu : 12u));
            GA2T_CHECK(::ga2::load<uint32_t>(kData_Word_Brk_C05801) == expectedNewBreak);
            GA2T_CHECK(::ga2::load<uint32_t>(kErrno) == (expectedErrno == 0u ? 0x7f7f7f7fu : expectedErrno));
            GA2T_CHECK(ctx.cop0_status == initialStatus);
            GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kAddr_Libc_Sbrk + 0xa4u && !ctx.in_delay_slot);
            GA2T_CHECK(low(ctx, 29) == kStack && low(ctx, 31) == kReturnPc);
            GA2T_CHECK(low(ctx, 16) == 0x110u && low(ctx, 17) == 0x111u && low(ctx, 18) == 0x112u);
            GA2T_CHECK(upper(ctx, 16) == static_cast<uint64_t>(kHigh + 16));
            GA2T_CHECK(upper(ctx, 17) == static_cast<uint64_t>(kHigh + 17));
            GA2T_CHECK(upper(ctx, 18) == static_cast<uint64_t>(kHigh + 18));
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == expectedDispatches * 8u);
        }
    }

    int runLibcSbrk()
    {
        const int before = ::ga2test::counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return ::ga2test::counters().failures - before;

        uint8_t *const ram = runtime.memory().getRDRAM();
        R5900Context seed{};
        runtime.eeScheduler().reset(ram, seed);
        runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
        runtime.configureGuestHeap(0x00800000u, kEnd);
        R5900Context *const ctx = runtime.eeScheduler().currentContext();
        GA2T_CHECK(ctx != nullptr);
        if (!ctx)
            return ::ga2test::counters().failures - before;

        uint8_t *const oldArena = ::ga2::g_arena;
        ::ga2::g_arena = ram;
        runCase(runtime, *ctx, 0x008ff000u, 0x10, kStatusBase,
                0x008ff000u, 0x008ff010u, 0u, 1u);
        runCase(runtime, *ctx, 0x00900010u, -0x20, kStatusBase | ::ga2::cop0::kStatusEie,
                0x00900010u, 0x008ffff0u, 0u, 1u);
        runCase(runtime, *ctx, 0x00900010u, 0x10, kStatusBase | ::ga2::cop0::kStatusEie,
                0x00900010u, 0x00900020u, 0u, 1u); // equality with EndOfHeap is accepted.
        runCase(runtime, *ctx, 0x00900010u, 0x11, kStatusBase,
                0xffffffffu, 0x00900010u, 12u, 2u);
        runCase(runtime, *ctx, 0x00900010u, 0x11, kStatusBase | ::ga2::cop0::kStatusEie,
                0xffffffffu, 0x00900010u, 12u, 2u);
        runCase(runtime, *ctx, 0x7fffffe0u, 0x40, kStatusBase,
                0xffffffffu, 0x7fffffe0u, 12u, 2u); // ADDU wraps to a sign-extended high word before SLTU.
        ::ga2::g_arena = oldArena;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runLibcSbrk);
}
GA2_END_DISC_NS
