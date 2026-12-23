// t214: draws the clumps of game objects under the current model or an inverted view. Names are descriptive.
#include "game/w_t214_common.h"

#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // SetZStateContext(0, 1, 2, 0), alpha preset 1, the plug-in, the Z words 6, 5, 4 (0, 0, 1), the render parameter and
    // the raster flag 4
    void clumpState214c()
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        (void)Gs_SetAlphaPreset(0u, 1u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
        Axl_SetFlag(4);
    }
    void clumpEnd214c()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }
    // the clump update of the set in `slot`, then its atomics (the slot is read again)
    void drawSlot214c(uint32_t slot)
    {
        w214::updateClump(load<uint32_t>(slot));
        w214::renderAtomics(load<uint32_t>(slot));
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001b1768, mugen-2 0x001b3208; cluster C07062
// descriptive name: when the current model (game word +0x448) differs from the one last seen (self+0xf8), rebuilds the
// matrix at (self+0x68)+0x10 as unit x the matrix at self+0x80 with the translation self+0xc0..0xc8 (scaled by 0.001, x
// and z only, and a diagonal of 0.001, when there is no model). Then draws the sets chosen by the kind at self+0xdc: 0:
// the non-null sets at +0x64 and +0x68; 1 or 2: those at +0x68 and +0x6c; 3: that at +0x6c. Frame 0x30.
int32_t Game_DrawModelClumps_C07062(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w214::save(frame, 0x0u, w114::kS0);
    w214::save(frame, 0x8u, w114::kS1);
    w214::save(frame, 0x10u, w114::kS2);
    w214::save(frame, 0x18u, w114::kS3);
    w214::save(frame, 0x20u, w114::kRa);
    const uint32_t s2 = self.addr;
    const uint32_t s0 = s2 + 0xf8u, s1 = s2 + 0x60u;
    const uint32_t index = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214)));
    if (load<uint32_t>(s0) != index)
    {
        t35vu::makeIdentity(load<uint32_t>(s1 + 8u) + 0x10u);
        const uint32_t current = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214)));
        store<uint32_t>(s1 + 0x98u, current);
        if (current == 0u)
        {
            const float small = w214::fb(0x3a83126eu);
            uint32_t owner = load<uint32_t>(s1 + 8u);
            const float d0 = load<float>(owner + 0x10u);
            const uint32_t matrix = owner + 0x10u;
            const float d1 = load<float>(owner + 0x24u);
            const float d2 = load<float>(owner + 0x38u);
            store<float>(owner + 0x10u, d0 * small);
            store<float>(owner + 0x24u, d1 * small);
            store<float>(owner + 0x38u, d2 * small);
            t35vu::multiplyRows(matrix, s2 + 0x80u, matrix, 4u);
            const float x = load<float>(s1 + 0x60u);
            owner = load<uint32_t>(s1 + 8u);
            const float sx = x * small;
            store<uint32_t>(owner + 0x44u, 0u);
            store<float>(owner + 0x40u, sx);
            store<float>(owner + 0x48u, load<float>(s1 + 0x68u) * small);
        }
        else
        {
            const uint32_t matrix = load<uint32_t>(s1 + 8u) + 0x10u;
            t35vu::multiplyRows(matrix, s2 + 0x80u, matrix, 4u);
            const float x = load<float>(s1 + 0x60u);
            const uint32_t owner = load<uint32_t>(s1 + 8u);
            store<float>(owner + 0x40u, x);
            store<float>(owner + 0x44u, load<float>(s1 + 0x64u));
            store<float>(owner + 0x48u, load<float>(s1 + 0x68u));
        }
    }
    clumpState214c();
    const int32_t kind = load<int32_t>(s1 + 0x7cu);
    if (kind >= 3)
    {
        if (kind == 3)
            drawSlot214c(s1 + 0xcu);
    }
    else if (kind > 0)
    {
        for (uint32_t i = 1; i < 3u; ++i)
            drawSlot214c(s1 + 4u + 4u * i);
    }
    else if (kind == 0)
    {
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t slot = s1 + 4u + 4u * i;
            if (load<uint32_t>(slot) != 0u)
                drawSlot214c(slot);
        }
    }
    clumpEnd214c();
    return 1;
}

