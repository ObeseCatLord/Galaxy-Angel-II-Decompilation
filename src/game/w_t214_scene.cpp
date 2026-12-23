// t214: game objects that update and draw their model sets. Names are descriptive.
#include "game/w_t214_common.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // the current model's index: a call on zettai and mugen-2, a member read elsewhere
    uint32_t model214s()
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return Game_GetWord448(gptr<void>(game));
#elif GA2_DISC_IS(EIGOU_1)
        return load<uint32_t>(game + 0x4f0u);
#else
        return load<uint32_t>(game + 0x450u);
#endif
    }
    void end214s()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }
}

namespace
{
    // The body C06994 and C02419 share: when the current model (self+0x7c) changed, rebuilds the matrices of the three
    // sets at self+0x64 to +0x6c (the unit matrix with the translation self+0x70..0x78; diagonal and translation x and z
    // scaled by 0.001 without a model) and runs their animation update with time 0. Then draws the first set with its
    // frames placed under the current model's view (scaled by 0.001 while self+0x7c is 0) and the other two plainly;
    // alpha by material. Frame 0x100: world +0, view +0x40, work +0x80.
    int32_t updateAndDrawSets214(gptr<void> self)
    {
        ::ga2::GuestFrame frame(0x100u);
        w214::save(frame, 0xd8u, w114::kS3);
        w214::save(frame, 0xc8u, w114::kS1);
        w214::save(frame, 0xc0u, w114::kS0);
        w214::save(frame, 0xd0u, w114::kS2);
        w214::save(frame, 0xe0u, w114::kS4);
        w214::save(frame, 0xe8u, w114::kRa);
        w214::saveF(frame, 0xf0u, 20u);
        const uint32_t sp = frame.addr();
        const uint32_t s1 = self.addr;
        const uint32_t seen = s1 + 0x7cu, s2 = s1 + 0x60u, slots = s1 + 0x64u;
        const uint32_t first = model214s();
        if (load<uint32_t>(seen) != first)
        {
            const float small = w214::fb(0x3a83126eu);
            uint32_t slot = slots;
            for (int32_t i = 2; i >= 0; --i, slot += 4u)
            {
                const uint32_t set = load<uint32_t>(slot);
                if (set == 0u)
                    continue;
                t35vu::makeIdentity(set + 0x10u);
                const uint32_t now = model214s();
                store<uint32_t>(s2 + 0x1cu, now);
                const uint32_t object = load<uint32_t>(slot);
                if (now == 0u)
                {
                    store<float>(object + 0x10u, small);
                    store<float>(object + 0x24u, small);
                    store<float>(object + 0x38u, small);
                    const float x = load<float>(s2 + 0x10u);
                    store<float>(object + 0x44u, 0.0f);
                    store<float>(object + 0x40u, x * small);
                    store<float>(object + 0x48u, load<float>(s2 + 0x18u) * small);
                }
                else
                {
                    for (uint32_t k = 0; k < 3u; ++k)
                        store<float>(object + 0x40u + 4u * k, load<float>(s2 + 0x10u + 4u * k));
                }
                EffectModelAnimUpdate(gptr<void>(load<uint32_t>(slot)), 0.0f);
                Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(slot)));
            }
        }
        w214::stateBlock(0u, 0u, 0u, 1u);
        (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
        Axl_SetFlag(4);
        const uint32_t lead = load<uint32_t>(s2 + 4u);
        if (lead != 0u)
        {
            w214::updateClump(lead);
            const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
            const uint32_t index = model214s();
            w214::loadView(load<uint32_t>(models + index * 4u), sp, sp + 0x40u);
            const uint32_t set = w214::placeFrames(s2 + 4u, sp, sp + 0x40u, sp + 0x80u, [s2](uint32_t matrix, uint32_t object) {
                const float factor = load<uint32_t>(s2 + 0x1cu) != 0u ? 1.0f : w214::fb(0x3a83126eu);
                const float diagonal = load<float>(matrix);
                const float scaled = load<float>(object) * factor;
                store<float>(matrix, diagonal * scaled);
            });
            w214::renderAtomicsByMaterial(set);
        }
        uint32_t slot = slots + 4u;
        for (int32_t i = 1; i >= 0; --i, slot += 4u)
        {
            const uint32_t set = load<uint32_t>(slot);
            if (set == 0u)
                continue;
            w214::updateClump(set);
            w214::renderAtomicsByMaterial(load<uint32_t>(slot));
        }
        end214s();
        return 1;
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00198638, mugen-2 0x0019a0d8; cluster C06994
// descriptive name: updates and draws the object's three model sets (updateAndDrawSets214). Frame 0x100.
int32_t Game_UpdateAndDrawSets_C06994(gptr<void> self)
{
    return updateAndDrawSets214(self);
}
#else
// orig mugen-1 0x001a6670, eigou-1 0x001abc10, eigou-2 0x001a71f8; cluster C02419
// descriptive name: the same for the discs that keep the model index in the game object. Frame 0x100.
int32_t Game_UpdateAndDrawSets_C02419(gptr<void> self)
{
    return updateAndDrawSets214(self);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001ba388, mugen-2 0x001bbe28; cluster C07128
// descriptive name: nothing without a current model while the kind (self+0xd4) is below 2. When the model (self+0xe0)
// changed, rebuilds the matrix of the set at self+0x64 (from the model's matrix at +0x60; unit scaled by 0.001 without a
// model) with the position of (self+0x6c)+0x180 and runs its animation update. Then by the kind: 0: a 10 x 10 quad rotated
// by the angle at self+0xd0 at the point self+0x80 under the model's matrix; 2: the set's clump. Frame 0x130: unit matrix
// +0, point +0x40, corners +0x50, transform +0x90, texture coordinates +0xd0.
int32_t Game_UpdateAndDrawMarker_C07128(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x130u);
    w214::save(frame, 0x100u, w114::kS2);
    w214::save(frame, 0x108u, w114::kS3);
    w214::save(frame, 0xf0u, w114::kS0);
    w214::save(frame, 0xf8u, w114::kS1);
    w214::save(frame, 0x110u, w114::kS4);
    w214::save(frame, 0x118u, w114::kRa);
    w214::saveF(frame, 0x128u, 21u);
    w214::saveF(frame, 0x120u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t s3 = self.addr + 0x60u;
    if (model214s() == 0u && load<int32_t>(s3 + 0x74u) < 2)
        return 1;
    const uint32_t seen = s3 + 0x80u;
    const uint32_t first = model214s();
    if (load<uint32_t>(seen) != first)
    {
        t35vu::makeIdentity(load<uint32_t>(s3 + 4u) + 0x10u);
        store<uint32_t>(seen, model214s());
        const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
        const uint32_t index = model214s();
        const uint32_t model = load<uint32_t>(models + index * 4u);
        uint32_t set;
        if (load<uint32_t>(seen) == 0u)
        {
            set = load<uint32_t>(s3 + 4u);
            const uint32_t by = model + 0x60u;
            const float small = w214::fb(0x3a83126eu);
            const uint32_t matrix = set + 0x10u;
            const float d0 = load<float>(set + 0x10u);
            const float d1 = load<float>(set + 0x24u);
            const float d2 = load<float>(set + 0x38u);
            const uint32_t position = load<uint32_t>(s3 + 0xcu) + 0x180u;
            store<float>(set + 0x10u, d0 * small);
            store<float>(set + 0x24u, d1 * small);
            store<float>(set + 0x38u, d2 * small);
            const float x = load<float>(position);
            store<uint32_t>(set + 0x44u, 0u);
            store<float>(set + 0x40u, x * small);
            store<float>(set + 0x48u, load<float>(position + 8u) * small);
            t35vu::multiplyRows(by, matrix, matrix, 4u);
            set = load<uint32_t>(s3 + 4u);
        }
        else
        {
            w214::copyQuads(load<uint32_t>(s3 + 4u) + 0x10u, model + 0x60u);
            const uint32_t position = load<uint32_t>(s3 + 0xcu) + 0x180u;
            set = load<uint32_t>(s3 + 4u);
            for (uint32_t k = 0; k < 3u; ++k)
                store<float>(set + 0x40u + 4u * k, load<float>(position + 4u * k));
        }
        EffectModelAnimUpdate(gptr<void>(set), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s3 + 4u)));
    }
    (void)Gs_SetZStateContext(0u, load<uint32_t>(s3 + 0x74u) != 0u ? 0u : 1u, 2u, 0u);
    (void)Gs_SetAlphaPreset(0u, 1u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
    Axl_SetFlag(4);
    const int32_t kind = load<int32_t>(s3 + 0x74u);
    if (kind == 2)
    {
        w214::updateClump(load<uint32_t>(s3 + 4u));
        w214::renderAtomics(load<uint32_t>(s3 + 4u));
    }
    else if (kind == 0)
    {
        t35vu::makeIdentity(sp);
        AxlAddMatrix(1u, gptr<float>(sp));
        w214::flags();
        const float one = w214::fb(0x3f800000u);
        const uint32_t point = sp + 0x40u;
        w214::put(point, load<float>(s3 + 0x20u));
        const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
        w214::put(point + 4u, load<float>(s3 + 0x24u));
        const float z = load<float>(s3 + 0x28u);
        w214::put(point + 0xcu, one);
        w214::put(point + 8u, z);
        const uint32_t index = model214s();
        const uint32_t matrix = load<uint32_t>(models + index * 4u) + 0x20u;
        t35vu::multiplyRows(point, matrix, point, 1u);
        AxlAddMatrix(0u, gptr<float>(sp));
        const uint32_t texture = load<uint32_t>(load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + 0x584u) + 0x24u);
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);
        const uint32_t quad = sp + 0x50u;
        w214::quadCorners(quad, w214::fb(0x40a00000u));
        const uint32_t turned = sp + 0x90u;
        t35vu::makeIdentity(turned);
        w214::put(turned, Libc_cosf(load<float>(s3 + 0x70u)));
        w214::put(turned + 4u, -Libc_sinf(load<float>(s3 + 0x70u)));
        w214::put(turned + 0x10u, Libc_sinf(load<float>(s3 + 0x70u)));
        w214::put(turned + 0x14u, Libc_cosf(load<float>(s3 + 0x70u)));
        sceVu0TransMatrix(gptr<float>(turned), gptr<float>(turned), gptr<float>(point));
        t35vu::multiplyRows(quad, turned, quad, 4u);
        const uint32_t uv = sp + 0xd0u;
        w214::copy32(uv, kData_Table_MarkerUv_C07128_t214);
        Axl_BeginPrimitive_C04761(0x13u);
        const float level = w214::fb(0x437f0000u);
        Axl_SetVec4(level, level, level, w214::fb(0x43000000u));
        w214::drawCorners(quad, uv);
        AxlAddMatrix(0u, gptr<float>(matrix));
    }
    end214s();
    return 1;
}
#endif
GA2_END_DISC_NS
