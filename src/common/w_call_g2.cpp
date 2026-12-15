#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t reg64(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }
    uint32_t reg32(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(reg64(ctx, index));
    }
    void set64(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], static_cast<int64_t>(value));
    }
    void set32(R5900Context &ctx, unsigned index, uint32_t value)
    {
        set64(ctx, index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    void finishDispatch(uint64_t epoch)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void nestedLoopCheckpoint(R5900Context *&ctx, uint32_t pc, uint32_t branch)
    {
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ctx->pc = pc;
        ctx->branch_pc = branch;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    }

    int32_t callCgSetVisibleFromContext(uint32_t callee)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t manager = reg32(*ctx, 4u);
        const uint32_t object = reg32(*ctx, 5u);
        const int32_t flag = static_cast<int32_t>(reg32(*ctx, 6u));
        const uint32_t kind = object ? field<uint32_t>(gptr<void>(object), 8u) : 0u;
        const uint32_t returnPc = reg32(*ctx, 31u);
        uint32_t result = 0u;
        if (object && kind == 4u)
        {
            auto obj = gptr<void>(object);
            uint32_t flags = field<uint32_t>(obj, 0x10u);
            flags = flag == 0 ? flags & 0xdfffffffu : flags | 0x20000000u;
            if (flag == 0) flags &= 0xfffffff8u;
            else flags |= 0x800u;
            field<uint32_t>(obj, 0x10u) = flags;
            const uint32_t desc = field<uint32_t>(obj, 0x28u);
            const uint32_t count = field<uint32_t>(gptr<void>(desc), 0x14u);
            uint32_t parts = field<uint32_t>(obj, 0x2cu);
            set32(*ctx, 7u, count);
            set32(*ctx, 6u, 0u);
            if (count)
            {
                set32(*ctx, 8u, flag == 0 ? 0xdfffffffu : 0x20000000u);
                set32(*ctx, 3u, parts);
            }
            else
                set32(*ctx, 3u, flag == 0 ? 0xfffffff8u : 4u);
            for (uint32_t i = 0; i < count; ++i)
            {
                parts = field<uint32_t>(obj, 0x2cu);
                const uint32_t part = ::ga2::load<uint32_t>(parts + i * 4u);
                set32(*ctx, 2u, parts + i * 4u);
                set32(*ctx, 6u, i + 1u);
                set32(*ctx, 3u, part);
                set32(*ctx, 4u, i + 1u < count ? 1u : 0u);
                ctx->branch_pc = callee + (flag == 0 ? 0xe0u : 0x90u);
                if (part)
                {
                    uint32_t partFlags = field<uint32_t>(gptr<void>(part), 0x10u);
                    partFlags = flag == 0 ? partFlags & 0xdfffffffu : partFlags | 0x20000000u;
                    field<uint32_t>(gptr<void>(part), 0x10u) = partFlags;
                    set32(*ctx, 2u, partFlags);
                }
                if (i + 1u < count)
                {
                    // C00554's two generated loops checkpoint after the taken BNE-likely delay load.
                    set32(*ctx, 3u, field<uint32_t>(obj, 0x2cu));
                    nestedLoopCheckpoint(ctx, callee + (flag == 0 ? 0xd0u : 0x80u),
                                         callee + (flag == 0 ? 0xf4u : 0xa4u));
                }
            }
            set32(*ctx, 2u, 1u);
            ctx->branch_pc = count == 0u ? callee + (flag == 0 ? 0xb8u : 0x70u)
                                         : callee + (flag == 0 ? 0xe0u : 0xacu);
            result = 1u;
        }
        else
            result = Cg_SetVisible(gptr<void>(manager), gptr<void>(object), flag);
        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 2u, result);
        if (!object)
            ctx->branch_pc = callee;
        else if (kind == 4u)
        {
            // The loop helper retained the last executed branch PC.
        }
        else
        {
            set32(*ctx, 3u, kind);
            // All non-composite objects leave the branch-likely at +0x3c
            // as the last branch before the C00554 JR.
            ctx->branch_pc = callee + 0x3cu;
        }
        ctx->pc = returnPc;
        ctx->in_delay_slot = false;
        return static_cast<int32_t>(result);
    }

    int32_t callCgStartFromContext(uint32_t callee)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const float time = ctx->f[12];
        const uint32_t manager = reg32(*ctx, 4u);
        const uint32_t object = reg32(*ctx, 5u);
        const int32_t mode = static_cast<int32_t>(reg32(*ctx, 6u));
        const uint32_t returnPc = reg32(*ctx, 31u);
        const uint32_t kind = object ? field<uint32_t>(gptr<void>(object), 8u) : 0u;
        const uint32_t flags = object ? field<uint32_t>(gptr<void>(object), 0x10u) : 0u;
        int32_t result = 0;
        if (object && mode == 1 && kind != 0u && kind != 2u)
        {
            ctx->f[0] = 0.0f;
            const bool negative = FPU_C_OLT_S(time, 0.0f);
            if (negative) ctx->fcr31 |= 0x800000u;
            else ctx->fcr31 &= ~0x800000u;
            if (negative)
            {
                result = -1;
                set32(*ctx, 2u, static_cast<uint32_t>(result));
                ctx->branch_pc = callee + 0x30u;
            }
            else
            {
                const uint32_t flagsOut = (flags | 0x20000001u) & 0xfffffffdu;
                field<uint32_t>(gptr<void>(object), 0x10u) = flagsOut;
                set32(*ctx, 4u, 0xfffffffdu);
                set32(*ctx, 3u, flagsOut);
                set32(*ctx, 6u, kind);
                set32(*ctx, 2u, 0u);
                ctx->branch_pc = callee + (static_cast<int32_t>(kind) < 3 ? 0x74u : 0x80u);
                if (kind == 4u)
                {
                    const auto obj = gptr<void>(object);
                    field<uint32_t>(obj, 0x34u) = 0;
                    field<uint32_t>(obj, 0x10u) = flagsOut | 0xf00u;
                    field<uint32_t>(obj, 0x30u) = 0;
                    const auto desc = field<uint32_t>(obj, 0x28u);
                    const auto count = ::ga2::load<uint32_t>(desc + 0x14u);
                    set32(*ctx, 7u, count);
                    set32(*ctx, 6u, 0u);
                    ctx->branch_pc = callee + 0xa0u;
                    if (count) set32(*ctx, 8u, 0x20000000u);
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        const auto parts = field<uint32_t>(obj, 0x2cu);
                        const auto part = ::ga2::load<uint32_t>(parts + i * 4u);
                        set32(*ctx, 6u, i + 1u);
                        set32(*ctx, 3u, part);
                        set32(*ctx, 4u, i + 1u < count);
                        set32(*ctx, 2u, parts + i * 4u);
                        if (part)
                        {
                            auto &bits = field<uint32_t>(gptr<void>(part), 0x10u);
                            bits |= 0x20000000u;
                            set32(*ctx, 2u, bits);
                        }
                        if (i + 1u < count)
                        {
                            set32(*ctx, 3u, field<uint32_t>(obj, 0x2cu));
                            nestedLoopCheckpoint(ctx, callee + 0xb0u, callee + 0xd4u);
                        }
                    }
                    if (count) ctx->branch_pc = callee + 0xdcu;
                    set32(*ctx, 2u, 0u);
                }
            }
            ctx->pc = returnPc;
            ctx->in_delay_slot = false;
            return result;
        }
        result = Cg_Start(time, gptr<void>(manager), gptr<void>(object), mode);
        ctx = ::ga2::g_env.ctx;

        if (!object)
        {
            set32(*ctx, 2u, static_cast<uint32_t>(result));
            ctx->branch_pc = callee;
        }
        else if ((kind == 0u || kind == 2u) && mode == 1)
        {
            ctx->f[0] = 0.0f;
            const bool negative = FPU_C_OLT_S(time, 0.0f);
            if (negative) ctx->fcr31 |= 0x800000u;
            else ctx->fcr31 &= ~0x800000u;
            if (negative)
            {
                set32(*ctx, 2u, static_cast<uint32_t>(result));
                ctx->branch_pc = callee + 0x30u;
            }
            else
            {
                // C00555 loads +0x38 into v1 and masks off the duration high byte.
                set32(*ctx, 3u, field<uint32_t>(gptr<void>(object), 0x38u) & 0x00ffffffu);
                set32(*ctx, 4u, 0xfffffffdu);
                set32(*ctx, 6u, kind);
                set32(*ctx, 2u, static_cast<uint32_t>(result));
                ctx->branch_pc = callee + 0x100u;
            }
        }
        else if ((kind == 0u || kind == 2u) && mode == 2)
        {
            set32(*ctx, 4u, flags);
            if ((flags & 0x20000000u) == 0u)
            {
                set32(*ctx, 2u, static_cast<uint32_t>(result));
                ctx->branch_pc = callee + 0x114u;
            }
            else if ((flags & 2u) != 0u)
            {
                set32(*ctx, 2u, static_cast<uint32_t>(result));
                ctx->branch_pc = callee + 0x120u;
            }
            else
            {
                ctx->f[0] = 0.0f;
                const bool negative = FPU_C_OLT_S(time, 0.0f);
                if (negative) ctx->fcr31 |= 0x800000u;
                else ctx->fcr31 &= ~0x800000u;
                if (negative)
                {
                    set32(*ctx, 2u, static_cast<uint32_t>(result));
                    ctx->branch_pc = callee + 0x130u;
                }
                else
                {
                    set32(*ctx, 3u, 0x00ffffffu);
                    set32(*ctx, 4u, 0xff000000u);
                    set32(*ctx, 2u, static_cast<uint32_t>(result));
                    ctx->branch_pc = callee + (kind == 2u ? 0x148u : 0x15cu);
                }
            }
        }
        else if (mode == 2 && kind != 0u && kind != 2u)
        {
            set32(*ctx, 4u, flags);
            if ((flags & 0x20000000u) == 0u)
            {
                set32(*ctx, 2u, 0u);
                ctx->branch_pc = callee + 0x114u;
            }
            else if ((flags & 2u) != 0u)
            {
                set32(*ctx, 2u, 0u);
                ctx->branch_pc = callee + 0x120u;
            }
            else
            {
                ctx->f[0] = 0.0f;
                const bool negative = FPU_C_OLT_S(time, 0.0f);
                if (negative) ctx->fcr31 |= 0x800000u;
                else ctx->fcr31 &= ~0x800000u;
                if (negative)
                {
                    set32(*ctx, 2u, static_cast<uint32_t>(result));
                    ctx->branch_pc = callee + 0x130u;
                }
                else
                {
                    const uint32_t flagsOut = (flags & 0xfffffffau) | 2u;
                    set32(*ctx, 3u, kind);
                    set32(*ctx, 4u, flagsOut);
                    set32(*ctx, 2u, 0u);
                    if (kind == 1u) ctx->branch_pc = callee + 0x15cu;
                    else if (kind == 4u) ctx->branch_pc = callee + 0x184u;
                    else ctx->branch_pc = callee + 0x170u;
                }
            }
        }
        ctx->pc = returnPc;
        ctx->in_delay_slot = false;
        return result;
    }

    int32_t configWindowTyped(gptr<void> self, int64_t selector)
    {
        const gptr<void> manager(field<uint32_t>(self, 0x20));
        const gptr<void> object(field<uint32_t>(self, 0x24));
        if (selector != 0)
            return Cg_Start(0.0f, manager, object, 1);
        return static_cast<int32_t>(Cg_SetVisible(manager, object, 0));
    }

    // This follows the caller's frame and call setup. The tail-J case returns directly through
    // Cg_Start; ordinary kinds 0 and 2 retain the callee's terminal volatile values.
    int32_t configWindowVfn5(gptr<void> self, int64_t selector, uint32_t entry,
                             uint32_t setVisibleEntry, uint32_t startEntry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || !::ga2::g_env.runtime || ctx->pc != entry)
            return configWindowTyped(self, selector);

        const uint32_t liveSelf = reg32(*ctx, 4u);
        const uint64_t ra = reg64(*ctx, 31u);
        const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
        set32(*ctx, 29u, frame);
        ctx->branch_pc = entry + 4u;
        ctx->pc = entry + 8u;
        ctx->in_delay_slot = true;
        ::ga2::store<uint64_t>(frame, ra); // sd ra in beqz delay slot
        ctx->in_delay_slot = false;

        const bool hide = reg64(*ctx, 5u) == 0u;
        if (!hide)
        {
            set32(*ctx, 5u, field<uint32_t>(gptr<void>(liveSelf), 0x24u));
            set32(*ctx, 6u, 1u);
            set32(*ctx, 4u, field<uint32_t>(gptr<void>(liveSelf), 0x20u));
            set64(*ctx, 7u, 0u);
            ctx->f[12] = 0.0f;
            set64(*ctx, 8u, 0u);
            const uint64_t savedRa = ::ga2::load<uint64_t>(frame);
            set64(*ctx, 31u, savedRa);
            ctx->branch_pc = entry + 0x28u;
            set32(*ctx, 29u, frame + 0x10u);
            ctx->pc = startEntry;
            const int32_t result = callCgStartFromContext(startEntry);
            ctx = ::ga2::g_env.ctx;
            ctx->pc = static_cast<uint32_t>(savedRa);
            return result;
        }

        set32(*ctx, 5u, field<uint32_t>(gptr<void>(liveSelf), 0x24u));
        set32(*ctx, 6u, 0u);
        set32(*ctx, 4u, field<uint32_t>(gptr<void>(liveSelf), 0x20u));
        set32(*ctx, 31u, entry + 0x40u);
        ctx->branch_pc = entry + 0x38u;
        ctx->pc = setVisibleEntry;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const int32_t result = callCgSetVisibleFromContext(setVisibleEntry);
        finishDispatch(epoch);
        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 2u, static_cast<uint32_t>(result));
        ctx->pc = entry + 0x40u;
        const uint64_t restoredRa = ::ga2::load<uint64_t>(reg32(*ctx, 29u));
        set64(*ctx, 31u, restoredRa);
        ctx->branch_pc = entry + 0x44u;
        ctx->pc = entry + 0x48u;
        ctx->in_delay_slot = true;
        set32(*ctx, 29u, reg32(*ctx, 29u) + 0x10u);
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(restoredRa);
        return result;
    }

}

