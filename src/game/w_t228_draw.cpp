// orig zettai 0x0019e2a0, mugen-1 0x001ac008, mugen-2 0x0019fd40, eigou-1 0x001b15a8, eigou-2 0x001acb90; cluster C02507
// Draw helpers of the scenes: the model draws that the game's flag word shows, a screen copy, a textured rectangle and
// the background of the angel select screen.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx228d(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // the flag word of the game object that shows the models
    uint32_t modelsShown228()
    {
        const uint32_t owner = load<uint32_t>(kData_Ptr_GameObject_t228);
#if GA2_FAMILY_IS(A)
        return Game_GetWord448(gptr<void>(owner));
#elif GA2_FAMILY_IS(B)
        return load<uint32_t>(owner + 0x450u);
#else
        return load<uint32_t>(owner + 0x4f0u);
#endif
    }

    // depth state, render parameter and flag of the model draws, then the matrices of the set's clump
    void modelSetup228(uint32_t setWord)
    {
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(sx228d(load<uint32_t>(kData_Ptr_RenderParam_t228)));
        Axl_SetFlag(4);
        const uint32_t set = load<uint32_t>(setWord);
        (void)EffectModelClumpUpdateFrame(sx228d(load<uint32_t>(set)), gptr<float>(set + 0x10u));
    }

    // every atomic of the set, the ones whose kind is 20000 with alpha preset 1
    int32_t drawMarked228(gptr<void> self)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t setWord = self.addr + 0x64u;
        if (modelsShown228() == 0u)
            return 1;
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        modelSetup228(setWord);
        const uint32_t set = load<uint32_t>(setWord);
        int32_t count = static_cast<int32_t>(load<uint32_t>(load<uint32_t>(set) + 0x1cu));
        uint32_t node = load<uint32_t>(set + 8u);
        if (count > 0)
        {
            do
            {
                const uint32_t kind = load<uint32_t>(load<uint32_t>(load<uint32_t>(node) + 0x10u) + 4u);
                (void)Gs_SetAlphaPreset(0u, kind == 20000u ? 1u : 0u);
                (void)AxlAtomicRender(sx228d(load<uint32_t>(node)));
                --count;
                node = load<uint32_t>(node + 0x18u);
            } while (count != 0);
        }
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }
}

// Draws the atomics of the object's model set (self+0x64) when the game object shows the models.
int32_t Game_DrawMarkedModelAtomics_C02507(gptr<void> self)
{
    return drawMarked228(self);
}

// orig zettai 0x0019e708, mugen-1 0x001ac470, mugen-2 0x001a01a8, eigou-1 0x001b1a10, eigou-2 0x001acff8; cluster C02513
// The same code as C02507.
int32_t Game_DrawMarkedModelAtomics_C02513(gptr<void> self)
{
    return drawMarked228(self);
}

// orig zettai 0x001c28c0, mugen-1 0x001c6ea8, mugen-2 0x001c4360, eigou-1 0x001ce4c0, eigou-2 0x001c7a40; cluster C03007
// Draws every atomic of the object's model set with the frame buffer mask cleared and alpha preset 3, then restores the
// game's frame buffer mask.
int32_t Game_DrawModelAtomicsMasked_C03007(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t setWord = self.addr + 0x64u;
    if (modelsShown228() == 0u)
        return 1;
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    modelSetup228(setWord);
    const uint32_t set = load<uint32_t>(setWord);
    const uint32_t clump = load<uint32_t>(set);
    uint32_t node = load<uint32_t>(set + 8u);
    int32_t count = static_cast<int32_t>(load<uint32_t>(clump + 0x1cu));
    (void)Gs_SetFrameMask(0u, 0u);
    (void)Gs_SetAlphaPreset(0u, 3u);
    if (count > 0)
    {
        do
        {
            (void)AxlAtomicRender(sx228d(load<uint32_t>(node)));
            --count;
            node = load<uint32_t>(node + 0x18u);
        } while (count != 0);
    }
    (void)Gs_SetFrameMask(0u, load<uint32_t>(load<uint32_t>(load<uint32_t>(kData_Ptr_GameManager_t228) + 4u) + 0x40u));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

// orig zettai 0x0015b3d0, mugen-1 0x00161d88, mugen-2 0x0015ce70, eigou-1 0x00163dd0, eigou-2 0x00162800; cluster C01615
// Redraws the texture: a white half-transparent band of the texture's height at the bottom of the
// screen, then the texture itself at the top left with alpha blending (A=1 B=2 C=0 D=2).
void Game_DrawTextureBand_C01615(uint32_t texture)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kRa);
    const gptr<void> state = Axl_GetStateMember();
    const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
    const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
    const uint32_t screenHeight = load<uint32_t>(state.addr + 0xcu);
    (void)Gs_SetAlphaPreset(0u, 0u);
    const uint32_t top = screenHeight - height;
    Axl_SetRecordBytes_2cf4e0(0xffu, 0xffu, 0xffu, 0x80u);
    Axl_SetRecordCentered4_2cf4e0(0u, top, width, screenHeight, 0xffffffu);
    (void)Axl_CopyFloatBlock3ToPacket();
    (void)Gs_SetAlphaBlend(0u, 1u, 2u, 0u, 2u, 0u);
    Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, 0x80u);
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    Common_C04796(0, static_cast<int16_t>(top), static_cast<int16_t>(width), static_cast<int16_t>(screenHeight), 0xffffffu);
    (void)Axl_CopyRecordTail_C04798();
    (void)Gs_SetAlphaPreset(0u, 0u);
}

