// t213: the draw routines of the line effect of the matrix task (C03001 creates the task) and of the beam effect.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t213.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "game/w_t213_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline float bits213(uint32_t v) { return std::bit_cast<float>(v); }
    inline uint64_t word213(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    inline void saveFloat213(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[number]));
    }

    // Vertex `index` of the quad (uv from the table copy, corner from the list).
    void vertex213(uint32_t uv, uint32_t corner, int index)
    {
        Axl_SetVec2Slot(at<float>(uv), at<float>(uv + 4u), 0u);
        const float white = bits213(0x437f0000u);
        Axl_SetVec4(white, white, white, index < 2 ? bits213(0x42a00000u) : 0.0f);
        (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
    }

    // Vertex `index` of the ranged beam: white, full alpha on the first two vertices only.
    [[maybe_unused]] void vertex213Full(uint32_t uv, uint32_t corner, int index)
    {
        Axl_SetVec2Slot(at<float>(uv), at<float>(uv + 4u), 0u);
        const float full = bits213(0x437f0000u);
        Axl_SetVec4(full, full, full, index < 2 ? full : 0.0f);
        (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
    }

    // The kind of object whose beam is bluish (zettai 0x1c4f84 and 0x1c5374; eigou-1 0x1d0c98 and 0x1d1080).
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBluishKind213 = 0x41u;
#else
    constexpr uint32_t kBluishKind213 = 0x37u;
#endif

    // The vertex colour of the beam: the object's kind kBluishKind213 is bluish, any other kind orange; the alpha is full on the
    // first two vertices only.
    void beamVertex213(uint32_t self, uint32_t uv, uint32_t corner, int index)
    {
        Axl_SetVec2Slot(at<float>(uv), at<float>(uv + 4u), 0u);
        const uint32_t kind = at<uint32_t>(at<uint32_t>(self + 0x94u) + 0x168u);
        const float full = bits213(0x437f0000u);
        const float alpha = index < 2 ? full : 0.0f;
        if (kind == kBluishKind213)
            Axl_SetVec4(bits213(0x42f60000u), bits213(0x437c0000u), full, alpha);
        else
            Axl_SetVec4(full, bits213(0x43480000u), bits213(0x40800000u), alpha);
        (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
    }
}

// orig zettai 0x001c1ab0, mugen-1 0x001c60b0, mugen-2 0x001c3550, eigou-1 0x001cd6a0, eigou-2 0x001c6c48; cluster C03000
// Draws the line between the points self+0x68 and self+0x74 with the fade of the time self+0x84 against the object
// *(self+0x64)+8. While the game's flag word is clear: a flat line, coordinates times 0.001. Otherwise a textured quad
// of half width (10 faded)/2 turned to the current camera. Returns 1.
// Frame (zettai, mugen-2 0x160; else 0x150): identity +0 (flat) or +0x40, edge +0x80, the two vectors to the camera
// +0x90 / +0xa0, the side vector +0xb0, four corners +0xc0, uv copy +0xf0, then the register saves from +0x110.
int32_t Game_DrawLineEffect_C03000(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x160u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 0x110u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x140u, w114::kRa);
    saveFloat213(frame, 0x150u, 21u);
    saveFloat213(frame, 0x148u, 20u);
#else
    ::ga2::GuestFrame frame(0x150u);
    for (unsigned i = 0; i < 5u; ++i)
        w114::save(frame, 0x110u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x138u, w114::kRa);
    saveFloat213(frame, 0x148u, 21u);
    saveFloat213(frame, 0x140u, 20u);
#endif
    const uint32_t sp = frame.addr();
    const uint32_t line = self.addr + 0x60u;
    const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
    const uint32_t object = at<uint32_t>(line + 4u) + 8u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const bool textured = Game_GetWord448(gptr<void>(game)) != 0u;
#elif GA2_DISC_IS(EIGOU_1)
    const bool textured = at<uint32_t>(game + 0x4f0u) != 0u;
#else
    const bool textured = at<uint32_t>(game + 0x450u) != 0u;
#endif

    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, textured ? 1u : 0u);

    const uint32_t matrix = textured ? sp + 0x40u : sp;
    t213vu::identity(matrix);
    AxlAddMatrix(1u, gptr<float>(matrix));
    (void)Axl_SetRenderParam7_C04746(word213(at<uint32_t>(kData_Word_RenderTexture_t213)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);

    if (!textured)
    {
        Axl_ClearFlag(2);
        Axl_SetFlag(4);
        const float alpha = t213vu::fade(bits213(0x437f0000u), at<float>(object + 0x10u), at<float>(line + 0x24u));
        Axl_BeginPrimitive_C04761(2u);
        Axl_SetVec4(0.0f, alpha * 0.5f, alpha, alpha);
        const float scale = bits213(0x3a83126eu);
        (void)Axl_AddChunkPoint_C04765(at<float>(line + 0x8u) * scale, 0.0f, at<float>(line + 0x10u) * scale);
        (void)Axl_AddChunkPoint_C04765(at<float>(line + 0x14u) * scale, 0.0f, at<float>(line + 0x1cu) * scale);
        (void)Axl_CountAndFlush_C04764();
    }
    else
    {
        Axl_SetFlag(2);
        Axl_SetFlag(4);

        const uint32_t edge = sp + 0x80u;
        at<float>(edge) = at<float>(line + 0x14u) - at<float>(line + 0x8u);
        at<float>(edge + 4u) = at<float>(line + 0x18u) - at<float>(line + 0xcu);
        at<uint32_t>(edge + 0xcu) = 0u;
        at<float>(edge + 8u) = at<float>(line + 0x1cu) - at<float>(line + 0x10u);
        (void)t213vu::length(edge);

        const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t cameras = at<uint32_t>(system + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213)));
#else
        const uint32_t current = at<uint32_t>(kData_Ptr_Game_t213);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t index = at<uint32_t>(current + 0x4f0u);
#else
        const uint32_t index = at<uint32_t>(current + 0x450u);
#endif
        const uint32_t cameras = at<uint32_t>(system + 0xcu);
#endif
        const uint32_t camera = at<uint32_t>(cameras + (index << 2u));

        const uint32_t toStart = sp + 0x90u;
        const uint32_t toEnd = sp + 0xa0u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(toStart + 4u * i) = at<float>(camera + 4u * i) - at<float>(line + 0x8u + 4u * i);
        at<float>(toStart + 0xcu) = 1.0f;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(toEnd + 4u * i) = at<float>(camera + 4u * i) - at<float>(line + 0x14u + 4u * i);
        at<float>(toEnd + 0xcu) = 1.0f;

        const uint32_t side = sp + 0xb0u;
        t213vu::cross(edge, toStart, side);
        const float length = t213vu::length(side);
        const float width = t213vu::fade(bits213(0x41200000u), at<float>(object + 0x10u), at<float>(line + 0x24u));
        if (!(length == 0.0f))
            t213vu::scale(side, ::ga2::fdivS(width * 0.5f, length), side);

        const uint32_t corners = sp + 0xc0u;
        const float halfX = at<float>(side);
        const float halfY = at<float>(side + 4u);
        const float halfZ = at<float>(side + 8u);
        for (uint32_t end = 0; end < 2u; ++end)
        {
            const uint32_t point = line + 0x8u + 0xcu * end;
            const uint32_t out = corners + 0x18u * end;
            const float px = at<float>(point);
            const float py = at<float>(point + 4u);
            const float pz = at<float>(point + 8u);
            at<float>(out) = px + halfX;
            at<float>(out + 4u) = py + halfY;
            at<float>(out + 8u) = pz + halfZ;
            at<float>(out + 0xcu) = px - halfX;
            at<float>(out + 0x10u) = py - halfY;
            at<float>(out + 0x14u) = pz - halfZ;
        }
        const uint32_t current2 = at<uint32_t>(kData_Ptr_Game_t213);
        const uint32_t uv = sp + 0xf0u;
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint64_t>(uv + 8u * i) = at<uint64_t>(kData_Tbl_LineUv_t213 + 8u * i);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t image = at<uint32_t>(at<uint32_t>(current2 + 0x584u) + 0x30u);
#elif GA2_DISC_IS(EIGOU_1)
        const uint32_t image = at<uint32_t>(at<uint32_t>(current2 + 0x6f8u) + 0x1cu);
#else
        const uint32_t image = at<uint32_t>(at<uint32_t>(current2 + 0x634u) + 0x1cu);
#endif
        (void)Axl_SetRasterTextureState_C04711(word213(image), 0);
        (void)Gs_SetFrameMask(0u, 0u);
        Axl_BeginPrimitive_C04761(0x13u);
        for (int i = 0; i < 4; ++i)
            vertex213(uv + 8u * i, corners + 0xcu * i, i);
        (void)Axl_CountAndFlush_C04764();
        const uint32_t buffers = at<uint32_t>(at<uint32_t>(kData_Ptr_ModelSystem_t213) + 4u);
        (void)Gs_SetFrameMask(0u, at<uint32_t>(buffers + 0x40u));
    }

    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

