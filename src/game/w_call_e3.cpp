#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg64(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
    }
    uint32_t reg32(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[r]));
    }
    uint64_t sx(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void set64(R5900Context &ctx, unsigned r, uint64_t v)
    {
        ::ga2::abi::setScalarReg(ctx.r[r], v);
    }
    void set32(R5900Context &ctx, unsigned r, uint32_t v)
    {
        set64(ctx, r, sx(v));
    }
    uint32_t postResult(uint32_t result, unsigned mode)
    {
        if (mode == 1u)
            return result == 0u ? 1u : 0u; // sltiu v0,v0,1 compares the full zero-extended result.
        if (mode == 2u)
            return result != 0u ? 1u : 0u; // sltu v0,zero,v0.
        return result;
    }

    template<class Invoke, class Effects>
    uint32_t callLeaf(uint32_t entry, uint32_t callee, uint32_t manager, uint32_t object,
                      float f12, float f13, uint32_t returnOffset, unsigned mode,
                      Invoke &&invoke, Effects &&effects)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
            return postResult(invoke(f12, f13, manager, object), mode);

        const uint64_t entryRa = reg64(*ctx, 31u);
        const uint32_t frameSp = reg32(*ctx, 29u) - 0x10u;
        set32(*ctx, 29u, frameSp);
        ::ga2::store<uint64_t>(frameSp, entryRa); // sd ra,0(sp)
        set32(*ctx, 5u, object);                  // lw a1,field(self)
        set32(*ctx, 31u, entry + 0x14u);          // jal link
        set32(*ctx, 4u, manager);                 // lw a0,field(self), in the JAL delay slot
        ctx->branch_pc = entry + 0x0cu;
        ctx->in_delay_slot = false;
        ctx->pc = callee;

        auto *const runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u); // the stock JAL dispatch edge
        }

        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return 0u;
        manager = reg32(*ctx, 4u);
        object = reg32(*ctx, 5u);
        f12 = ctx->f[12];
        f13 = ctx->f[13];
        const uint32_t rawResult = invoke(f12, f13, manager, object);

        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return postResult(rawResult, mode);
        effects(*ctx, manager, object, rawResult);
        const uint32_t result = postResult(rawResult, mode);
        set32(*ctx, 2u, result);
        ctx->pc = entry + 0x14u; // callee returns to the caller's ld ra

        if (runtime)
        {
            auto &scheduler = runtime->eeScheduler();
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }

        const uint32_t liveSp = reg32(*ctx, 29u);
        const uint64_t returnRa = ::ga2::load<uint64_t>(liveSp);
        set64(*ctx, 31u, returnRa);                 // ld ra,0(sp)
        const uint32_t returnPc = static_cast<uint32_t>(returnRa);
        set32(*ctx, 29u, liveSp + 0x10u);          // jr delay slot: addiu sp,sp,0x10
        ctx->branch_pc = entry + returnOffset;
        ctx->in_delay_slot = false;
        ctx->pc = returnPc;
        return result;
    }

    void setVisibleEffects(R5900Context &ctx, uint32_t, uint32_t object, uint32_t)
    {
        if (object != 0u)
            set32(ctx, 3u, 0x20000000u); // callee's LUI v1,0x2000 survives the caller's sltiu.
    }
    void setFloatPairEffects(R5900Context &ctx, uint32_t, uint32_t object, uint32_t)
    {
        if (object != 0u && ::ga2::load<uint32_t>(object + 8u) == 4u)
            set32(ctx, 3u, ::ga2::load<uint32_t>(object + 0x10u) | 0x800u);
    }
    void noExtraEffects(R5900Context &, uint32_t, uint32_t, uint32_t) {}

    uint32_t runVisible(uint32_t entry, ::ga2::gptr<void> self, uint32_t recordOffset)
    {
        const uint32_t manager = ::ga2::load<uint32_t>(self.addr + 4u);
        const uint32_t object = ::ga2::load<uint32_t>(self.addr + recordOffset);
        const auto invoke = [](float, float, uint32_t mgr, uint32_t obj)
        { return Cg_TestVisible(::ga2::gptr<void>(mgr), ::ga2::gptr<void>(obj)); };
        return callLeaf(entry, kAddr_Cg_TestVisible, manager, object, 0.0f, 0.0f,
                        0x1cu, 1u, invoke, setVisibleEffects);
    }
    uint32_t runFlag4(uint32_t entry, ::ga2::gptr<void> self)
    {
        const uint32_t manager = ::ga2::load<uint32_t>(self.addr + 4u);
        const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x14u);
        const auto invoke = [](float, float, uint32_t mgr, uint32_t obj)
        { return Cg_TestFlag4(::ga2::gptr<void>(mgr), ::ga2::gptr<void>(obj)); };
        return callLeaf(entry, kAddr_Cg_TestFlag4, manager, object, 0.0f, 0.0f,
                        0x1cu, 2u, invoke, noExtraEffects);
    }

    void runRecordLookup(uint32_t entry, ::ga2::gptr<void> self)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
        {
            const uint32_t child = ::ga2::load<uint32_t>(self.addr + 0x7a4u);
            const uint32_t lookup = ::ga2::load<uint32_t>(child + 8u);
            (void)Common_CurrentRecordWord4(::ga2::gptr<void>(lookup));
            return;
        }

        const uint64_t entryRa = reg64(*ctx, 31u);
        const uint32_t frameSp = reg32(*ctx, 29u) - 0x10u;
        set32(*ctx, 29u, frameSp);
        ::ga2::store<uint64_t>(frameSp, entryRa);
        const uint32_t child = ::ga2::load<uint32_t>(reg32(*ctx, 4u) + 0x7a4u);
        set32(*ctx, 2u, child);
        const uint32_t lookup = ::ga2::load<uint32_t>(child + 8u);
        set32(*ctx, 4u, lookup);
        set32(*ctx, 31u, entry + 0x14u);
        ctx->branch_pc = entry + 0x0cu;
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Common_CurrentRecordWord4;

        auto *const runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u);
        }
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        const uint32_t result = Common_CurrentRecordWord4(::ga2::gptr<void>(reg32(*ctx, 4u)));
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return;
        if (runtime)
        {
            auto &scheduler = runtime->eeScheduler();
            if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }
        (void)result; // the native callee already wrote its complete return-register set.
        const uint32_t liveSp = reg32(*ctx, 29u);
        const uint64_t returnRa = ::ga2::load<uint64_t>(liveSp);
        set64(*ctx, 31u, returnRa);
        set32(*ctx, 29u, liveSp + 0x10u);
        ctx->branch_pc = entry + 0x18u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(returnRa);
    }
}

