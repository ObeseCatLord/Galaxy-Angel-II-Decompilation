// Direct-call wrappers for milestone H4. These functions preserve the stock
// caller frame and explicitly hand guest context through their native callees.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t getReg(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t getWord(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(getReg(ctx, index));
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void setReg(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], static_cast<int64_t>(value));
    }

    void setWord(R5900Context &ctx, unsigned index, uint32_t value)
    {
        setReg(ctx, index, signWord(value));
    }

    uint32_t loadWord(uint32_t address)
    {
        return ::ga2::load<uint32_t>(address);
    }

    struct CallCheckpoint
    {
        R5900Context *ctx{};
        PS2Runtime *runtime{};
        uint64_t epoch{};
        uint32_t entry{};
        uint32_t continuation{};
    };

    uint32_t beginFrame(R5900Context &ctx, uint32_t entry)
    {
        ctx.pc = entry;
        const uint32_t frame = getWord(ctx, 29u) - 0x10u;
        setWord(ctx, 29u, frame);
        ::ga2::store<uint64_t>(frame, getReg(ctx, 31u));
        return frame;
    }

    CallCheckpoint dispatchCall(R5900Context &ctx, uint32_t entry,
                                uint32_t jalOffset, uint32_t callee)
    {
        const uint32_t jal = entry + jalOffset;
        const uint32_t continuation = jal + 8u;
        setWord(ctx, 31u, continuation);
        ctx.branch_pc = jal;
        ctx.in_delay_slot = false;
        ctx.pc = callee;

        CallCheckpoint call{&ctx, ::ga2::g_env.runtime, 0u, entry, continuation};
        if (call.runtime)
        {
            call.epoch = call.runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
            call.ctx = ::ga2::g_env.ctx;
        }
        return call;
    }

    void finishCall(CallCheckpoint &call)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = call.continuation;
        ctx->in_delay_slot = false;
        if (call.runtime)
        {
            auto &scheduler = call.runtime->eeScheduler();
            if (scheduler.fiberEpoch() != call.epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
        call.ctx = ::ga2::g_env.ctx;
    }

    void finishFrame(R5900Context &ctx, uint32_t entry, uint32_t jrOffset)
    {
        const uint32_t frame = getWord(ctx, 29u);
        const uint64_t ra = ::ga2::load<uint64_t>(frame);
        setReg(ctx, 31u, ra);
        setWord(ctx, 29u, frame + 0x10u);
        ctx.branch_pc = entry + jrOffset;
        ctx.in_delay_slot = false;
        ctx.pc = static_cast<uint32_t>(ra);
    }

    void finishFrameWithS0(R5900Context &ctx, uint32_t entry, uint32_t jrOffset)
    {
        const uint32_t frame = getWord(ctx, 29u);
        const uint64_t ra = ::ga2::load<uint64_t>(frame + 8u);
        const uint64_t s0 = ::ga2::load<uint64_t>(frame);
        setReg(ctx, 31u, ra);
        setReg(ctx, 16u, s0);
        setWord(ctx, 29u, frame + 0x10u);
        ctx.branch_pc = entry + jrOffset;
        ctx.in_delay_slot = false;
        ctx.pc = static_cast<uint32_t>(ra);
    }

    void setBlendCalleeResidue(R5900Context &ctx, uint32_t object,
                               int32_t mode, uint32_t restart,
                               uint32_t oldMode, float oldProgress, float oldDuration)
    {
        // C00717: daddu a3,a2,zero; lui a2,0x8000; lui at,0x3f00; mtc1 at,f12.
        setWord(ctx, 7u, restart);
        setWord(ctx, 6u, 0x80000000u);
        setWord(ctx, 1u, 0x3f000000u);
        ctx.f[12] = ::ga2::floatFromBits(0x3f000000u);

        // C00718 begins with mtc1 zero,f2 and c.le.s f12,f2. The condition bit
        // is the only FCR31 bit written by this path.
        ctx.f[2] = 0.0f;
        const bool timeIsNonPositive = FPU_C_OLE_S(ctx.f[12], ctx.f[2]);
        ctx.fcr31 = (ctx.fcr31 & ~0x800000u) | (timeIsNonPositive ? 0x800000u : 0u);

        if (restart == 0u)
        {
            // With the fixed positive t=0.5, C00718's old-mode branches leave
            // v1 as the signed loaded mode and f1 as the quotient.
            setWord(ctx, 3u, oldMode);
            ctx.f[1] = FPU_DIV_S(oldProgress, oldDuration);
            if (oldMode == 1u)
            {
                setWord(ctx, 1u, 0x3f800000u);
                ctx.f[0] = 1.0f;
                ctx.f[2] = FPU_SUB_S(ctx.f[0], ctx.f[1]);
            }
            else if (oldMode == 2u)
            {
                ctx.f[2] = ctx.f[1];
            }
            // Mode 0 and all other values branch around the LUI at the old-mode
            // join, leaving the caller's 0x3f000000 in at and f2 at zero.
            if (mode == 1)
                ctx.f[0] = FPU_MUL_S(FPU_SUB_S(1.0f, ctx.f[2]), ctx.f[12]);
            else if (mode == 2)
                ctx.f[0] = FPU_MUL_S(ctx.f[2], ctx.f[12]);
            else
                ctx.f[0] = 0.0f;
        }

        // C00718's last addiu v0,zero,1 survives C00717's JR delay slot.
        setWord(ctx, 2u, 1u);
    }

    void invokeBlendDefaultFromContext()
    {
        constexpr uint32_t blendWrapper = kAddr_Common_SetBlendDefault;
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t nestedFrame = getWord(*ctx, 29u) - 0x10u;
        setWord(*ctx, 29u, nestedFrame);
        ::ga2::store<uint64_t>(nestedFrame, getReg(*ctx, 31u));

        // C00717 copies the caller's restart argument to a3 before loading the
        // blend constant into a2.
        const uint32_t restart = getWord(*ctx, 6u);
        const int32_t mode = static_cast<int32_t>(getWord(*ctx, 5u));
        setWord(*ctx, 7u, restart);
        setWord(*ctx, 6u, 0x80000000u);
        setWord(*ctx, 1u, 0x3f000000u);
        ctx->f[12] = ::ga2::floatFromBits(0x3f000000u);

        if (mode != 0)
        {
            const uint32_t nestedJal = blendWrapper + 0x1cu;
            setWord(*ctx, 31u, blendWrapper + 0x24u);
            ctx->branch_pc = nestedJal;
            ctx->in_delay_slot = false;
            ctx->pc = kAddr_Common_SetBlend;
            auto *runtime = ::ga2::g_env.runtime;
            uint64_t epoch = 0;
            if (runtime)
            {
                epoch = runtime->eeScheduler().fiberEpoch();
                ::ga2::abi::spin(8u);
            }

            ctx = ::ga2::g_env.ctx;
            const uint32_t object = getWord(*ctx, 4u);
            const uint32_t liveRestart = getWord(*ctx, 7u);
            const int32_t liveMode = static_cast<int32_t>(getWord(*ctx, 5u));
            const uint32_t liveA2 = getWord(*ctx, 6u);
            const float liveT = ctx->f[12];
            const uint32_t oldMode = liveRestart == 0u ? field<uint32_t>(gptr<void>(object), 0u) : 0u;
            const float oldProgress = liveRestart == 0u ? field<float>(gptr<void>(object), 0x10u) : 0.0f;
            const float oldDuration = liveRestart == 0u ? field<float>(gptr<void>(object), 0x0cu) : 1.0f;
            Common_SetBlend(gptr<void>(object), liveMode, liveA2, liveRestart, liveT);
            ctx = ::ga2::g_env.ctx;
            setBlendCalleeResidue(*ctx, object, liveMode,
                                  liveRestart, oldMode, oldProgress, oldDuration);
            ctx->branch_pc = kAddr_Common_SetBlend + (liveRestart == 0u ? 0x84u : 0x28u);
            ctx->pc = blendWrapper + 0x24u;
            if (runtime)
            {
                auto &scheduler = runtime->eeScheduler();
                if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
                {
                    scheduler.fiberRearmResumeThrow();
                    throw EeDispatcherTransfer{};
                }
            }
        }

        ctx = ::ga2::g_env.ctx;
        const uint32_t liveFrame = getWord(*ctx, 29u);
        const uint64_t ra = ::ga2::load<uint64_t>(liveFrame);
        setReg(*ctx, 31u, ra);
        setWord(*ctx, 29u, liveFrame + 0x10u);
        ctx->branch_pc = blendWrapper + 0x28u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(ra);
    }
}

