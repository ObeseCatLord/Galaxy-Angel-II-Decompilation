// t237: the sound source controls (CSpaceSoundSourceControl*): the two "shot" constructors, their destructors and the
// copy-and-acquire initialiser of one more variant.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The distance model offsets the second group of discs has at +0x20 of the parameters.
    constexpr bool kNear237 = !GA2_FAMILY_IS(A);

    // The volume clip of one slot: v = (p[+0x10] + p[+0x14] * d) + p[+0x18] * d * d for the distance d (on families B
    // and C less p[+0x20], and not below 0), x = 1024 / v (1024 when v is not positive) times self[+0x1c], at most
    // 1024, cut to an integer. Every bit that is clear in word +0x14 of the handle list is then set, and a result of
    // 0x401 or more (as a 64-bit value) becomes 0x400. `handles` is the global pointer read before the distance call.
    int64_t clip237(uint32_t self, uint32_t params, uint32_t handles)
    {
        float d = Common_DistanceToKeyedEntry_C00906(gptr<void>(self));
        if constexpr (kNear237)
        {
            const float rest = d - load<float>(params + 0x20u);
            d = rest < 0.0f ? 0.0f : rest;
        }
        const float scale = load<float>(self + 0x1cu);
        const float c1 = load<float>(params + 0x14u);
        const float c2 = load<float>(params + 0x18u);
        const float c0 = load<float>(params + 0x10u);
        const float v = (c0 + c1 * d) + (c2 * d) * d;
        float x = 1024.0f;
        if (Libgcc_cmpdf2(Libgcc_extendsfdf2(v), 0u) > 0)
            x = ::ga2::fdivS(x, v);
        x = x * scale;
        if (1024.0f < x)
            x = 1024.0f;
        const int64_t word = static_cast<int32_t>(load<uint32_t>(handles + 0x14u));
        const int64_t value = static_cast<int64_t>(::ga2::cvtWS(x)) | ~word;
        return value < 0x401 ? value : 0x400;
    }

    // the saves of the shot sources' destructors, C00830 on the slots, the base table, and the release to the pool
    void destroyShot237(gptr<void> self, uint64_t flags, uint32_t table, const uint32_t *slots, uint32_t count,
                        uint64_t slotFlags, uint32_t frameRa, bool savesS2)
    {
        {
            ::ga2::GuestFrame frame(0x20u);
            w114::save(frame, 0x0u, w114::kS0);
            w114::save(frame, 0x8u, w114::kS1);
            if (savesS2)
                w114::save(frame, 0x10u, w114::kS2);
            w114::save(frame, frameRa, w114::kRa);
            store<uint32_t>(self.addr, table);
            for (uint32_t i = 0; i < count; ++i)
                (void)Game_DestroyVoiceSlot_C00830(gptr<void>(self.addr + slots[i]), slotFlags);
            store<uint32_t>(self.addr, kData_Vtbl_SourceImp_t237);
        }
        if ((flags & 1u) != 0u)
            AxlFixedMemPool_Free(gptr<void>(kData_Pool_SoundSource_t237), self);
    }
}

// orig zettai 0x00284998, mugen-1 0x002a0730, mugen-2 0x00286458, eigou-1 0x002ad4b0, eigou-2 0x002a17b0; cluster C06209
// CSpaceSoundSourceControlKeep1::vfn_3 (vtable name), the destructor: the voice slot (+0x80, +0x90 on families B and C)
// destroyed, the base table stored; bit 0 of the flags returns the object to the pool. Frame 0x20: s0 +0, s1 +8,
// ra +0x10.
void CSpaceSoundSourceControlKeep1_vfn_3(gptr<void> self, uint64_t flags)
{
    static const uint32_t slots[]{kNear237 ? 0x90u : 0x80u};
    destroyShot237(self, flags, kData_Vtbl_SourceKeep1_t237, slots, 1u, 0u, 0x10u, false);
}

// orig zettai 0x00284af0, mugen-1 0x002a0888, mugen-2 0x002865b0, eigou-1 0x002ad608, eigou-2 0x002a1908; cluster C06211
// CSpaceSoundSourceControlKeep2::vfn_3 (vtable name): as Keep1 with two slots (+0xb0 then +0x80; +0xd0 then +0x90 on
// families B and C).
void CSpaceSoundSourceControlKeep2_vfn_3(gptr<void> self, uint64_t flags)
{
    static const uint32_t slots[]{kNear237 ? 0xd0u : 0xb0u, kNear237 ? 0x90u : 0x80u};
    destroyShot237(self, flags, kData_Vtbl_SourceKeep2_t237, slots, 2u, 0u, 0x10u, false);
}

// orig zettai 0x00284d40, mugen-1 0x002a0ad8, mugen-2 0x00286800, eigou-1 0x002ad858, eigou-2 0x002a1b58; cluster C06216
// CSpaceSoundSourceControlShot1::vfn_3 (vtable name): the same with the slot at +0x24.
void CSpaceSoundSourceControlShot1_vfn_3(gptr<void> self, uint64_t flags)
{
    static const uint32_t slots[]{0x24u};
    destroyShot237(self, flags, kData_Vtbl_SourceShot1_t237, slots, 1u, 0u, 0x10u, false);
}

// orig zettai 0x00284e98, mugen-1 0x002a0c30, mugen-2 0x00286958, eigou-1 0x002ad9b0, eigou-2 0x002a1cb0; cluster C06218
// CSpaceSoundSourceControlShot2::vfn_3 (vtable name): the slots at +0x28 then +0x24 destroyed with flags 2. Frame 0x20:
// s0 +0, s1 +8, s2 +0x10, ra +0x18.
void CSpaceSoundSourceControlShot2_vfn_3(gptr<void> self, uint64_t flags)
{
    static const uint32_t slots[]{0x28u, 0x24u};
    destroyShot237(self, flags, kData_Vtbl_SourceShot2_t237, slots, 2u, 2u, 0x18u, true);
}