// orig zettai 0x13e7c8, mugen-1 0x1407b0, mugen-2 0x13f378, eigou-1 0x1403c0, eigou-2 0x1415e0; cluster C01056
// Forwards incoming f12/f13 and the two object words to the stock Cg_SetFloatPair callee.
void E3_Config0_SetFloatPair(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const float first = ctx ? ctx->f[12] : 0.0f;
    const float second = ctx ? ctx->f[13] : 0.0f;
    const uint32_t manager = ::ga2::load<uint32_t>(self.addr + 0x20u);
    const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x24u);
    const auto invoke = [](float a, float b, uint32_t mgr, uint32_t obj)
    { return Cg_SetFloatPair(a, b, ::ga2::gptr<void>(mgr), ::ga2::gptr<void>(obj)); };
    (void)callLeaf(kAddr_E3_Config0_SetFloatPair, kAddr_Cg_SetFloatPair, manager, object,
                   first, second, 0x18u, 0u, invoke, setFloatPairEffects);
}

// orig zettai 0x13ec50, mugen-1 0x140b88, mugen-2 0x13f800, eigou-1 0x140798, eigou-2 0x1419b8; cluster C01070
// Same Cg_SetFloatPair dispatch as C01056 for the second configuration window.
void E3_Config1_SetFloatPair(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const float first = ctx ? ctx->f[12] : 0.0f;
    const float second = ctx ? ctx->f[13] : 0.0f;
    const uint32_t manager = ::ga2::load<uint32_t>(self.addr + 0x20u);
    const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x24u);
    const auto invoke = [](float a, float b, uint32_t mgr, uint32_t obj)
    { return Cg_SetFloatPair(a, b, ::ga2::gptr<void>(mgr), ::ga2::gptr<void>(obj)); };
    (void)callLeaf(kAddr_E3_Config1_SetFloatPair, kAddr_Cg_SetFloatPair, manager, object,
                   first, second, 0x18u, 0u, invoke, setFloatPairEffects);
}

// orig zettai 0x13f060, mugen-1 0x140de0, mugen-2 0x13fc10, eigou-1 0x1409f0, eigou-2 0x141c10; cluster C01078
// Same Cg_SetFloatPair dispatch as C01056 for the third configuration window.
void E3_Config2_SetFloatPair(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const float first = ctx ? ctx->f[12] : 0.0f;
    const float second = ctx ? ctx->f[13] : 0.0f;
    const uint32_t manager = ::ga2::load<uint32_t>(self.addr + 0x20u);
    const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x24u);
    const auto invoke = [](float a, float b, uint32_t mgr, uint32_t obj)
    { return Cg_SetFloatPair(a, b, ::ga2::gptr<void>(mgr), ::ga2::gptr<void>(obj)); };
    (void)callLeaf(kAddr_E3_Config2_SetFloatPair, kAddr_Cg_SetFloatPair, manager, object,
                   first, second, 0x18u, 0u, invoke, setFloatPairEffects);
}