// orig zettai 0x00165470, mugen-1 0x0016f718, mugen-2 0x00166f10, eigou-1 0x001733e0, eigou-2 0x00170238; cluster C01702
// Tail-dispatches the spatial-cell lookup for the per-disc map-attribute grid.
int32_t Game_GetMapAttributeCell_C01702(gptr<void> self, float x, float y)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t gridOffset = 0x510u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gridOffset = 0x5c0u;
#else
    constexpr uint32_t gridOffset = 0x520u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_GetMapAttributeCell_C01702)
    {
        const uint32_t grid = field<uint32_t>(self, gridOffset);
        return Game_GetSpatialCellValue_C01773(gptr<void>(grid), x, y);
    }

    const uint32_t frame = getWord(*ctx, 29u) - 0x10u;
    setWord(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, getReg(*ctx, 31u));
    const uint32_t grid = field<uint32_t>(gptr<void>(getWord(*ctx, 4u)), gridOffset);
    setWord(*ctx, 4u, grid);
    const uint64_t ra = ::ga2::load<uint64_t>(frame);
    setReg(*ctx, 31u, ra);
    setWord(*ctx, 29u, frame + 0x10u);
    ctx->pc = kAddr_Game_GetSpatialCellValue_C01773;
    ctx->in_delay_slot = false;
    return Game_GetSpatialCellValue_C01773(gptr<void>(grid), ctx->f[12], ctx->f[13]);
}