// orig zettai 0x001c4e80, mugen-1 0x001c9550, mugen-2 0x001c6920, eigou-1 0x001d0ba0, eigou-2 0x001ca0e8; cluster C03026
// Draws the beam of the effect. While the game's flag word is clear: one point at self+0x78 / self+0x80 times 0.001.
// Otherwise, with an object at self+0x64, its model clump is placed (object+0x10) and its atomics rendered; without one,
// a textured quad from self+0x78 back 15 units towards self+0x6c, of half width 1.5, turned to the current camera.
// Returns 1. Frame (zettai, mugen-2 0x170; else 0x160): identity +0 (flat) or +0x40, head +0x80, tail +0x90, edge
// +0xa0, step +0xb0, vector to the camera +0xc0, side +0xd0, four corners +0xe0, uv copy +0x110, saves from +0x130.
int32_t Game_DrawBeamEffect_C03026(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x170u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 0x130u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x160u, w114::kRa);
    saveFloat213(frame, 0x168u, 20u);
#else
    ::ga2::GuestFrame frame(0x160u);
    for (unsigned i = 0; i < 5u; ++i)
        w114::save(frame, 0x130u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x158u, w114::kRa);
#endif
    const uint32_t sp = frame.addr();
    const uint32_t base = self.addr;
    const uint32_t beam = base + 0x60u;
    const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const bool textured = Game_GetWord448(gptr<void>(game)) != 0u;
