// t214: the textured 20 x 20 quad drawn at an object's position under the current model, in four variants. Names are
// descriptive (the Ghidra split's file name is a gap between slg_sys_modelcol and to_rescache; no string names them).
#include "game/w_t214_common.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kAlphaFloat214 = 0x218u;
#else
    constexpr uint32_t kAlphaFloat214 = 0x228u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex214 = 0x4f0u, kTextureOwner214 = 0x6f8u;
#else
    constexpr uint32_t kIndex214 = 0x450u, kTextureOwner214 = 0x634u;
#endif
#endif

    // the current model's index: a call on zettai and mugen-2, a member read elsewhere
    uint32_t modelIndex214()
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return Game_GetWord448(gptr<void>(game));
#else
        return load<uint32_t>(game + kIndex214);
#endif
    }

    uint32_t markerTexture214()
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return load<uint32_t>(load<uint32_t>(game + 0x584u) + 0x34u);
#else
        return load<uint32_t>(load<uint32_t>(game + kTextureOwner214) + 0x20u);
#endif
    }

    struct Marker214
    {
        uint32_t table;       // the four texture coordinate pairs
        uint32_t alphaObject; // offset in the object of the pointer to the alpha float's owner
        float third;          // the third colour component
    };

    // The position under the current model: the state, the unit matrix, the point at object+0x50 (w = 1) through the
    // model's matrix, the quad moved there, four corners as a strip. sp = the frame (0 unit matrix, 0x40 point, 0x50
    // corners, 0x90 translation, 0xd0 coordinates). Returns the model's matrix (the caller multiplies it back).
    uint32_t drawMarker214(uint32_t sp, uint32_t object, const Marker214 &m)
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
        w214::stateBlock(0u, 0u, 0u, 1u);
        t35vu::makeIdentity(sp);
        AxlAddMatrix(1u, gptr<float>(sp));
        const float one = w214::fb(0x3f800000u);
        (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
        w214::flags();
        const float px = load<float>(object + 0x50u);
        w214::put(sp + 0x40u, px);
        const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
        const float py = load<float>(object + 0x54u);
        w214::put(sp + 0x44u, py);
        const float pz = load<float>(object + 0x58u);
        w214::put(sp + 0x4cu, one);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        w214::put(sp + 0x48u, pz); // stored in the delay slot of the call
        const uint32_t index = modelIndex214();
#else
        const uint32_t index = modelIndex214();
        w214::put(sp + 0x48u, pz);
#endif
        const uint32_t model = load<uint32_t>(models + index * 4u);
        const uint32_t matrix = model + 0x20u;
        t35vu::multiplyRows(sp + 0x40u, matrix, sp + 0x40u, 1u);
        AxlAddMatrix(0u, gptr<float>(sp));
        const uint32_t alphaOwner = load<uint32_t>(object + m.alphaObject);
        const uint32_t texture = markerTexture214();
        const float alpha = load<float>(alphaOwner + kAlphaFloat214) * w214::fb(0x43000000u);
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);
        const float side = w214::fb(0x41200000u);
        const uint32_t quad = sp + 0x50u;
        w214::quadCorners(quad, side);
        const uint32_t moved = sp + 0x90u;
        t35vu::makeIdentity(moved);
        sceVu0TransMatrix(gptr<float>(moved), gptr<float>(moved), gptr<float>(sp + 0x40u));
        t35vu::multiplyRows(quad, moved, quad, 4u);
        const uint32_t uv = sp + 0xd0u;
        w214::copy32(uv, m.table);
        Axl_BeginPrimitive_C04761(0x13u);
        const float level = w214::fb(0x43000000u);
        Axl_SetVec4(level, level, m.third, alpha);
        w214::drawCorners(quad, uv);
        AxlAddMatrix(0u, gptr<float>(matrix));
        return matrix;
    }

    // true where the object draws nothing: no current model, or its word at +0xa0 (0x100 of self) set
    bool markerOff214(uint32_t object)
    {
        if (modelIndex214() == 0u)
            return true;
        return load<uint32_t>(object + 0xa0u) != 0u;
    }

    void markerSaves214(const ::ga2::GuestFrame &frame)
    {
        w214::save(frame, 0x110u, w114::kS4);
        w214::save(frame, 0x100u, w114::kS2);
        w214::save(frame, 0xf0u, w114::kS0);
        w214::save(frame, 0xf8u, w114::kS1);
        w214::save(frame, 0x108u, w114::kS3);
        w214::save(frame, 0x118u, w114::kRa);
        w214::saveF(frame, 0x130u, 22u);
        w214::saveF(frame, 0x128u, 21u);
        w214::saveF(frame, 0x120u, 20u);
    }

    int32_t simpleMarker214(gptr<void> self, const Marker214 &m)
    {
        ::ga2::GuestFrame frame(0x140u);
        markerSaves214(frame);
        const uint32_t object = self.addr + 0x60u;
        if (markerOff214(object))
            return 1;
        (void)drawMarker214(frame.addr(), object, m);
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001ad6b8, mugen-2 0x001af158; cluster C07032
// descriptive name: the marker quad with coordinates of its own (no mugen-1, eigou-1, eigou-2). Frame 0x140.
int32_t Game_DrawModelMarker_C07032(gptr<void> self)
{
    return simpleMarker214(self, {kData_Table_MarkerUv_C07032_t214, 0x84u, w214::fb(0x43000000u)});
}

// orig zettai 0x001b6540, mugen-2 0x001b7fe0; cluster C07092
// descriptive name: the same marker quad with another coordinate table (no mugen-1, eigou-1, eigou-2). Frame 0x140.
int32_t Game_DrawModelMarker_C07092(gptr<void> self)
{
    return simpleMarker214(self, {kData_Table_MarkerUv_C07092_t214, 0x84u, w214::fb(0x43000000u)});
}
#endif

// orig zettai 0x001c32f8, mugen-1 0x001c7968, mugen-2 0x001c4d98, eigou-1 0x001cef90, eigou-2 0x001c8500; cluster C03014
// descriptive name: the marker quad of this object. Frame 0x140 on zettai and mugen-2, 0x130 elsewhere (the registers
// sit 8 bytes lower there and s4 is not used).
int32_t Game_DrawModelMarker_C03014(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return simpleMarker214(self, {kData_Table_MarkerUv_C03014_t214, 0x84u, w214::fb(0x43000000u)});
#else
    ::ga2::GuestFrame frame(0x130u);
    w214::save(frame, 0xf0u, w114::kS0);
    w214::save(frame, 0x100u, w114::kS2);
    w214::save(frame, 0xf8u, w114::kS1);
    w214::save(frame, 0x108u, w114::kS3);
    w214::save(frame, 0x110u, w114::kRa);
    w214::saveF(frame, 0x128u, 22u);
    w214::saveF(frame, 0x120u, 21u);
    w214::saveF(frame, 0x118u, 20u);
    const uint32_t object = self.addr + 0x60u;
    if (markerOff214(object))
        return 1;
    (void)drawMarker214(frame.addr(), object, {kData_Table_MarkerUv_C03014_t214, 0x84u, w214::fb(0x43000000u)});
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
#endif
}

// orig zettai 0x001c4270, mugen-1 0x001c8958, mugen-2 0x001c5d10, eigou-1 0x001cff90, eigou-2 0x001c94f0; cluster C03020
// descriptive name: the marker quad (third colour component 0), then the object's clump atomics at +0x64 with their
// alpha preset chosen by the material's id (20000) and the frame mask put back. Frame 0x140.
int32_t Game_DrawModelMarkerAndClump_C03020(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x140u);
    w214::save(frame, 0xf0u, w114::kS0);
    w214::save(frame, 0x108u, w114::kS3);
    w214::save(frame, 0xf8u, w114::kS1);
    w214::save(frame, 0x100u, w114::kS2);
    w214::save(frame, 0x110u, w114::kS4);
    w214::save(frame, 0x118u, 21u);
    w214::save(frame, 0x120u, w114::kRa);
    w214::saveF(frame, 0x138u, 22u);
    w214::saveF(frame, 0x130u, 21u);
    w214::saveF(frame, 0x128u, 20u);
    const uint32_t object = self.addr + 0x60u;
    if (markerOff214(object))
        return 1;
    (void)drawMarker214(frame.addr(), object, {kData_Table_MarkerUv_C03020_t214, 0x88u, 0.0f});
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    (void)Gs_SetFrameMask(0u, 0u);
    (void)Gs_SetAlphaPreset(0u, 3u);
    const uint32_t set = load<uint32_t>(object + 4u);
    (void)EffectModelClumpUpdateFrame(w214::sx(load<uint32_t>(set)), gptr<float>(set + 0x10u));
    w214::renderAtomicsByMaterial(load<uint32_t>(object + 4u));
    const uint32_t screen = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 4u);
    (void)Gs_SetFrameMask(0u, load<uint32_t>(screen + 0x40u));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
GA2_END_DISC_NS