// orig zettai 0x001676c0, mugen-1 0x00172080, mugen-2 0x00169160, eigou-1 0x00175d50, eigou-2 0x00172ba0; cluster C01781
// Copies the model payload through C00400 after loading each object's +4 pointer.
void Game_CopyMapAttributeModel_C01781(gptr<void> destination, gptr<const void> source)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_CopyMapAttributeModel_C01781)
    {
        ShortD3_C00400(gptr<void>(field<uint32_t>(destination, 4u)),
                       gptr<const void>(field<uint32_t>(source, 4u)));
        return;
    }

    const uint32_t entry = kAddr_Game_CopyMapAttributeModel_C01781;
    const uint32_t frame = beginFrame(*ctx, entry);
    (void)frame;
    setWord(*ctx, 4u, loadWord(getWord(*ctx, 4u) + 4u));
    const uint32_t src = loadWord(getWord(*ctx, 5u) + 4u);
    setWord(*ctx, 31u, entry + 0x14u);
    ctx->branch_pc = entry + 0x0cu;
    ctx->in_delay_slot = true;
    setWord(*ctx, 5u, src);
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_ShortD3_C00400;

    auto *runtime = ::ga2::g_env.runtime;
    uint64_t epoch = 0;
    if (runtime)
    {
        epoch = runtime->eeScheduler().fiberEpoch();
        ::ga2::abi::spin(8u);
    }
    ShortD3_C00400(gptr<void>(getWord(*::ga2::g_env.ctx, 4u)),
                   gptr<const void>(getWord(*::ga2::g_env.ctx, 5u)));
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entry + 0x14u;
    if (runtime)
    {
        auto &scheduler = runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    finishFrame(*ctx, entry, 0x18u);
}