// orig zettai 0x001b2118, mugen-2 0x001b3bb8; cluster C07068
// descriptive name: draws the clumps at self+0x64 and +0x68: the second set's frames are placed under the current
// model's view (model+0x60 world, the rigid inverse of model+0x20 view) and keep the object's diagonal factors. Nothing
// without a current model. Frame 0xe0: world +0, view +0x40, work +0x80.
int32_t Game_DrawViewClumps_C07068(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xe0u);
    w214::save(frame, 0xc0u, w114::kS0);
    w214::save(frame, 0xd0u, w114::kS2);
    w214::save(frame, 0xc8u, w114::kS1);
    w214::save(frame, 0xd8u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s2 = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214))) == 0u)
        return 1;
    clumpState214c();
    w214::updateClump(load<uint32_t>(s2 + 4u));
    w214::updateClump(load<uint32_t>(s2 + 8u));
    const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
    const uint32_t index = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214)));
    w214::loadView(load<uint32_t>(models + index * 4u), sp, sp + 0x40u);
    const uint32_t set = w214::placeFrames(s2 + 8u, sp, sp + 0x40u, sp + 0x80u, w214::plainDiagonal);
    w214::renderAtomics(set);
    w214::renderAtomics(load<uint32_t>(s2 + 4u));
    clumpEnd214c();
    return 1;
}
#endif

// orig zettai 0x0019a300, mugen-1 0x001a8040, mugen-2 0x0019bda0, eigou-1 0x001ad5e0, eigou-2 0x001a8bc8; cluster C02443
// descriptive name: draws the clump at self+0x64 with its frames placed under the current model's view and the object's
// diagonal factors scaled by 0.2 when the current model is number 2, by 1 otherwise. Nothing without a current model.
// Frame 0xf0 on zettai and mugen-2, 0xe0 elsewhere (no s2 save): world +0, view +0x40, work +0x80.
int32_t Game_DrawViewClump_C02443(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0xf0u);
    w214::save(frame, 0xc0u, w114::kS0);
    w214::save(frame, 0xc8u, w114::kS1);
    w214::save(frame, 0xd0u, w114::kS2);
    w214::save(frame, 0xd8u, w114::kRa);
    w214::saveF(frame, 0xe0u, 20u);
    const uint32_t s2 = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214))) == 0u)
        return 1;
    float factor = w214::fb(0x3e4cccccu);
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214))) != 2u)
        factor = 1.0f;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x4f0u;
#else
    constexpr uint32_t kIndex = 0x450u;
#endif
    ::ga2::GuestFrame frame(0xe0u);
    w214::save(frame, 0xc8u, w114::kS1);
    w214::save(frame, 0xc0u, w114::kS0);
    w214::save(frame, 0xd0u, w114::kRa);
    w214::saveF(frame, 0xd8u, 20u);
    const uint32_t first = load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + kIndex);
    const uint32_t s2 = self.addr + 0x60u;
    if (first == 0u)
        return 1;
    float factor = w214::fb(0x3e4cccccu);
    if (first != 2u)
        factor = 1.0f;
#endif
    const uint32_t sp = frame.addr();
    clumpState214c();
    w214::updateClump(load<uint32_t>(s2 + 4u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
    const uint32_t index = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214)));
#else
    const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
    const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
    const uint32_t index = load<uint32_t>(game + kIndex);
    const uint32_t models = load<uint32_t>(system + 0xcu);