#elif GA2_DISC_IS(EIGOU_1)
    const bool textured = at<uint32_t>(game + 0x4f0u) != 0u;
#else
    const bool textured = at<uint32_t>(game + 0x450u) != 0u;
#endif

    if (!textured)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 0u);
        t213vu::identity(sp);
        AxlAddMatrix(1u, gptr<float>(sp));
        (void)Axl_SetRenderParam7_C04746(word213(at<uint32_t>(kData_Word_RenderTexture_t213)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_ClearFlag(2);
        Axl_ClearFlag(4);
        Axl_BeginPrimitive_C04761(1u);
        const float full = bits213(0x437f0000u);
        if (at<uint32_t>(at<uint32_t>(base + 0x94u) + 0x168u) == kBluishKind213)
            Axl_SetVec4(bits213(0x42f60000u), bits213(0x437c0000u), full, full);
        else
            Axl_SetVec4(full, bits213(0x43480000u), bits213(0x40800000u), full);
        const float scale = bits213(0x3a83126eu);
        (void)Axl_AddChunkPoint_C04765(at<float>(beam + 0x18u) * scale, 0.0f, at<float>(beam + 0x20u) * scale);
        (void)Axl_CountAndFlush_C04764();
        return 1;
    }

    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, at<uint32_t>(beam + 4u) != 0u ? 1u : 0u);
    t213vu::identity(sp + 0x40u);
    AxlAddMatrix(1u, gptr<float>(sp + 0x40u));
    (void)Axl_SetRenderParam7_C04746(word213(at<uint32_t>(kData_Word_RenderTexture_t213)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(2);
    Axl_SetFlag(4);

    const uint32_t model = at<uint32_t>(beam + 4u);
    if (model != 0u)
    {
        (void)EffectModelClumpUpdateFrame(word213(at<uint32_t>(model)), gptr<float>(model + 0x10u));
        const uint32_t list = at<uint32_t>(beam + 4u);
        const int32_t count = static_cast<int32_t>(at<uint32_t>(at<uint32_t>(list) + 0x1cu));
        uint32_t node = at<uint32_t>(list + 8u);
        for (int32_t i = 0; i < count; ++i)
        {
            (void)AxlAtomicRender(word213(at<uint32_t>(node)));
            node = at<uint32_t>(node + 0x18u);
        }
    }
    else
    {
        const uint32_t head = sp + 0x80u;
        const uint32_t tail = sp + 0x90u;
        const uint32_t edge = sp + 0xa0u;
        const uint32_t step = sp + 0xb0u;
        const uint32_t toCamera = sp + 0xc0u;
        const uint32_t side = sp + 0xd0u;
        const uint32_t corners = sp + 0xe0u;

        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(head + 4u * i) = at<float>(beam + 0x18u + 4u * i);
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(edge + 4u * i) = at<float>(head + 4u * i) - at<float>(beam + 0xcu + 4u * i);
        at<uint32_t>(edge + 0xcu) = 0u;
        const float length = t213vu::length(edge);
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint32_t>(step + 4u * i) = 0u;
        if (!(length == 0.0f))
            t213vu::scale(edge, ::ga2::fdivS(bits213(0x41700000u), length), step);
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(tail + 4u * i) = at<float>(head + 4u * i) - at<float>(step + 4u * i);

        const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t cameras = at<uint32_t>(system + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213)));
#else
        const uint32_t current = at<uint32_t>(kData_Ptr_Game_t213);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t index = at<uint32_t>(current + 0x4f0u);
#else
        const uint32_t index = at<uint32_t>(current + 0x450u);
#endif
        const uint32_t cameras = at<uint32_t>(system + 0xcu);
#endif
        const uint32_t camera = at<uint32_t>(cameras + (index << 2u));
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(toCamera + 4u * i) = at<float>(camera + 4u * i) - at<float>(head + 4u * i);
        at<uint32_t>(toCamera + 0xcu) = 0u;

        t213vu::cross(edge, toCamera, side);
        const float width = t213vu::length(side);
        if (!(width == 0.0f))
            t213vu::scale(side, ::ga2::fdivS(bits213(0x3fc00000u), width), side);

        for (uint32_t end = 0; end < 2u; ++end)
        {
            const uint32_t point = end == 0u ? head : tail;
            const uint32_t out = corners + 0x18u * end;
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const float value = at<float>(point + 4u * i);
                const float half = at<float>(side + 4u * i);
                at<float>(out + 4u * i) = value + half;
                at<float>(out + 0xcu + 4u * i) = value - half;
            }
        }
        const uint32_t uv = sp + 0x110u;
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint64_t>(uv + 8u * i) = at<uint64_t>(kData_Tbl_BeamUv_t213 + 8u * i);
        const uint32_t owner = at<uint32_t>(kData_Ptr_Game_t213);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t image = at<uint32_t>(at<uint32_t>(owner + 0x584u) + 0x2cu);