// orig zettai 0x001303e0, mugen-1 0x00130ce0, mugen-2 0x00130aa0, eigou-1 0x00130e40, eigou-2 0x00130ce0; cluster C00849
// Constructor of the one-voice shot source (CSpaceSoundSourceControlShot1's table): base constructor, an entry acquired
// for the slot at +0x24 with the parameters' first word, then its volume clip and its heading are set (not started; the
// last call is a jump). Frame 0x40: s0..s3 +0..0x18, ra +0x20, f20 +0x28, f21 +0x30, f22 +0x38.
void Common_ConstructShotSource1_C00849(gptr<void> self, uint32_t a, int32_t b, gptr<void> params, float c)
{
    const uint32_t o = self.addr;
    const gptr<void> slot(o + 0x24u);
    int64_t heading = 0;
    {
        ::ga2::GuestFrame frame(0x40u);
        for (uint32_t i = 0; i < 4u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        store<float>(frame.addr() + 0x38u, ::ga2::g_env.ctx->f[22]);
        store<float>(frame.addr() + 0x30u, ::ga2::g_env.ctx->f[21]);
        store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
        w114::save(frame, 0x20u, w114::kRa);
        CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(self, a, b, c);
        store<uint32_t>(o, kData_Vtbl_SourceShotBase_t237);
        (void)Common_AcquireEntryAngle(slot, static_cast<int32_t>(load<uint32_t>(params.addr)), 0x400u, 0, 0u, 0u);
        store<uint32_t>(o, kData_Vtbl_SourceShot1_t237);
        const uint32_t handles = load<uint32_t>(kData_Ptr_HandleList_t237);
        Game_SetVoiceClip_C00837(slot, clip237(o, params.addr, handles), 0u);
        heading = Common_HeadingOfTransformedPoint_C00858(self);
    }
    Game_SetVoiceAngle_C00838(slot, heading, 0u);
}

// orig zettai 0x00130528, mugen-1 0x00130e48, mugen-2 0x00130be8, eigou-1 0x00130fa8, eigou-2 0x00130e48; cluster C00850
// Constructor of the two-voice shot source (CSpaceSoundSourceControlShot2's table): as C00849 for the slots +0x24 and
// +0x28, each with the volume clip of its own parameter block (both acquired with the first block's word) and the one
// heading. Frame 0x80 (0x90 on families B and C): the second block's address +0, the heading +4 (B, C), s0..fp
// +0x10..+0x50, ra +0x58, f20..f23 (f24) from +0x60.
void Common_ConstructShotSource2_C00850(gptr<void> self, uint32_t a, int32_t b, gptr<void> params0,
                                        gptr<void> params1, float c)
{
    const uint32_t o = self.addr;
    ::ga2::GuestFrame frame(kNear237 ? 0x90u : 0x80u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x38u, w114::kS5);
    w114::save(frame, 0x40u, 22u);
    w114::save(frame, 0x48u, 23u);
    w114::save(frame, 0x50u, 30u);
    if constexpr (kNear237)
        store<float>(sp + 0x80u, ::ga2::g_env.ctx->f[24]);
    store<float>(sp + 0x78u, ::ga2::g_env.ctx->f[23]);
    store<uint32_t>(sp, params1.addr);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x58u, w114::kRa);
    store<float>(sp + 0x70u, ::ga2::g_env.ctx->f[22]);
    store<float>(sp + 0x68u, ::ga2::g_env.ctx->f[21]);
    store<float>(sp + 0x60u, ::ga2::g_env.ctx->f[20]);
    CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(self, a, b, c);
    const int32_t sound = static_cast<int32_t>(load<uint32_t>(params0.addr));
    store<uint32_t>(o, kData_Vtbl_SourceShotBase_t237);
    (void)Common_AcquireEntryAngle(gptr<void>(o + 0x24u), sound, 0x400u, 0, 0u, 0u);
    (void)Common_AcquireEntryAngle(gptr<void>(o + 0x28u), sound, 0x400u, 0, 0u, 0u);
    store<uint32_t>(o, kData_Vtbl_SourceShot2_t237);
    const int64_t heading = Common_HeadingOfTransformedPoint_C00858(self);
    if constexpr (kNear237)
        store<uint32_t>(sp + 4u, static_cast<uint32_t>(heading));
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t params = i != 0u ? load<uint32_t>(sp) : params0.addr;
        const uint32_t handles = load<uint32_t>(kData_Ptr_HandleList_t237);
        const gptr<void> slot(o + (i != 0u ? 0x28u : 0x24u));
        Game_SetVoiceClip_C00837(slot, clip237(o, params, handles), 0u);
        Game_SetVoiceAngle_C00838(slot, heading, 0u);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00132ef0, eigou-1 0x00133050, eigou-2 0x00132ef0; cluster C00907
// Copies the word and five floats of `source` into the object (C00909) and acquires the entry of the slot at +0x30 with
// that word, volume 0x400 (tail call). Frame 0x20: s0 +0, s1 +8, ra +0x10. The functions behind it in the cluster's
// range are not referenced.
int32_t Common_CopyAndAcquireEntry_C00907(gptr<void> self, gptr<const void> source)
{
    int32_t word = 0;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)Common_CopyWordAndFloats5(self, source);
        word = static_cast<int32_t>(load<uint32_t>(source.addr));
    }
    return Common_AcquireEntryAngle(gptr<void>(self.addr + 0x30u), word, 0x400u, 0, 0u, 0u);
}
#endif
GA2_END_DISC_NS
