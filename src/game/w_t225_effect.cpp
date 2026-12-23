// t225: the draw of a model effect and two full screen texture draws.
#include "ga2gen.h"

#include "game/w_t213_vu.h"
#include "game/w_t225_util.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001b0920, mugen-2 0x001b23c0; cluster C07056
// Draws the clump of the object's effect (self+0x64: +0 clump, +8 first atomic node, the frame at +0x10) with the
// identity matrix and its own render states, unless the game system word is 0 or self+0x100 is set. Returns 1. The
// frame (0x60) holds the matrix.
int32_t Game_DrawModelEffect_C07056(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t part = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_GameSystem_t225))) == 0u)
        return 1;
    if (at<uint32_t>(part + 0xa0u) != 0u)
        return 1;
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    t213vu::identity(frame.addr());
    AxlAddMatrix(1u, gptr<float>(frame.addr()));
    (void)Axl_SetRenderParam7_C04746(w225::sext(at<uint32_t>(kData_Word_RenderParam_t225)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(2);
    Axl_SetFlag(4);
    const uint32_t effect = at<uint32_t>(part + 4u);
    (void)EffectModelClumpUpdateFrame(w225::sext(at<uint32_t>(effect)), gptr<float>(effect + 0x10u));
    const uint32_t model = at<uint32_t>(part + 4u);
    const uint32_t clump = at<uint32_t>(model);
    uint32_t node = at<uint32_t>(model + 8u);
    const int32_t count = static_cast<int32_t>(at<uint32_t>(clump + 0x1cu));
    for (int32_t i = 0; i < count; ++i)
    {
        (void)AxlAtomicRender(w225::sext(at<uint32_t>(node)));
        node = at<uint32_t>(node + 0x18u);
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif

namespace
{
    // The whole texture `self` in a rectangle of its own size with its left top corner at (x, y), colour 0x80 and the
    // alpha alpha * 128 (the low 8 bits of the unsigned conversion).
    gptr<void> fullTexture225(gptr<void> self, float x, float y, float alpha)
    {
        const float w = w225::u32ToFloat(Axl_GetU16_54(self));
        const float h = w225::u32ToFloat(Axl_GetU16_56(self));
        const float scaled = alpha * 128.0f;
        const float limit = 2147483648.0f;
        const uint32_t level = (limit <= scaled ? static_cast<uint32_t>(::ga2::cvtWS(scaled - limit)) | 0x80000000u
                                                : static_cast<uint32_t>(::ga2::cvtWS(scaled))) &
                               0xffu;
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Axl_SetRasterTextureState_C04711(w225::sext(self.addr), 0);
        Axl_SetRectF(0.0f, 0.0f, w, h);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, level);
        Axl_SetRecordCorners4_2cf4a0(0u, x, y, x + w, y + h);
        return Axl_CopyRecordTail_C04798();
    }
}

// orig zettai 0x00146a08, mugen-1 0x00149840, mugen-2 0x001472d0, eigou-1 0x0014adb8, eigou-2 0x0014a408; cluster C01189
// Draws the whole texture at (x, y) with the given alpha. v0 is the record copy's. Frame 0x40.
gptr<void> Game_DrawTextureAlpha_C01189(gptr<void> self, float x, float y, float alpha)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, w114::kS0);
    w225::saveFloat(frame, 0x30u, 24u);
    w225::saveFloat(frame, 0x28u, 23u);
    w225::saveFloat(frame, 0x20u, 22u);
    w114::save(frame, 0x08u, w114::kRa);
    w225::saveFloat(frame, 0x18u, 21u);
    w225::saveFloat(frame, 0x10u, 20u);
    return fullTexture225(self, x, y, alpha);
}

// orig zettai 0x00146f88, mugen-1 0x00149dc0, mugen-2 0x00147830, eigou-1 0x0014b268, eigou-2 0x0014a988; cluster C01197
// The same draw as C01189 compiled with another register use (frame 0x40).
gptr<void> Game_DrawTextureAlpha_C01197(gptr<void> self, float x, float y, float alpha)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08u, w114::kS1);
    w225::saveFloat(frame, 0x30u, 23u);
    w225::saveFloat(frame, 0x28u, 22u);
    w225::saveFloat(frame, 0x18u, 20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    w225::saveFloat(frame, 0x20u, 21u);
    return fullTexture225(self, x, y, alpha);
}
GA2_END_DISC_NS