// orig zettai 0x0013e778, mugen-1 0x00140760, mugen-2 0x0013f328, eigou-1 0x00140370, eigou-2 0x00141590; cluster C01055
// CConfigWin0 vtable slot 5: full-width selector; zero hides, nonzero tail-starts the CG object.
int32_t Game_ConfigWin0Vfn5_C01055(gptr<void> self, int64_t selector)
{
#if GA2_DISC_IS(ZETTAI)
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin0Vfn5_C01055, 0x120298u, 0x1203a0u);
#elif GA2_DISC_IS(MUGEN_2)
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin0Vfn5_C01055, 0x120318u, 0x120420u);
#else
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin0Vfn5_C01055, 0x1204b0u, 0x1205b8u);
#endif
}

// orig zettai 0x0013ec00, mugen-1 0x00140b38, mugen-2 0x0013f7b0, eigou-1 0x00140748, eigou-2 0x00141968; cluster C01069
// CConfigWin1 vtable slot 5; full-width selector and callee result are retained.
int32_t Game_ConfigWin1Vfn5_C01069(gptr<void> self, int64_t selector)
{
#if GA2_DISC_IS(ZETTAI)
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin1Vfn5_C01069, 0x120298u, 0x1203a0u);
#elif GA2_DISC_IS(MUGEN_2)
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin1Vfn5_C01069, 0x120318u, 0x120420u);
#else
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin1Vfn5_C01069, 0x1204b0u, 0x1205b8u);
#endif
}