// orig mugen-1 0x141170, eigou-1 0x140d80, eigou-2 0x141fa0; cluster C01088
// Third-disc-only CConfigWin3 wrapper; Zettai and Mugen-2 have no entry.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void E3_Config3_SetFloatPair(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const float first = ctx ? ctx->f[12] : 0.0f;
    const float second = ctx ? ctx->f[13] : 0.0f;
    const uint32_t manager = ::ga2::load<uint32_t>(self.addr + 0x20u);
    const uint32_t object = ::ga2::load<uint32_t>(self.addr + 0x24u);
    const auto invoke = [](float a, float b, uint32_t mgr, uint32_t obj)
    { return Cg_SetFloatPair(a, b, ::ga2::gptr<void>(mgr), ::ga2::gptr<void>(obj)); };
    (void)callLeaf(kAddr_E3_Config3_SetFloatPair, kAddr_Cg_SetFloatPair, manager, object,
                   first, second, 0x18u, 0u, invoke, setFloatPairEffects);
}
#endif

// orig zettai 0x1468a0, mugen-1 0x149658, mugen-2 0x1470d0, eigou-1 0x14a648, eigou-2 0x14a188; cluster C01166
// Tests that the selected record is not visible, matching the caller's sltiu result normalization.
uint32_t E3_TopPage_IsNotVisible(::ga2::gptr<void> self)
{ return runVisible(kAddr_E3_TopPage_IsNotVisible, self, 0x14u); }

// orig zettai 0x1468c8, mugen-1 0x149680, mugen-2 0x147190, eigou-1 0x14a708, eigou-2 0x14a248; cluster C01168
// Returns whether the selected record has Cg flag bit 2 set.
uint32_t E3_TopPage_HasFlag4(::ga2::gptr<void> self)
{ return runFlag4(kAddr_E3_TopPage_HasFlag4, self); }

// orig eigou-1 0x14ab88; cluster C01184
// Gallery top-page counterpart of C01166, available only on Eigou-1.
#if GA2_DISC_IS(EIGOU_1)
uint32_t E3_GalleryTop_IsNotVisible(::ga2::gptr<void> self)
{ return runVisible(kAddr_E3_GalleryTop_IsNotVisible, self, 0x14u); }
#endif

// orig eigou-1 0x14abb0; cluster C01185
// Gallery top-page counterpart of C01168, available only on Eigou-1.
#if GA2_DISC_IS(EIGOU_1)
uint32_t E3_GalleryTop_HasFlag4(::ga2::gptr<void> self)
{ return runFlag4(kAddr_E3_GalleryTop_HasFlag4, self); }
#endif

// orig zettai 0x147160, mugen-1 0x149f98, mugen-2 0x147a08, eigou-1 0x14b440, eigou-2 0x14ab60; cluster C01200
// Tests that the gallery record at +0x14 is not visible.
uint32_t E3_GalleryPage_IsNotVisible(::ga2::gptr<void> self)
{ return runVisible(kAddr_E3_GalleryPage_IsNotVisible, self, 0x14u); }

// orig eigou-1 0x14b648; cluster C01207
// Sound-test counterpart of C01166, available only on Eigou-1.
#if GA2_DISC_IS(EIGOU_1)
uint32_t E3_SoundTest_IsNotVisible(::ga2::gptr<void> self)
{ return runVisible(kAddr_E3_SoundTest_IsNotVisible, self, 0x14u); }
#endif

// orig zettai 0x1478e0, mugen-1 0x14a718, mugen-2 0x148188, eigou-1 0x14ba48, eigou-2 0x14b2e0; cluster C01218
// Tests that the score-attack record word at +0x18 (Mugen-1 and both Eigou discs: +0x1c) is not visible.
uint32_t E3_ScoreAttack_IsNotVisible(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    return runVisible(kAddr_E3_ScoreAttack_IsNotVisible, self, 0x1cu);
#else
    return runVisible(kAddr_E3_ScoreAttack_IsNotVisible, self, 0x18u);
#endif
}

// orig eigou-1 0x2b9790; cluster C06461
// Resolves the selected current-record value through the child's C00405 record table.
#if GA2_DISC_IS(EIGOU_1)
void E3_CurrentRecordValue(::ga2::gptr<void> self)
{ runRecordLookup(kAddr_E3_CurrentRecordValue, self); }
#endif

// orig zettai 0x147320, mugen-1 0x14a158, mugen-2 0x147bc8, eigou-2 0x14ad20; cluster C06753
// Tests whether the BGM-player record is not visible.
#if !GA2_DISC_IS(EIGOU_1)
uint32_t E3_BgmPlayer_IsNotVisible(::ga2::gptr<void> self)
{ return runVisible(kAddr_E3_BgmPlayer_IsNotVisible, self, 0x14u); }
#endif

GA2_END_DISC_NS