// orig zettai 0x00167708, mugen-1 0x001720f0, mugen-2 0x001691a8, eigou-1 0x00175dc0, eigou-2 0x00172c10; cluster C01785
// Stores the selected record's word +4 at self +0x1c after the common table walk.
void Game_SaveCurrentRecordWord4_C01785(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_SaveCurrentRecordWord4_C01785)
    {
        const uint32_t result = Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, 4u)));
        field<uint32_t>(self, 0x1cu) = result;
        return;
    }

    const uint32_t entry = kAddr_Game_SaveCurrentRecordWord4_C01785;
    const uint32_t frame = getWord(*ctx, 29u) - 0x10u;
    setWord(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, getReg(*ctx, 16u));
    setReg(*ctx, 16u, getReg(*ctx, 4u));
    ::ga2::store<uint64_t>(frame + 8u, getReg(*ctx, 31u));
    const uint32_t lookup = field<uint32_t>(gptr<void>(getWord(*ctx, 16u)), 4u);
    setWord(*ctx, 4u, lookup);
    const uint32_t jal = entry + 0x10u;
    setWord(*ctx, 31u, entry + 0x18u);
    ctx->branch_pc = jal;
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Common_CurrentRecordWord4;

    auto *runtime = ::ga2::g_env.runtime;
    uint64_t epoch = 0;
    if (runtime)
    {
        epoch = runtime->eeScheduler().fiberEpoch();
        ::ga2::abi::spin(8u);
    }
    ctx = ::ga2::g_env.ctx;
    const uint32_t result = Common_CurrentRecordWord4(gptr<void>(getWord(*ctx, 4u)));
    ctx = ::ga2::g_env.ctx;
    ctx->pc = entry + 0x18u;
    if (runtime)
    {
        auto &scheduler = runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    field<uint32_t>(gptr<void>(getWord(*ctx, 16u)), 0x1cu) = result;
    finishFrameWithS0(*ctx, entry, 0x24u);
}

// orig zettai 0x0017db00, mugen-1 0x00188488, mugen-2 0x0017f5a0, eigou-1 0x0018d470, eigou-2 0x00188fa8; cluster C02137
// Calls the single-word leaf at self + the disc's object displacement, passing a1 unchanged.
void Game_SetModelColumnWord_C02137(gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t objectOffset = 0x650u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t objectOffset = 0x790u;
#else
    constexpr uint32_t objectOffset = 0x6b0u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_SetModelColumnWord_C02137)
    {
        Game_SetWord_C02357(gptr<void>(self.addr + objectOffset), value);
        return;
    }

    const uint32_t entry = kAddr_Game_SetModelColumnWord_C02137;
    beginFrame(*ctx, entry);
    const uint32_t jal = entry + 8u;
    const uint32_t object = getWord(*ctx, 4u) + objectOffset;
    setWord(*ctx, 31u, entry + 0x10u);
    ctx->branch_pc = jal;
    ctx->in_delay_slot = true;
    setWord(*ctx, 4u, object);
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Game_SetWord_C02357;

    auto *runtime = ::ga2::g_env.runtime;
    uint64_t epoch = 0;
    if (runtime)
    {
        epoch = runtime->eeScheduler().fiberEpoch();
        ::ga2::abi::spin(8u);
    }
    ctx = ::ga2::g_env.ctx;
    Game_SetWord_C02357(gptr<void>(getWord(*ctx, 4u)), getWord(*ctx, 5u));
    ctx = ::ga2::g_env.ctx;
    // The zero-cycle leaf returns through JR with its store in the delay slot.
    ctx->branch_pc = kAddr_Game_SetWord_C02357;
    ctx->pc = entry + 0x10u;
    ctx->in_delay_slot = false;
    if (runtime)
    {
        auto &scheduler = runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    finishFrame(*ctx, entry, 0x14u);
    (void)value;
}