// orig zettai 0x0013f010, mugen-1 0x00140d90, mugen-2 0x0013fbc0, eigou-1 0x001409a0, eigou-2 0x00141bc0; cluster C01077
// CConfigWin2 vtable slot 5; same generated two-arm call sequence.
int32_t Game_ConfigWin2Vfn5_C01077(gptr<void> self, int64_t selector)
{
#if GA2_DISC_IS(ZETTAI)
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin2Vfn5_C01077, 0x120298u, 0x1203a0u);
#elif GA2_DISC_IS(MUGEN_2)
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin2Vfn5_C01077, 0x120318u, 0x120420u);
#else
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin2Vfn5_C01077, 0x1204b0u, 0x1205b8u);
#endif
}

// orig mugen-1 0x00141120, eigou-1 0x00140d30, eigou-2 0x00141f50; cluster C01087
// CConfigWin3 vtable slot 5; absent from Zettai and Mugen 2.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int32_t Game_ConfigWin3Vfn5_C01087(gptr<void> self, int64_t selector)
{
    return configWindowVfn5(self, selector, kAddr_Game_ConfigWin3Vfn5_C01087, 0x1204b0u, 0x1205b8u);
}
#endif

// orig mugen-1 0x001774d8, eigou-1 0x0017b1a0, eigou-2 0x00177ff8; cluster C01889
// Shows and starts the saved object when enabled, then stores the incoming low word at +0x16c only on that path.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int32_t Game_ApplySavedCg_C01889(gptr<void> self, uint64_t value)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_ApplySavedCg_C01889;
    if (!ctx || !::ga2::g_env.runtime || ctx->pc != entry)
    {
        const bool enabled = field<uint32_t>(self, 0x168) != 0u;
        int32_t result = 0;
        if (enabled)
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t rootAddress = 0x002e8fbcu, managerOff = 0x460u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t rootAddress = 0x002f7070u, managerOff = 0x500u;
#else
            constexpr uint32_t rootAddress = 0x002ea06cu, managerOff = 0x460u;
#endif
            const gptr<void> root(::ga2::at<uint32_t>(rootAddress));
            const gptr<void> manager(field<uint32_t>(root, managerOff));
            const gptr<void> object(field<uint32_t>(self, 0x160));
            Cg_SetVisible(manager, object, 1);
            result = Cg_Start(0.0f, manager, object, 1);
            field<uint32_t>(self, 0x16c) = static_cast<uint32_t>(value);
        }
        return result;
    }

    const uint32_t liveSelf = reg32(*ctx, 4u);
    const uint32_t frame = reg32(*ctx, 29u) - 0x20u;
    const uint64_t ra = reg64(*ctx, 31u);
    const uint64_t s0 = reg64(*ctx, 16u), s1 = reg64(*ctx, 17u), s2 = reg64(*ctx, 18u);
    set32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, s0);
    ::ga2::store<uint64_t>(frame + 8u, s1);
    set64(*ctx, 17u, liveSelf);
    ::ga2::store<uint64_t>(frame + 16u, s2);
    ::ga2::store<uint64_t>(frame + 24u, ra);
    const uint32_t enabledWord = field<uint32_t>(gptr<void>(liveSelf), 0x168);
    set32(*ctx, 2u, enabledWord);
    ctx->branch_pc = entry + 0x1cu;
    ctx->pc = entry + 0x20u;
    ctx->in_delay_slot = true;
    set64(*ctx, 18u, reg64(*ctx, 5u));
    ctx->in_delay_slot = false;

    int32_t result = 0;
    if (enabledWord != 0u)
    {
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t rootAddress = 0x002e8fbcu, managerOff = 0x460u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t rootAddress = 0x002f7070u, managerOff = 0x500u;
#else
        constexpr uint32_t rootAddress = 0x002ea06cu, managerOff = 0x460u;
#endif
        const uint32_t object = field<uint32_t>(gptr<void>(reg32(*ctx, 17u)), 0x160);
        set32(*ctx, 5u, object);
        set32(*ctx, 6u, 1u);
        const uint32_t root = ::ga2::at<uint32_t>(rootAddress);
        const uint32_t manager = field<uint32_t>(gptr<void>(root), managerOff);
        set32(*ctx, 2u, root);
        set32(*ctx, 4u, manager); // first JAL delay-slot load
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t setVisibleEntry = 0x1204b0u, startEntry = 0x1205b8u;
#else
        constexpr uint32_t setVisibleEntry = 0x1204b0u, startEntry = 0x1205b8u;
#endif
        set32(*ctx, 31u, entry + 0x40u);
        ctx->branch_pc = entry + 0x38u;
        ctx->pc = setVisibleEntry;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t visibleEpoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const uint32_t visibleResult = static_cast<uint32_t>(callCgSetVisibleFromContext(setVisibleEntry));
        finishDispatch(visibleEpoch);
        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 2u, visibleResult);
        ctx->pc = entry + 0x40u;

        const uint32_t liveSelf2 = reg32(*ctx, 17u);
        const uint32_t liveRoot = ::ga2::at<uint32_t>(rootAddress);
        const uint32_t liveManager = field<uint32_t>(gptr<void>(liveRoot), managerOff);
        set32(*ctx, 3u, liveRoot);
        set32(*ctx, 5u, field<uint32_t>(gptr<void>(liveSelf2), 0x160));
        set32(*ctx, 6u, 1u);
        set32(*ctx, 4u, liveManager);
        set64(*ctx, 7u, 0u);
        ctx->f[12] = 0.0f;
        set32(*ctx, 31u, entry + 0x60u);
        ctx->branch_pc = entry + 0x58u;
        ctx->pc = startEntry;
        ctx->in_delay_slot = true;
        set64(*ctx, 8u, 0u);
        ctx->in_delay_slot = false;
        const uint64_t startEpoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        result = callCgStartFromContext(startEntry);
        finishDispatch(startEpoch);
        ctx = ::ga2::g_env.ctx;
        set32(*ctx, 2u, static_cast<uint32_t>(result));
    }
    ctx = ::ga2::g_env.ctx;
    if (enabledWord != 0u)
    {
        const uint64_t savedValue = reg64(*ctx, 18u);
        const uint32_t liveSelf3 = reg32(*ctx, 17u);
        field<uint32_t>(gptr<void>(liveSelf3), 0x16c) = static_cast<uint32_t>(savedValue);
    }
    const uint32_t liveFrame = reg32(*ctx, 29u);
    set64(*ctx, 16u, ::ga2::load<uint64_t>(liveFrame));
    set64(*ctx, 17u, ::ga2::load<uint64_t>(liveFrame + 8u));
    set64(*ctx, 18u, ::ga2::load<uint64_t>(liveFrame + 16u));
    const uint64_t restoredRa = ::ga2::load<uint64_t>(liveFrame + 24u);
    set64(*ctx, 31u, restoredRa);
    set32(*ctx, 29u, liveFrame + 0x20u);
    ctx->branch_pc = entry + 0x74u;
    ctx->pc = static_cast<uint32_t>(restoredRa);
    ctx->in_delay_slot = false;
    (void)value;
    return result;
}
#endif

