// t201: the resize texture of the post effects, a ring builder, an advanced particle draw and small task wrappers.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/ee.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxp201(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void saveFloat201(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<float>(frame.addr() + offset, ::ga2::g_env.ctx->f[number]);
    }
}

// orig zettai 0x00149a40, mugen-1 0x0014cca8, mugen-2 0x0014a2a8, eigou-1 0x0014e148, eigou-2 0x0014d8c0; cluster C01269
// descriptive name: builds the eight vertices (x, y, colour) of a hexagon fan from the six radii at +0x10 (stride 8),
// draws them, then builds the ring vertices of the second object and draws those. Frame 0x70: the Cg_GetData out words at
// +0.
void Game_DrawHexagonAndRing_C01269(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kS5);
    saveFloat201(frame, 0x60u, 23u);
    saveFloat201(frame, 0x58u, 22u);
    w114::save(frame, 0x40u, w114::kRa);
    saveFloat201(frame, 0x50u, 21u);
    saveFloat201(frame, 0x48u, 20u);
    const uint32_t object = self.addr;
    const gptr<uint32_t> out(frame.addr());
    constexpr uint32_t kColor = 0x600080ffu;
    const uint32_t first = Cg_GetData(gptr<void>(load<uint32_t>(object)), gptr<void>(load<uint32_t>(object + 8u)), out).addr;
    store<uint32_t>(first + 8u, kColor);
    store<float>(first + 4u, 0.0f);
    store<float>(first, 0.0f);
    uint32_t vertex = first + 0xcu;
    const float turn = std::bit_cast<float>(0x40c90fdau);
    for (int32_t i = 0; i < 7; ++i)
    {
        const float angle = static_cast<float>(i) / 6.0f * turn;
        const float cosine = Axl_Cos(angle);
        const float sine = Axl_Sin(angle);
        const uint32_t radius = object + 0xcu + static_cast<uint32_t>(i % 6) * 8u + 4u;
        store<float>(vertex, sine * load<float>(radius));
        const float again = load<float>(radius);
        store<uint32_t>(vertex + 8u, kColor);
        store<float>(vertex + 4u, -cosine * again);
        vertex += 0xcu;
    }
    Common_FlipAndDrawPoints_C00584(sxp201(load<uint32_t>(object)), sxp201(load<uint32_t>(object + 8u)), 8);
    const uint32_t ring = Cg_GetData(gptr<void>(load<uint32_t>(object)), gptr<void>(load<uint32_t>(object + 4u)), out).addr;
    Game_BuildRingVertices(self, gptr<float>(ring));
    Common_FlipAndDrawPoints_C00584(sxp201(load<uint32_t>(object)), sxp201(load<uint32_t>(object + 4u)), 0x15);
}

// orig zettai 0x0015c480, mugen-1 0x00162e38, mugen-2 0x0015df20, eigou-1 0x00164e80, eigou-2 0x001638b0; cluster C01624
// AxlTexCreateResizeTexture (game/posteffect.cpp; name from the assertion): for the kinds 0, 1, 2 and 10 allocates a
// texture of width x height and renders the rectangle (x, y, w, h) of `texture` into it through five GS registers. a0 is
// unused; `height` is the ninth argument. Frame 0xa0: the register list at +0.
gptr<void> AxlTexCreateResizeTexture(uint64_t unused, uint64_t texture, int32_t x, int32_t y, int32_t w, int32_t h,
                                     uint64_t kind, uint64_t width, int32_t height)
{
    (void)unused;
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x88u, 23u);
    w114::save(frame, 0x68u, w114::kS3);
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x70u, w114::kS4);
    w114::save(frame, 0x78u, w114::kS5);
    w114::save(frame, 0x80u, 22u);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x90u, w114::kRa);
    if (kind >= 3u && kind != 10u)
        return gptr<void>(0u);
    const uint32_t created = Axl_AllocTexture_C04708(gptr<const char>(0u), kind, width,
                                                     static_cast<uint64_t>(static_cast<int64_t>(height))).addr;
    if (created == 0u)
        return gptr<void>(0u);
    if (Game_WriteTextureRegisters_C01619(gptr<void>(created), 0u) == 0)
        trap::assertionFailed({kData_Str_TexAssertFmt_t201, kData_Str_TexAssertFile_t201, 0x2fcu,
                               kData_Str_TexAssertFunc_t201, kData_Str_TexAssertExpr_t201},
                              kAddr_AxlTexCreateResizeTexture + 0xb4u);
    (void)Axl_SetRasterTextureStateModified_C04712(texture, 0, 3u, 1u, 1u, 0u, 0u);
    const auto pair = [](uint32_t low, uint32_t high) {
        return static_cast<uint64_t>(low) | (static_cast<uint64_t>(high) << 16);
    };
    const uint32_t ux = static_cast<uint32_t>(x), uy = static_cast<uint32_t>(y);
    const uint64_t uv0 = pair((ux << 4) + 8u, (uy << 4) + 8u);
    const uint64_t uv1 = pair(((ux + static_cast<uint32_t>(w)) << 4) + 8u, ((uy + static_cast<uint32_t>(h)) << 4) + 8u);
    const uint64_t size = pair(static_cast<uint32_t>(width) << 4, static_cast<uint32_t>(height) << 4);
    const uint32_t list = frame.addr();
    const uint64_t words[10]{0x116u, 0u, uv0, 3u, 0u, 5u, uv1, 3u, size, 5u};
    for (uint32_t i = 0; i < 10u; ++i)
        store<uint64_t>(list + 8u * i, words[i]);
    Gs_WriteRegisterList(gptr<void>(list), 5);
    Axl_SubmitGsStatePacket_C04663();
    return gptr<void>(created);
}