#elif GA2_DISC_IS(EIGOU_1)
        const uint32_t image = at<uint32_t>(at<uint32_t>(owner + 0x6f8u) + 0x18u);
#else
        const uint32_t image = at<uint32_t>(at<uint32_t>(owner + 0x634u) + 0x18u);
#endif
        (void)Axl_SetRasterTextureState_C04711(word213(image), 0);
        Axl_BeginPrimitive_C04761(0x13u);
        for (int i = 0; i < 4; ++i)
            beamVertex213(base, uv + 8u * i, corners + 0xcu * i, i);
        (void)Axl_CountAndFlush_C04764();
    }

    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0019e0a0, eigou-1 0x001a3560, eigou-2 0x0019ec28; cluster C02360
// Draws the range-limited beam. The end is self+0x74, the start side self+0x68, the drawn length 100. While the game's
// flag word is clear: a flat line, coordinates times 0.001. Otherwise the beam is drawn only while the camera is not
// farther from the end than a static range, taken once from the float +0x10 of the block at *(self+0x64)+0xc (+0x28,
// eigou +0x2c, when the slot result of *(self+0x90) is nonzero). Returns 1; the too-far return leaves the GS state.
// Frame 0x1b0: identity +0 (flat) or +0x80; flat: head +0x40, tail +0x50, edge +0x60, step +0x70; textured: head +0xc0,
// tail +0xd0, edge +0xe0, step +0xf0, camera +0x100, side +0x110, corners +0x120, uv +0x150; saves from +0x170.
int32_t Game_DrawRangedBeam_C02360(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x1b0u);
    for (unsigned i = 0; i < 4u; ++i)
        w114::save(frame, 0x170u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x190u, w114::kRa);
    saveFloat213(frame, 0x1a0u, 21u);
    saveFloat213(frame, 0x198u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t beam = self.addr + 0x60u;
    const float reach = bits213(0x42c80000u);

    const uint32_t result = Game_GetSlotResult(gptr<void>(at<uint32_t>(beam + 0x30u)));
    const uint32_t object = at<uint32_t>(beam + 4u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOtherBlock = 0x2cu, kCameraIndex = 0x4f0u, kImages = 0x6f8u;
#else
    constexpr uint32_t kOtherBlock = 0x28u, kCameraIndex = 0x450u, kImages = 0x634u;
#endif
    const uint32_t block = object + (result != 0u ? kOtherBlock : 0xcu);

    if (at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + kCameraIndex) == 0u)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 0u);
        t213vu::identity(sp);
        AxlAddMatrix(1u, gptr<float>(sp));
        (void)Axl_SetRenderParam7_C04746(word213(at<uint32_t>(kData_Word_RenderTexture_t213)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_ClearFlag(2);
        Axl_ClearFlag(4);

        const uint32_t head = sp + 0x40u;
        const uint32_t tail = sp + 0x50u;
        const uint32_t edge = sp + 0x60u;
        const uint32_t step = sp + 0x70u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(head + 4u * i) = at<float>(beam + 0x14u + 4u * i);
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(edge + 4u * i) = at<float>(head + 4u * i) - at<float>(beam + 0x8u + 4u * i);
        at<uint32_t>(edge + 0xcu) = 0u;
        const float length = t213vu::length(edge);
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint32_t>(step + 4u * i) = 0u;
        if (!(length == 0.0f))
            t213vu::scale(edge, ::ga2::fdivS(reach, length), step);
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(tail + 4u * i) = at<float>(head + 4u * i) - at<float>(step + 4u * i);

        Axl_BeginPrimitive_C04761(2u);
        const float full = bits213(0x437f0000u);
        Axl_SetVec4(full, full, bits213(0x43480000u), full);
        const float scale = bits213(0x3a83126eu);
        (void)Axl_AddChunkPoint_C04765(at<float>(head) * scale, 0.0f, at<float>(head + 8u) * scale);
        (void)Axl_AddChunkPoint_C04765(at<float>(tail) * scale, 0.0f, at<float>(tail + 8u) * scale);
        (void)Axl_CountAndFlush_C04764();
        return 1;
    }

    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 0u);
    t213vu::identity(sp + 0x80u);
    AxlAddMatrix(1u, gptr<float>(sp + 0x80u));
    (void)Axl_SetRenderParam7_C04746(word213(at<uint32_t>(kData_Word_RenderTexture_t213)));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(2);
    Axl_SetFlag(4);

    const uint32_t head = sp + 0xc0u;
    const uint32_t tail = sp + 0xd0u;
    const uint32_t edge = sp + 0xe0u;
    const uint32_t step = sp + 0xf0u;
    const uint32_t toCamera = sp + 0x100u;
    const uint32_t side = sp + 0x110u;
    const uint32_t corners = sp + 0x120u;
    for (uint32_t i = 0; i < 3u; ++i)
        at<float>(head + 4u * i) = at<float>(beam + 0x14u + 4u * i);
    for (uint32_t i = 0; i < 3u; ++i)
        at<float>(edge + 4u * i) = at<float>(head + 4u * i) - at<float>(beam + 0x8u + 4u * i);
    at<uint32_t>(edge + 0xcu) = 0u;
    const float length = t213vu::length(edge);
    for (uint32_t i = 0; i < 4u; ++i)
        at<uint32_t>(step + 4u * i) = 0u;
    if (!(length == 0.0f))
        t213vu::scale(edge, ::ga2::fdivS(reach, length), step);
    for (uint32_t i = 0; i < 3u; ++i)
        at<float>(tail + 4u * i) = at<float>(head + 4u * i) - at<float>(step + 4u * i);

    const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
    const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
    const uint32_t index = at<uint32_t>(game + kCameraIndex);
    const uint32_t camera = at<uint32_t>(at<uint32_t>(system + 0xcu) + (index << 2u));
    const uint32_t rangeSet = at<uint32_t>(kData_Word_BeamRangeSet_t213);
    for (uint32_t i = 0; i < 3u; ++i)
        at<float>(toCamera + 4u * i) = at<float>(camera + 4u * i) - at<float>(head + 4u * i);
    at<uint32_t>(toCamera + 0xcu) = 0u;
    if (rangeSet == 0u)
    {
        const uint32_t range = at<uint32_t>(block + 0x10u);
        at<uint32_t>(kData_Word_BeamRangeSet_t213) = 1u;
        at<uint32_t>(kData_Static_BeamRange_t213) = range;
    }
    const float distance = t213vu::length(toCamera);
    if (at<float>(kData_Static_BeamRange_t213) < distance)
        return 1;

    t213vu::cross(edge, toCamera, side);
    const float width = t213vu::length(side);
    if (!(width == 0.0f))
        t213vu::scale(side, ::ga2::fdivS(bits213(0x3fc00000u), width), side);
    for (uint32_t end = 0; end < 2u; ++end)
    {
        const uint32_t point = end == 0u ? head : tail;
        const uint32_t out = corners + 0x18u * end;
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const float value = at<float>(point + 4u * i);
            const float half = at<float>(side + 4u * i);
            at<float>(out + 4u * i) = value + half;
            at<float>(out + 0xcu + 4u * i) = value - half;
        }
    }
    const uint32_t uv = sp + 0x150u;
    for (uint32_t i = 0; i < 4u; ++i)
        at<uint64_t>(uv + 8u * i) = at<uint64_t>(kData_Tbl_RangedBeamUv_t213 + 8u * i);
    const uint32_t kind = at<uint32_t>(at<uint32_t>(beam + 4u) + 8u);
    const uint32_t images = at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + kImages);
    const uint32_t slot = at<uint32_t>(kData_Tbl_BeamImageIndex_t213 + (kind << 2u));
    (void)Axl_SetRasterTextureState_C04711(word213(at<uint32_t>(images + (slot << 2u))), 0);
    Axl_BeginPrimitive_C04761(0x13u);
    for (int i = 0; i < 4; ++i)
        vertex213Full(uv + 8u * i, corners + 0xcu * i, i);
    (void)Axl_CountAndFlush_C04764();

    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
