#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <array>
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00a00000u;
        constexpr uint32_t kObject = 0x00a01000u;
        constexpr uint32_t kTable = 0x00a02000u;
        constexpr uint32_t kEntry = 0x80a03000u;
        constexpr uint32_t kEntrySp = 0x01fee000u;
        constexpr uint32_t kReturnPc = 0x00101200u;
        constexpr uint64_t kUpper = 0xfeeedcbaa8700000ull;

        struct Capture
        {
            uint32_t pc, branchPc, frameSp;
            uint64_t a0, a1, ra, savedRa, cycles;
            bool inDelaySlot;
        } g_capture{};

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        bool observeSelector(PS2Runtime &runtime, R5900Context *ctx)
        {
            const uint32_t stack = static_cast<uint32_t>(low(*ctx, 29));
            g_capture = {ctx->pc, ctx->branch_pc, stack, low(*ctx, 4), low(*ctx, 5), low(*ctx, 31),
                         ::ga2::load<uint64_t>(stack), runtime.eeScheduler().eeCycleCount(), ctx->in_delay_slot};
            return true;
        }
    }

    int runLodEntrySelectorCheckpoints()
    {
        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        // Use the runtime's mapped arena so a KSEG0 pointer can alias physical RAM.
        struct RestoreArena
        {
            uint8_t *previous;
            ~RestoreArena() { ::ga2::g_arena = previous; }
        } restore{::ga2::g_arena};
        ::ga2::g_arena = runtime.memory().getRDRAM();
        R5900Context ctx{};
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        auto previousService = ::ga2::abi::g_checkpointService;
        ::ga2::abi::g_checkpointService = &observeSelector;

        ::ga2::store<uint32_t>(kSelf + 4u, kObject);
        ::ga2::store<uint32_t>(kObject + 0x44u, kTable);
        ::ga2::store<uint32_t>(kTable + 4u, kEntry);
        constexpr uint32_t kPhysicalEntry = kEntry & 0x1ffffffu;

        struct Input
        {
            uint32_t state, first, second, flag;
            uint32_t scale, enabled;
        };
        constexpr std::array<Input, 4> cases{{
            {0xffffffffu, 0x41200000u, 0x40a00000u, 0u, 0x99999999u, 0u},
            {0u, 0xbf800000u, 0x40a00000u, 0x80000000u, 0x40a00000u, 0u},
            {0u, 0x41200000u, 0x40a00000u, 0x3f800000u, 0x41200000u, 1u},
            {0u, 0x7fc01234u, 0x40a00000u, 0x7fc05678u, 0x7fc01234u, 1u},
        }};

        for (const Input &input : cases)
        {
            ::ga2::store<uint32_t>(kPhysicalEntry + 4u, input.state);
            ::ga2::store<uint32_t>(kPhysicalEntry + 0xcu, input.flag);
            ::ga2::store<uint32_t>(kPhysicalEntry + 0x10u, input.first);
            ::ga2::store<uint32_t>(kPhysicalEntry + 0x14u, input.second);
            ::ga2::store<uint32_t>(kObject + 0x100u, 0x22222222u);
            ::ga2::store<uint32_t>(kObject + 0x104u, 0x99999999u);
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kUpper + reg), static_cast<int64_t>(0xabc00000u + reg));
            ::ga2::abi::setScalarReg(ctx.r[4], kSelf);
            ::ga2::abi::setScalarReg(ctx.r[5], 0xfedcba9800000001ull);
            ::ga2::abi::setScalarReg(ctx.r[29], kEntrySp);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturnPc);
            ctx.f[0] = 3.0f;
            ctx.f[1] = 5.0f;
            ctx.fcr31 = 0x00a00000u;
            ctx.pc = kAddr_CLODModel_vfn_5;
            ctx.branch_pc = 0x001011f8u;
            ctx.in_delay_slot = false;
            g_capture = {};
            const uint64_t cycleStart = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&CLODModel_vfn_5, 0u>(::ga2::g_arena, &ctx, &runtime);

            GA2T_CHECK(g_capture.pc == kAddr_Common_SelectEntryByIndex);
            GA2T_CHECK(g_capture.branchPc == kAddr_CLODModel_vfn_5 + 8u && !g_capture.inDelaySlot);
            GA2T_CHECK(g_capture.frameSp == kEntrySp - 0x10u && g_capture.savedRa == kReturnPc);
            GA2T_CHECK(g_capture.ra == kAddr_CLODModel_vfn_5 + 0x10u);
            GA2T_CHECK(g_capture.a0 == kObject && g_capture.a1 == 0xfedcba9800000001ull);
            GA2T_CHECK(g_capture.cycles == cycleStart + 8u && runtime.eeScheduler().eeCycleCount() == cycleStart + 8u);
            GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kAddr_CLODModel_vfn_5 + 0x14u && !ctx.in_delay_slot);
            GA2T_CHECK(low(ctx, 4) == kObject && low(ctx, 6) == kTable && low(ctx, 29) == kEntrySp);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 0x50u) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 0x100u) == input.enabled && ::ga2::load<uint32_t>(kObject + 0x104u) == input.scale);
            for (unsigned reg = 1; reg < 32; ++reg)
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8))) == kUpper + reg);
            if (input.state == 0xffffffffu)
            {
                GA2T_CHECK(low(ctx, 2) == 0xffffffff80a03000ull && low(ctx, 3) == 0xffffffffffffffffull);
                GA2T_CHECK(ctx.f[0] == 3.0f && ctx.f[1] == 5.0f && ctx.fcr31 == 0x00a00000u);
            }
            else
            {
                GA2T_CHECK(low(ctx, 2) == 1u && low(ctx, 3) == 0xffffffff80a03000ull);
                GA2T_CHECK(low(ctx, 1) == 0xffffffffbf800000ull);
                GA2T_CHECK(std::bit_cast<uint32_t>(ctx.f[0]) == input.flag && ctx.f[1] == 0.0f);
                GA2T_CHECK(ctx.fcr31 == (input.enabled ? 0x00200000u : 0x00a00000u));
            }
        }
        ::ga2::abi::g_checkpointService = previousService;
        return counters().failures - before;
    }
    GA2T_REGISTER(runLodEntrySelectorCheckpoints);
}
GA2_END_DISC_NS