// orig zettai 0x001dae10, mugen-1 0x001f34b0, mugen-2 0x001dc8b8, eigou-1 0x001fd7e8, eigou-2 0x001f4090; cluster C03520
// descriptive name: draws the live alpha quads (0x40 bytes each, count at (+0x10)->+0xc0, array at +0x14) with their GS
// state, scaled by `alpha` (> 0); with the two debug words equal the count drawn is printed. Frame 0x70: the unit matrix
// at +0.
void Game_DrawAlphaQuads_C03520(gptr<void> self, float alpha)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x50u, w114::kS2);
    saveFloat201(frame, 0x60u, 20u);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t object = self.addr;
    if (load<uint32_t>(object + 0x1cu) == 0u)
        return;
    if (alpha <= 0.0f)
        return;
    uint32_t drawn = 0u;
    int32_t index = 0;
    (void)Axl_SetRasterTextureState_C04711(sxp201(load<uint32_t>(load<uint32_t>(object + 0x10u) + 0xacu)), 0);
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    sceVu0UnitMatrix(gptr<float>(frame.addr()));
    AxlAddMatrix(1u, gptr<float>(frame.addr()));
    (void)Axl_SetRenderParam7_C04746(sxp201(load<uint32_t>(kData_Word_DrawParam_t201)));
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 0u);
    constexpr int32_t kCleared[]{1, 3, 5, 6, 7, 8};
    for (const int32_t flag : kCleared)
        Axl_ClearFlag(flag);
    Axl_SetFlag(2);
    Axl_SetFlag(4);
    Axl_BeginPrimitive_C04761(3u);
    uint32_t header = load<uint32_t>(object + 0x10u);
    if (load<int32_t>(header + 0xc0u) > 0)
    {
        do
        {
            const uint32_t quad = (static_cast<uint32_t>(index) << 6) + load<uint32_t>(object + 0x14u);
            const uint32_t live = load<uint32_t>(quad + 0xcu);
            ++index;
            if (live != 0u)
            {
                Common_DrawAlphaQuad_C03518(gptr<float>(quad), alpha);
                ++drawn;
                header = load<uint32_t>(object + 0x10u);
            }
        } while (index < load<int32_t>(header + 0xc0u));
    }
    (void)Axl_CountAndFlush_C04764();
    (void)Axl_EndDeferredState_C04603();
    const uint32_t first = load<uint32_t>(kData_Word_DebugPageA_t201);
    if (first == load<uint32_t>(kData_Word_DebugPageB_t201))
        Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_DebugWindow_t201),
                                          gptr<const char>(kData_Str_DebugCount_t201), drawn,
                                          sxp201(load<uint32_t>(object + 0x1cu)), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                          0.0f, 0.0f, 0.0f, 0.0f);
}

// orig zettai 0x001d8470, mugen-1 0x001f0a88, mugen-2 0x001d9f18, eigou-1 0x001fac80, eigou-2 0x001f1668; cluster C03461
// descriptive name: retires the panel slots 0..2 (0..4 on eigou-1) with the same bits. Frame 0x20.
void Game_RetirePanelSlots_C03461(gptr<void> self, uint64_t bits)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x18u, w114::kRa);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlots = 5u;
#else
    constexpr uint32_t kSlots = 3u;
#endif
    for (uint32_t i = 0; i < kSlots; ++i)
        Game_RetirePanelSlot_C03421(self, i, bits);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001a5180, eigou-1 0x001aa710, eigou-2 0x001a5d08; cluster C02403 (no zettai, mugen-2)