// orig zettai 0x001d0e30, mugen-1 0x001e8940, mugen-2 0x001d28d0, eigou-1 0x001f28f8, eigou-2 0x001e9520; cluster C03299
// Draws `texture` at (x, y) scaled by (scaleX, scaleY) with the colour 0xBBGGRR and alpha (0..1, nothing when it rounds
// down to 0 of 128); `record` is the first argument of the corner setter.
void Game_DrawScaledTexture_C03299(uint64_t texture, uint32_t record, uint32_t color, float x, float y, float scaleX,
                                   float scaleY, float alpha)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    for (uint32_t i = 0; i < 5u; ++i)
        store<uint32_t>(sp + 0x30u + 8u * i, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20 + i]));
    w114::save(frame, 0x28u, w114::kRa);
    const gptr<void> object(static_cast<uint32_t>(texture));
    const uint32_t width = Axl_GetU16_54(object);
    const uint32_t height = Axl_GetU16_56(object);
    const int32_t level = ::ga2::cvtWS(alpha * 128.0f);
    if (level <= 0)
        return;
    (void)Axl_SetRasterTextureState_C04711(texture, 0);
    Axl_SetRecordBytes_2cf4a0(color & 0xffu, (color >> 8) & 0xffu, (color >> 16) & 0xffu, static_cast<uint32_t>(level));
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    const float right = x + static_cast<float>(static_cast<int32_t>(width)) * scaleX;
    const float bottom = y + static_cast<float>(static_cast<int32_t>(height)) * scaleY;
    Axl_SetRecordCorners4_2cf4a0(record, x, y, right, bottom);
    (void)Axl_CopyRecordTail_C04798();
}

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    constexpr uint32_t kSelectState228 = 0x1b0u, kSelectFirst228 = 6u;
}
#else
namespace
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSelectState228 = 0x178u, kSelectFirst228 = 4u;
#else
    constexpr uint32_t kSelectState228 = 0x1a0u, kSelectFirst228 = 4u;
#endif
}
#endif

// orig zettai 0x0014ced8, mugen-1 0x00150468, mugen-2 0x0014d740, eigou-1 0x00151cd8, eigou-2 0x00151080; cluster C01287
// CScene_AngelSelect: unless the selection's state is one of three values, draws the sprite list of self+8 with the frame
// buffer's alpha protected and then the layered image of the screen.
void CScene_AngelSelect_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x38u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS0);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x48u, w114::kRa);
    uint32_t pool = load<uint32_t>(kData_Ptr_RaHandlePool_t228);
    if (pool == 0u)
    {
        pool = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(pool));
        store<uint32_t>(kData_Ptr_RaHandlePool_t228, pool);
    }
    const uint32_t record = HandleTable_GetValue(gptr<void>(pool), load<uint32_t>(self.addr + 0xcu));
    if (record == 0u || load<uint32_t>(record + kSelectState228) - kSelectFirst228 < 3u)
        return;
    (void)Gs_SetFrameMask(0u, 0xff000000u);
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(self.addr + 8u)));
    (void)Gs_SetFrameMask(0u, 0u);
    const uint32_t from = kData_Str_AngelSelectImage_t228;
    const uint64_t head = load<uint64_t>(from);
    const uint32_t tail = load<uint32_t>(from + 8u);
    store<uint64_t>(sp + 0x20u, head);
    store<uint32_t>(sp + 0x28u, tail);
    Game_InitRecordWithDataPointers(gptr<void>(sp));
    store<uint32_t>(sp + 8u, 0x140u);
    store<uint32_t>(sp + 0x18u, sp + 0x20u);
    store<uint32_t>(sp + 4u, 0x140u);
    Game_DrawLayeredImage_C01618(gptr<void>(sp));
}
GA2_END_DISC_NS