// orig eigou-1 0x0020b460; cluster C03739
// Calls Cg_Start(mode 2), clears +8 and stores 100.0f at +0xc.
#if GA2_DISC_IS(EIGOU_1)
int32_t Game_StartCgAndResetTimer_C03739(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_StartCgAndResetTimer_C03739;
    if (!ctx || !::ga2::g_env.runtime || ctx->pc != entry)
    {
        const int32_t r = Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0)),
                                   gptr<void>(field<uint32_t>(self, 4)), 2);
        field<uint32_t>(self, 8) = 0u;
        field<uint32_t>(self, 0xc) = 0x42c80000u;
        return r;
    }
    const uint32_t liveSelf = reg32(*ctx, 4u);
    const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
    const uint64_t s0 = reg64(*ctx, 16u), ra = reg64(*ctx, 31u);
    set32(*ctx, 29u, frame);
    ::ga2::store<uint64_t>(frame, s0);
    set64(*ctx, 16u, liveSelf);
    ::ga2::store<uint64_t>(frame + 8u, ra);
    ctx->f[12] = 0.0f;
    set32(*ctx, 6u, 2u);
    set64(*ctx, 7u, 0u);
    set64(*ctx, 8u, 0u);
    set32(*ctx, 4u, field<uint32_t>(gptr<void>(liveSelf), 0));
    set32(*ctx, 31u, entry + 0x28u);
    ctx->branch_pc = entry + 0x20u;
    ctx->pc = entry + 0x24u;
    ctx->in_delay_slot = true;
    set32(*ctx, 5u, field<uint32_t>(gptr<void>(liveSelf), 4));
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Cg_Start;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const uint64_t epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const int32_t result = callCgStartFromContext(kAddr_Cg_Start);
    finishDispatch(epoch);
    ctx = ::ga2::g_env.ctx;
    set32(*ctx, 2u, static_cast<uint32_t>(result));
    const uint32_t liveSelf2 = reg32(*ctx, 16u);
    field<uint32_t>(gptr<void>(liveSelf2), 8) = 0u;
    set32(*ctx, 1u, 0x42c80000u);
    ctx->f[0] = 100.0f;
    field<uint32_t>(gptr<void>(liveSelf2), 0xc) = 0x42c80000u;
    const uint32_t liveFrame = reg32(*ctx, 29u);
    const uint64_t restoredRa = ::ga2::load<uint64_t>(liveFrame + 8u);
    set64(*ctx, 31u, restoredRa);
    set64(*ctx, 16u, ::ga2::load<uint64_t>(liveFrame));
    set32(*ctx, 29u, liveFrame + 0x10u);
    ctx->branch_pc = entry + 0x44u;
    ctx->pc = static_cast<uint32_t>(restoredRa);
    ctx->in_delay_slot = false;
    return result;
}
#endif