#endif
    w214::loadView(load<uint32_t>(models + index * 4u), sp, sp + 0x40u);
    const uint32_t set = w214::placeFrames(s2 + 4u, sp, sp + 0x40u, sp + 0x80u, [factor](uint32_t matrix, uint32_t object) {
        const float diagonal = load<float>(matrix);
        const float scaled = load<float>(object) * factor;
        store<float>(matrix, diagonal * scaled);
    });
    w214::renderAtomics(set);
    clumpEnd214c();
    return 1;
}
// orig zettai 0x0019c018, mugen-1 0x001a9de8, mugen-2 0x0019dab8, eigou-1 0x001af388, eigou-2 0x001aa970; cluster C02472
// descriptive name: when the owner at self+0x68 is the game's current one and the current model is number 2, fills the
// screen with a white quad whose alpha follows |sin(phase/2)| x 64 (phase at self+0x74). Otherwise keeps the matrix of
// the set at self+0x64 up to date with the current model and draws that set; its nodes get a tint (55, on eigou-1 65, in
// self+0x6c chooses one of two). Frame 0x40: the integer part of the modff at +0.
int32_t Game_DrawModelOrFlash_C02472(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCurrentOwner = 0x544u, kPosition = 0x180u, kOwnerMatrix = 0x710u, kChosenTint = 0x37u;
    w214::save(frame, 0x10u, w114::kS0);
    w214::save(frame, 0x18u, w114::kS1);
    w214::save(frame, 0x20u, w114::kS2);
    w214::save(frame, 0x28u, w114::kRa);
    w214::saveF(frame, 0x38u, 21u);
    w214::saveF(frame, 0x30u, 20u);
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCurrentOwner = 0x5fcu, kOwnerMatrix = 0x870u, kChosenTint = 0x41u, kIndex = 0x4f0u;
#else
    constexpr uint32_t kCurrentOwner = 0x554u, kOwnerMatrix = 0x780u, kChosenTint = 0x37u, kIndex = 0x450u;
#endif
    constexpr uint32_t kPosition = 0x190u;
    w214::save(frame, 0x10u, w114::kS0);
    w214::save(frame, 0x18u, w114::kS1);
    w214::save(frame, 0x20u, w114::kRa);
    w214::saveF(frame, 0x30u, 21u);
    w214::saveF(frame, 0x28u, 20u);
#endif
    const uint32_t sp = frame.addr();
    const uint32_t s0 = self.addr + 0x60u;
    bool flash = false;
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
        const uint32_t owner = load<uint32_t>(s0 + 8u);
        const uint32_t current = load<uint32_t>(game + kCurrentOwner);
        if (load<uint32_t>(owner + 0x168u) == current)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            flash = Game_GetWord448(gptr<void>(game)) == 2u;
#else
            flash = load<uint32_t>(game + kIndex) == 2u;
#endif
        }
    }
    if (flash)
    {
        const float pi = w214::fb(0x40490fdau), turn = w214::fb(0x40c90fdau);
        const float phase = load<float>(s0 + 0x14u);
        const float part = Libc_modff(w214::divS(phase * pi, turn), gptr<float>(sp));
        float angle = part * turn;
        if (pi < angle)
            angle = angle - turn;
        else if (angle <= w214::fb(0xc0490fdau))
            angle = angle + turn;
        const float level = std::fabs(Libc_sinf(angle)) * w214::fb(0x42800000u);
        const float half = w214::fb(0x4f000000u);
        uint32_t alpha = static_cast<uint32_t>(::ga2::cvtWS(level));
        if (half <= level)
            alpha = static_cast<uint32_t>(::ga2::cvtWS(level - half)) | 0x80000000u;
        Axl_SetRecordBytes_2cf4e0(0x6cu, 0xc0u, 0xcau, alpha);
        Axl_SetRecordCentered4_2cf4e0(0u, 0u, 0x280u, 0x1e0u, 0x00ffffffu);
        (void)Axl_CopyFloatBlock3ToPacket();
        return 1;
    }

    const uint32_t seen = s0 + 0x10u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t index = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214)));
#else
    const uint32_t index = load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + kIndex);
#endif
    if (load<uint32_t>(seen) != index)
    {
        t35vu::makeIdentity(load<uint32_t>(s0 + 4u) + 0x10u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t now = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214)));
#else
        const uint32_t now = load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + kIndex);
#endif
        store<uint32_t>(seen, now);
        if (now == 0u)
        {
            const float small = w214::fb(0x3a83126eu);
            const uint32_t set = load<uint32_t>(s0 + 4u);
            const uint32_t position = load<uint32_t>(s0 + 8u) + kPosition;
            store<float>(set + 0x10u, small);
            store<float>(set + 0x24u, small);
            store<float>(set + 0x38u, small);
            const float x = load<float>(position);
            store<uint32_t>(set + 0x44u, 0u);
            store<float>(set + 0x40u, x * small);
            store<float>(set + 0x48u, load<float>(position + 8u) * small);
        }
        else
        {
            const uint32_t matrix = load<uint32_t>(s0 + 4u) + 0x10u;
            const uint32_t by = load<uint32_t>(s0 + 8u) + kOwnerMatrix;
            t35vu::multiplyRows(by, matrix, matrix, 4u);
            const uint32_t position = load<uint32_t>(s0 + 8u) + kPosition;
            const uint32_t set = load<uint32_t>(s0 + 4u);
            for (uint32_t k = 0; k < 3u; ++k)
                store<float>(set + 0x40u + 4u * k, load<float>(position + 4u * k));
        }
    }
    clumpState214c();
    w214::updateClump(load<uint32_t>(s0 + 4u));
    const uint32_t set = load<uint32_t>(s0 + 4u);
    uint32_t left = load<uint16_t>(load<uint32_t>(set + 4u) + 0xau);
    uint32_t node = load<uint32_t>(set + 8u);
    if (left != 0u)
    {
        const uint32_t tint = load<uint32_t>(s0 + 0xcu);
        const float a = w214::fb(0x3ed20000u), b = w214::fb(0x3f7e0000u), c = w214::fb(0x3ed80000u);
        const float d = w214::fb(0x3f400000u), e = w214::fb(0x3f4a0000u);
        do
        {
            const uint32_t colour = load<uint32_t>(node + 0x10u);
            if (tint == kChosenTint)
            {
                store<float>(colour + 8u, c);
                store<float>(colour, a);
                store<float>(colour + 4u, b);
            }
            else
            {
                store<float>(colour + 8u, e);
                store<float>(colour, c);
                store<float>(colour + 4u, d);
            }
            --left;
            node = load<uint32_t>(node + 0x18u);
        } while (left != 0u);
    }
    w214::renderAtomics(set);
    clumpEnd214c();
    return 1;
}
GA2_END_DISC_NS