// orig mugen-1 0x0015bef0, eigou-1 0x0015df58, eigou-2 0x0015c920; cluster C01458
// Starts the tutorial scene's global blend with mode 1 and restart enabled.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void Game_StartTutorialBlend_C01458()
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t blendAddress = 0x002d2df4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t blendAddress = 0x002e0e74u;
#else
    constexpr uint32_t blendAddress = 0x002d3e74u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_StartTutorialBlend_C01458)
    {
        Common_SetBlendDefault(gptr<void>(::ga2::at<uint32_t>(blendAddress)), 1, 1u);
        return;
    }

    const uint32_t entry = kAddr_Game_StartTutorialBlend_C01458;
    beginFrame(*ctx, entry);
    const uint32_t high = GA2_DISC_IS(EIGOU_1) ? 0x002e0000u : 0x002d0000u;
    setWord(*ctx, 2u, high);
    setWord(*ctx, 4u, ::ga2::at<uint32_t>(blendAddress));
    setWord(*ctx, 5u, 1u);
    const uint32_t jal = entry + 0x14u;
    setWord(*ctx, 31u, entry + 0x1cu);
    ctx->branch_pc = jal;
    ctx->in_delay_slot = true;
    setWord(*ctx, 6u, 1u);
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Common_SetBlendDefault;

    auto call = dispatchCall(*ctx, entry, 0x14u, kAddr_Common_SetBlendDefault);
    ctx = call.ctx ? call.ctx : ::ga2::g_env.ctx;
    invokeBlendDefaultFromContext();
    finishCall(call);
    finishFrame(*::ga2::g_env.ctx, entry, 0x20u);
}
#endif

// orig zettai 0x00147cf8, mugen-1 0x0014aaa0, mugen-2 0x00148560, eigou-1 0x0014bd90, eigou-2 0x0014b628; cluster C01226
// Stores the argument and state bit, then dispatches the global blend in mode 2 without restart.
void Game_SetSceneBlend_C01226(gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t blendAddress = 0x002b68f4u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t blendAddress = 0x002d2df4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t blendAddress = 0x002b83f4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t blendAddress = 0x002e0e74u;
#else
    constexpr uint32_t blendAddress = 0x002d3e74u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Game_SetSceneBlend_C01226)
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t valueOffset = 0x4cu;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t valueOffset = 0x3cu;
#else
        constexpr uint32_t valueOffset = 0x40u;
#endif
        field<uint32_t>(self, valueOffset) = value;
        field<uint32_t>(self, 0u) |= 0x10u;
        Common_SetBlendDefault(gptr<void>(::ga2::at<uint32_t>(blendAddress)), 2, 0u);
        return;
    }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t valueOffset = 0x4cu;
    constexpr uint32_t baseHi = 0x002e0000u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t valueOffset = 0x3cu;
    constexpr uint32_t baseHi = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t valueOffset = 0x40u;
    constexpr uint32_t baseHi = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t valueOffset = 0x40u;
    constexpr uint32_t baseHi = 0x002c0000u;
#else
    constexpr uint32_t valueOffset = 0x40u;
    constexpr uint32_t baseHi = 0x002b0000u;
#endif
    const uint32_t entry = kAddr_Game_SetSceneBlend_C01226;
    beginFrame(*ctx, entry);
    setWord(*ctx, 3u, baseHi);
    setWord(*ctx, 6u, 0u);
    const uint32_t liveSelf = getWord(*ctx, 4u);
    const uint32_t liveValue = getWord(*ctx, 5u);
    field<uint32_t>(gptr<void>(liveSelf), valueOffset) = liveValue;
    setWord(*ctx, 5u, 2u);
    const uint32_t flags = field<uint32_t>(gptr<void>(liveSelf), 0u) | 0x10u;
    field<uint32_t>(gptr<void>(liveSelf), 0u) = flags;
    setWord(*ctx, 2u, flags);
    setWord(*ctx, 4u, ::ga2::at<uint32_t>(blendAddress));
    const uint32_t jal = entry + 0x24u;
    setWord(*ctx, 31u, entry + 0x2cu);
    ctx->branch_pc = jal;
    ctx->in_delay_slot = true;
    setWord(*ctx, 4u, ::ga2::at<uint32_t>(blendAddress));
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Common_SetBlendDefault;

    auto call = dispatchCall(*ctx, entry, 0x24u, kAddr_Common_SetBlendDefault);
    ctx = call.ctx ? call.ctx : ::ga2::g_env.ctx;
    invokeBlendDefaultFromContext();
    finishCall(call);
    ctx = ::ga2::g_env.ctx;
    finishFrame(*ctx, entry, 0x30u);
    (void)value;
}

GA2_END_DISC_NS