// orig zettai 0x001ff220, mugen-1 0x002188c0, mugen-2 0x00200cc8, eigou-1 0x002254c0, eigou-2 0x00219930; cluster C04075
// Sets +0x50 to one, then starts the object at +0x4c in mode 1.
int32_t Game_StartCgAt48_C04075(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_StartCgAt48_C04075;
    if (!ctx || !::ga2::g_env.runtime || ctx->pc != entry)
    {
        field<uint32_t>(self, 0x50) = 1u;
        return Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48)),
                        gptr<void>(field<uint32_t>(self, 0x4c)), 1);
    }
    const uint32_t liveSelf = reg32(*ctx, 4u);
    const uint32_t frame = reg32(*ctx, 29u) - 0x10u;
    const uint64_t ra = reg64(*ctx, 31u);
    set32(*ctx, 29u, frame);
    set32(*ctx, 2u, 1u);
    ::ga2::store<uint64_t>(frame, ra);
    set32(*ctx, 6u, 1u);
    field<uint32_t>(gptr<void>(liveSelf), 0x50u) = 1u;
    set64(*ctx, 7u, 0u);
    set32(*ctx, 5u, field<uint32_t>(gptr<void>(liveSelf), 0x4c));
    set64(*ctx, 8u, 0u);
    ctx->f[12] = 0.0f;
    set32(*ctx, 31u, entry + 0x2cu);
    ctx->branch_pc = entry + 0x24u;
    ctx->pc = entry + 0x28u;
    ctx->in_delay_slot = true;
    set32(*ctx, 4u, field<uint32_t>(gptr<void>(liveSelf), 0x48));
    ctx->in_delay_slot = false;
    ctx->pc = kAddr_Cg_Start;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const uint64_t epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    const int32_t result = callCgStartFromContext(kAddr_Cg_Start);
    finishDispatch(epoch);
    ctx = ::ga2::g_env.ctx;
    set32(*ctx, 2u, static_cast<uint32_t>(result));
    const uint32_t liveFrame = reg32(*ctx, 29u);
    const uint64_t restoredRa = ::ga2::load<uint64_t>(liveFrame);
    set64(*ctx, 31u, restoredRa);
    ctx->branch_pc = entry + 0x30u;
    ctx->pc = entry + 0x34u;
    ctx->in_delay_slot = true;
    set32(*ctx, 29u, liveFrame + 0x10u);
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(restoredRa);
    return result;
}

GA2_END_DISC_NS
