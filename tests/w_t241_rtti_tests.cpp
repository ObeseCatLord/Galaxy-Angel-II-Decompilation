// t241: __tf6CLight (C06187), the same cases as w_camera_rtti_init_tests.cpp with CLight's object, name and addresses.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t22.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace w241t
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntry = 0x00283ad8u, kObjectLui = 0x004e0000u, kObject = 0x004e64f0u, kName = 0x002da080u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntry = 0x0029f870u, kObjectLui = 0x00500000u, kObject = 0x00504070u, kName = 0x002f6890u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntry = 0x00285598u, kObjectLui = 0x004f0000u, kObject = 0x004e8170u, kName = 0x002dbc00u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntry = 0x002ac5f0u, kObjectLui = 0x00510000u, kObject = 0x005128f0u, kName = 0x00304b10u;
#else
        constexpr uint32_t kEntry = 0x002a08f0u, kObjectLui = 0x00500000u, kObject = 0x005054f0u, kName = 0x002f7990u;
#endif
        constexpr uint32_t kEntrySp = 0x001f0000u;
        constexpr uint32_t kReturnPc = 0x00100200u;
        constexpr uint64_t kSavedS0 = 0x1122334455667788ull;
        constexpr uint64_t kSavedS0Upper = 0x9988776655443322ull;
        constexpr uint64_t kSavedRa = 0x00100200u;
        constexpr uint64_t kSavedRaUpper = 0x2233445566778899ull;
        constexpr uint64_t kIncomingA1 = 0xaabbccddeeff0011ull;
        constexpr uint32_t kResumedName = 0x002f1234u;
        constexpr uint64_t kResumedS0 = 0x8877665544332211ull;
        constexpr uint64_t kResumedRa = 0x3344556677889900ull;
        constexpr uint32_t kCanary = 0xcafebabeu;

        struct CheckpointSnapshot
        {
            unsigned count = 0;
            uint32_t pc = 0, branchPc = 0;
            uint64_t sp = 0, spUpper = 0, v0 = 0, a0 = 0, a1 = 0, ra = 0;
        };
        CheckpointSnapshot g_checkpoint;
        bool g_mutateResumeState = false;

        uint64_t reg64(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        uint64_t sign32(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        uint64_t upper64(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[index], 8)));
        }

        bool captureCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            ++g_checkpoint.count;
            g_checkpoint.pc = ctx->pc;
            g_checkpoint.branchPc = ctx->branch_pc;
            g_checkpoint.sp = reg64(*ctx, 29);
            g_checkpoint.spUpper = upper64(*ctx, 29);
            g_checkpoint.v0 = reg64(*ctx, 2);
            g_checkpoint.a0 = reg64(*ctx, 4);
            g_checkpoint.a1 = reg64(*ctx, 5);
            g_checkpoint.ra = reg64(*ctx, 31);
            if (g_mutateResumeState)
            {
                ::ga2::abi::setScalarReg(ctx->r[5], kResumedName);
                const uint32_t frameSp = static_cast<uint32_t>(reg64(*ctx, 29));
                ::ga2::store<uint64_t>(frameSp, kResumedS0);
                ::ga2::store<uint64_t>(frameSp + 8u, kResumedRa);
            }
            return true;
        }

        void prepare(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned i = 1; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(0x1234567800000000ll | (int64_t(i) << 16),
                                          0x8765432100000000ll | (int64_t(i) << 16));
            ctx.pc = kEntry;
            ctx.r[5] = _mm_set_epi64x(static_cast<int64_t>(kIncomingA1), 0x76543210);
            ctx.r[16] = _mm_set_epi64x(static_cast<int64_t>(kSavedS0Upper), static_cast<int64_t>(kSavedS0));
            ctx.r[29] = _mm_set_epi64x(0xdeadbeef00000000ll, kEntrySp);
            ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(kSavedRaUpper), static_cast<int64_t>(kSavedRa));
        }

        void invoke(PS2Runtime &runtime, R5900Context &ctx)
        {
            ::ga2::abi::callin<&__tf6CLight, 0u>(::ga2::g_arena, &ctx, &runtime);
        }

        void checkCold(PS2Runtime &runtime)
        {
            R5900Context ctx{};
            prepare(ctx);
            ::ga2::store<uint32_t>(kObject, 0u);
            ::ga2::store<uint32_t>(kObject + 4u, kCanary);
            ::ga2::store<uint32_t>(kObject + 8u, kCanary ^ 0x11111111u);
            ::ga2::store<uint32_t>(kObject + 0xcu, kCanary ^ 0x22222222u);
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            runtime.eeScheduler().requestStop();
            const uint64_t before = runtime.eeScheduler().eeCycleCount();
            g_checkpoint = {};
            g_mutateResumeState = false;
            const auto oldCheckpoint = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &captureCheckpoint;
            invoke(runtime, ctx);
            ::ga2::abi::g_checkpointService = oldCheckpoint;
            g_mutateResumeState = false;

            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == 8u);
            GA2T_CHECK(g_checkpoint.count == 1u);
            GA2T_CHECK(g_checkpoint.pc == kAddr___user_type_info___user_type_info);
            GA2T_CHECK(g_checkpoint.branchPc == kEntry + 0x24u);
            GA2T_CHECK(g_checkpoint.sp == kEntrySp - 0x10u);
            GA2T_CHECK(g_checkpoint.spUpper == 0xdeadbeef00000000ull);
            GA2T_CHECK(g_checkpoint.v0 == sign32(kObjectLui));
            GA2T_CHECK(g_checkpoint.a0 == kObject && g_checkpoint.a1 == kName);
            GA2T_CHECK(g_checkpoint.ra == kEntry + 0x2cu);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject) == kName);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 4u) == kData_VtblUserTypeInfo_2d66e0);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 8u) == (kCanary ^ 0x11111111u));
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 0xcu) == (kCanary ^ 0x22222222u));
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 0x10u) == kSavedS0);
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 8u) == kSavedRa);
            GA2T_CHECK(reg64(ctx, 2) == kObject && reg64(ctx, 3) == 0u);
            GA2T_CHECK(reg64(ctx, 4) == kObject && reg64(ctx, 5) == kName);
            GA2T_CHECK(reg64(ctx, 16) == kSavedS0 && reg64(ctx, 29) == kEntrySp && reg64(ctx, 31) == kSavedRa);
            GA2T_CHECK(upper64(ctx, 29) == 0xdeadbeef00000000ull);
            GA2T_CHECK(upper64(ctx, 2) == 0x1234567800020000ull);
            GA2T_CHECK(upper64(ctx, 3) == 0x1234567800030000ull);
            GA2T_CHECK(upper64(ctx, 4) == 0x1234567800040000ull);
            GA2T_CHECK(upper64(ctx, 5) == kIncomingA1);
            GA2T_CHECK(upper64(ctx, 16) == kSavedS0Upper && upper64(ctx, 31) == kSavedRaUpper);
            GA2T_CHECK(ctx.pc == kReturnPc);
            GA2T_CHECK(ctx.branch_pc == kEntry + 0x38u && !ctx.in_delay_slot);
        }

        void checkResumedFrame(PS2Runtime &runtime)
        {
            R5900Context ctx{};
            prepare(ctx);
            ::ga2::store<uint32_t>(kObject, 0u);
            ::ga2::store<uint32_t>(kObject + 4u, kCanary);
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            runtime.eeScheduler().requestStop();
            g_checkpoint = {};
            g_mutateResumeState = true;
            const auto oldCheckpoint = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &captureCheckpoint;
            {
                const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
                (void)__tf6CLight();
            }
            ::ga2::abi::g_checkpointService = oldCheckpoint;
            g_mutateResumeState = false;

            GA2T_CHECK(g_checkpoint.count == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject) == kResumedName);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 4u) == kData_VtblUserTypeInfo_2d66e0);
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 0x10u) == kResumedS0);
            GA2T_CHECK(::ga2::load<uint64_t>(kEntrySp - 8u) == kResumedRa);
            GA2T_CHECK(reg64(ctx, 16) == kResumedS0 && reg64(ctx, 31) == kResumedRa);
            GA2T_CHECK(reg64(ctx, 29) == kEntrySp && ctx.pc == static_cast<uint32_t>(kResumedRa));
            GA2T_CHECK(ctx.branch_pc == kEntry + 0x38u && !ctx.in_delay_slot);
        }

        void checkWarm(PS2Runtime &runtime)
        {
            R5900Context ctx{};
            prepare(ctx);
            ::ga2::store<uint32_t>(kObject, 0x80000000u); // lw sign-extends, but the 64-bit bnez is still taken
            ::ga2::store<uint32_t>(kObject + 4u, kCanary);
            ::ga2::store<uint32_t>(kObject + 8u, kCanary ^ 0x11111111u);
            ::ga2::store<uint32_t>(kObject + 0xcu, kCanary ^ 0x22222222u);
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            const uint64_t before = runtime.eeScheduler().eeCycleCount();
            invoke(runtime, ctx);

            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == before);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject) == 0x80000000u);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 4u) == kCanary);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 8u) == (kCanary ^ 0x11111111u));
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 0xcu) == (kCanary ^ 0x22222222u));
            GA2T_CHECK(reg64(ctx, 2) == kObject && reg64(ctx, 3) == sign32(0x80000000u));
            GA2T_CHECK(reg64(ctx, 4) == kObject && reg64(ctx, 5) == 0x76543210u);
            GA2T_CHECK(reg64(ctx, 16) == kSavedS0 && reg64(ctx, 29) == kEntrySp && reg64(ctx, 31) == kSavedRa);
            GA2T_CHECK(upper64(ctx, 3) == 0x1234567800030000ull);
            GA2T_CHECK(upper64(ctx, 4) == 0x1234567800040000ull);
            GA2T_CHECK(upper64(ctx, 5) == kIncomingA1);
            GA2T_CHECK(upper64(ctx, 16) == kSavedS0Upper && upper64(ctx, 31) == kSavedRaUpper);
            GA2T_CHECK(ctx.pc == kReturnPc);
            GA2T_CHECK(ctx.branch_pc == kEntry + 0x38u && !ctx.in_delay_slot);
        }
    }

    int runW241Rtti()
    {
        const int before = counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        installArena();
        PS2Runtime runtime;
#ifdef runNative
        // Checkpoint injection is a native runtime test. Original code executes
        // the JAL directly, so compare the cold and warm guest results separately.
        {
            using namespace w241t;
            R5900Context ctx{};
            prepare(ctx);
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            ::ga2::store<uint32_t>(kObject, 0u);
            ::ga2::store<uint32_t>(kObject + 8u, kCanary);
            invoke(runtime, ctx);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject) == kName);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 4u) == kData_VtblUserTypeInfo_2d66e0);
            GA2T_CHECK(::ga2::load<uint32_t>(kObject + 8u) == kCanary);
            GA2T_CHECK(reg64(ctx, 2) == kObject && reg64(ctx, 29) == kEntrySp && ctx.pc == kReturnPc);
            checkWarm(runtime);
            ::ga2::g_env = kept;
            return counters().failures - before;
        }
#endif
        w241t::checkCold(runtime);
        w241t::checkResumedFrame(runtime);
        w241t::checkWarm(runtime);
        ::ga2::g_env = kept;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW241Rtti);
}
GA2_END_DISC_NS