// descriptive name: a clone sprite of model `index` of the game system's table with no matrix; then `matrix` goes to the
// clone's model (+0x10) and to the object at +0x70, and `extra` to +0x6c. Frame 0x20.
gptr<void> Game_NewIndexedCloneSprite_C02403(int32_t index, gptr<const void> matrix, uint32_t extra, uint32_t word,
                                             uint32_t tag, float a, float b, float c)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTable = 0x728u;
#else
    constexpr uint32_t kTable = 0x664u;
#endif
    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t desc = load<uint32_t>(load<uint32_t>(system + kTable) + (static_cast<uint32_t>(index) << 2));
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = Game_NewCloneSprite_C02401(gptr<void>(desc), 0u, word, tag, a, b, c).addr;
    const uint32_t slots = object + 0x60u;
    const auto copy = [&](uint32_t to) {
        const __m128i row0 = ::ga2::load128(matrix.addr);
        const __m128i row1 = ::ga2::load128(matrix.addr + 0x10u);
        const __m128i row2 = ::ga2::load128(matrix.addr + 0x20u);
        const __m128i row3 = ::ga2::load128(matrix.addr + 0x30u);
        ::ga2::store128(to, row0);
        ::ga2::store128(to + 0x10u, row1);
        ::ga2::store128(to + 0x20u, row2);
        ::ga2::store128(to + 0x30u, row3);
    };
    copy(load<uint32_t>(slots + 4u) + 0x10u);
    copy(object + 0x70u);
    store<uint32_t>(slots + 0xcu, extra);
    return gptr<void>(object);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001971b8, mugen-2 0x00198c58; cluster C06979
// descriptive name: C06976 with the model number `index` of the game system's table.
gptr<void> Game_CreateIndexedModelTask_C06979(int32_t index, gptr<void> matrix, float value)
{
    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t desc = load<uint32_t>(load<uint32_t>(system + 0x5b4u) + (static_cast<uint32_t>(index) << 2));
    return Game_CreateModelTask_C06976(gptr<void>(desc), matrix, value);
}

// orig zettai 0x001d6158, mugen-2 0x001d7c00; cluster C07195
// descriptive name: draws the cursor sprites +0x14 and +0x10 at (+0x1c + +0x24, +0x20 + +0x28). With +0x14 set the two
// cross-fade: alpha +0x34 times clamp(2 - 2v) for +0x14 and clamp(2v) for +0x10, v = +0x38. Without it +0x10 alone.
void Game_DrawCursorCrossFade_C07195(gptr<void> self)
{
    const uint32_t object = self.addr;
    float x = 0.0f, y = 0.0f, fadeIn = 0.0f, fadeOut = 0.0f;
    uint32_t second = 0u;
    bool fading = false;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x0u, w114::kS0);
        saveFloat201(frame, 0x20u, 22u);
        saveFloat201(frame, 0x18u, 21u);
        w114::save(frame, 0x8u, w114::kRa);
        saveFloat201(frame, 0x10u, 20u);
        x = load<float>(object + 0x1cu) + load<float>(object + 0x24u);
        const uint32_t first = load<uint32_t>(object + 0x14u);
        y = load<float>(object + 0x20u) + load<float>(object + 0x28u);
        if (first != 0u)
        {
            fading = true;
            const float v = load<float>(object + 0x38u);
            const float one = 1.0f;
            float twice = v + v;
            fadeIn = one;
            if (twice < one)
            {
                fadeIn = 0.0f;
                if (!(twice < 0.0f))
                {
                    fadeIn = one;
                    if (twice < fadeIn)
                        fadeIn = twice;
                }
            }
            const float rest = one - v;
            twice = rest + rest;
            fadeOut = one;
            if (twice < one)
            {
                fadeOut = 0.0f;
                if (!(twice < fadeOut))
                {
                    fadeOut = one;
                    if (twice < fadeOut)
                        fadeOut = twice;
                }
            }
            Game_DrawCursorSprite_C07191(gptr<void>(first), 0x00ffffffu, x, y, load<float>(object + 0x34u) * fadeOut);
            second = load<uint32_t>(object + 0x10u);
        }
        else
        {
            second = load<uint32_t>(object + 0x10u);
            if (second != 0u)
                Game_DrawCursorSprite_C07191(gptr<void>(second), 0x00ffffffu, x, y, load<float>(object + 0x34u));
        }
    }
    // the second sprite of the cross-fade is a tail jump: it runs at the entry sp
    if (fading && second != 0u)
        Game_DrawCursorSprite_C07191(gptr<void>(second), 0x00ffffffu, x, y, load<float>(object + 0x34u) * fadeIn);
}
#endif
GA2_END_DISC_NS
