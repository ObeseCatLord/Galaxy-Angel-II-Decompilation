// t213: the draw routines of the homing shot effect (they also steer the shot), one per group of discs.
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
    inline float homingBits213(uint32_t v) { return std::bit_cast<float>(v); }
    inline uint64_t homingWord213(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The calls from the alpha preset to ClearFlag(2)/SetFlag(2) that the flat and the textured trail share; the
    // identity matrix goes to `matrix`.
    void homingTrailState213(uint32_t matrix, bool textured)
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, textured ? 1u : 0u);
        t213vu::identity(matrix);
        AxlAddMatrix(1u, gptr<float>(matrix));
        (void)Axl_SetRenderParam7_C04746(homingWord213(at<uint32_t>(kData_Word_RenderTexture_t213)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        if (textured)
            Axl_SetFlag(2);
        else
            Axl_ClearFlag(2);
        Axl_SetFlag(4);
    }

    // Turns the velocity (sp+0x80, at entry the model's forward direction) towards the target of the object
    // *(shot+0x24).
    void homingSteer213(uint32_t sp, uint32_t shot, uint32_t kind, uint32_t ownerOffset, uint32_t targetOffset)
    {
        const uint32_t owner = at<uint32_t>(at<uint32_t>(shot + 0x24u) + ownerOffset);
        if (owner == 0u)
            return;
        const uint32_t target = owner + targetOffset;
        const uint32_t velocity = sp + 0x80u;
        const uint32_t heading = sp + 0x90u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(heading + 4u * i) = at<float>(target + 4u * i) - at<float>(shot + 0xcu + 4u * i);
        at<float>(heading + 0xcu) = 1.0f;
        const float distance = t213vu::length(heading);
        t213vu::normalize(heading);

        namespace vu = ::ga2::vu0;
        vu::Vec vf4 = vu::lqc2(velocity);
        const vu::Vec vf5 = vu::lqc2(heading);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        const float dot = vu::lane<vu::x>(vf4);
        if (!(homingBits213(0x3f733333u) <= dot))
            return;

        t213vu::scale(heading, at<float>(kind + 0xcu), velocity);
        const float headingY = at<float>(heading + 4u);
        const float velocityY = at<float>(velocity + 4u);
        if (0.0f <= headingY)
        {
            const uint64_t wide = Libgcc_extendsfdf2(velocityY);
            const float step = ::ga2::fdivS((1000.0f - distance) * 0.5f, 500.0f);
            const uint64_t stepWide = Libgcc_adddf3(Libgcc_extendsfdf2(step), 0x3fe0000000000000ull);
            at<float>(velocity + 4u) = Libgcc_truncdfsf2(Libgcc_adddf3(wide, stepWide));
        }
        else
        {
            const float step = ::ga2::fdivS((1000.0f - distance) * 0.5f, 500.0f) + 0.5f;
            at<float>(velocity + 4u) = velocityY - step;
        }
        t213vu::normalize(velocity);
        at<uint32_t>(shot + 0x44u) = 1u;
    }

    // The model trail (mode 0): the model's atomics, alpha preset 1 for the atomic whose *(+0x10)+4 is 20000.
    void homingModels213(uint32_t shot)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(homingWord213(at<uint32_t>(kData_Word_RenderTexture_t213)));
        Axl_SetFlag(4);
        const uint32_t model = at<uint32_t>(shot + 4u);
        (void)EffectModelClumpUpdateFrame(homingWord213(at<uint32_t>(model)), gptr<float>(model + 0x10u));
        const uint32_t list = at<uint32_t>(shot + 4u);
        int32_t count = static_cast<int32_t>(at<uint32_t>(at<uint32_t>(list) + 0x1cu));
        uint32_t node = at<uint32_t>(list + 8u);
        if (count > 0)
        {
            do
            {
                const uint32_t id = at<uint32_t>(at<uint32_t>(at<uint32_t>(node) + 0x10u) + 4u);
                (void)Gs_SetAlphaPreset(0u, id == 20000u ? 1u : 0u);
                (void)AxlAtomicRender(homingWord213(at<uint32_t>(node)));
                --count;
                node = at<uint32_t>(node + 0x18u);
            } while (count != 0);
        }
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }

    // While bit 0 of self+0x3c is set: the head is the translation of the matrix *(shot+0x30), the velocity its forward
    // direction (turned to the target when allowed) times the speed, and the tail is head plus velocity.
    void homingHead213(uint32_t sp, uint32_t base, uint32_t slotResult, uint32_t kind, uint32_t ownerOffset,
                       uint32_t targetOffset)
    {
        const uint32_t shot = base + 0x60u;
        const uint32_t velocity = sp + 0x80u;
        if ((at<uint32_t>(base + 0x3cu) & 1u) != 0u)
        {
            const uint32_t matrix = at<uint32_t>(shot + 0x30u);
            for (uint32_t i = 0; i < 3u; ++i)
                at<float>(shot + 0xcu + 4u * i) = at<float>(matrix + 0x30u + 4u * i);
            at<uint32_t>(velocity) = 0u;
            at<uint32_t>(velocity + 4u) = 0u;
            at<float>(velocity + 8u) = 1.0f;
            at<uint32_t>(velocity + 0xcu) = 0u;
            t213vu::transform(matrix, velocity, velocity, 1u);
            if (slotResult != 0u || at<float>(shot + 0x50u) <= at<float>(shot + 0x40u))
                homingSteer213(sp, shot, kind, ownerOffset, targetOffset);
            t213vu::scale(velocity, at<float>(kind + 0xcu), velocity);
            for (uint32_t i = 0; i < 3u; ++i)
                at<float>(shot + 0x18u + 4u * i) = at<float>(velocity + 4u * i) + at<float>(shot + 0xcu + 4u * i);
        }
    }

    // The head-to-tail vector at sp+0xa0 (w 0); its length goes to Q and t9 only.
    void homingDirection213(uint32_t sp, uint32_t shot)
    {
        const uint32_t direction = sp + 0xa0u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(direction + 4u * i) = at<float>(shot + 0x18u + 4u * i) - at<float>(shot + 0xcu + 4u * i);
        at<uint32_t>(direction + 0xcu) = 0u;
        (void)t213vu::length(direction);
    }

    // Camera minus head at sp+0xb0, camera minus tail at sp+0xc0 (both w 1).
    void homingToCamera213(uint32_t sp, uint32_t shot, uint32_t camera)
    {
        const uint32_t toHead = sp + 0xb0u;
        const uint32_t toTail = sp + 0xc0u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(toHead + 4u * i) = at<float>(camera + 4u * i) - at<float>(shot + 0xcu + 4u * i);
        at<float>(toHead + 0xcu) = 1.0f;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(toTail + 4u * i) = at<float>(camera + 4u * i) - at<float>(shot + 0x18u + 4u * i);
        at<float>(toTail + 0xcu) = 1.0f;
    }

    // The textured quad of the trail: the side vector sp+0xd0 scaled by `factor`, the uv pairs of `table`, the
    // raster texture `texture()`.
    template <typename Texture> void homingQuad213(uint32_t sp, uint32_t shot, float factor, uint32_t table, Texture texture)
    {
        const uint32_t side = sp + 0xd0u;
        t213vu::scale(side, factor, side);

        const uint32_t corners = sp + 0xe0u;
        for (uint32_t end = 0; end < 2u; ++end)
        {
            const uint32_t point = shot + (end == 0u ? 0xcu : 0x18u);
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
            at<uint64_t>(uv + 8u * i) = at<uint64_t>(table + 8u * i);
        (void)Axl_SetRasterTextureState_C04711(texture(), 0);
        (void)Gs_SetFrameMask(0u, 0u);
        Axl_BeginPrimitive_C04761(0x13u);
        const float white = homingBits213(0x437f0000u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t corner = corners + 0xcu * i;
            Axl_SetVec2Slot(at<float>(uv + 8u * i), at<float>(uv + 8u * i + 4u), 0u);
            Axl_SetVec4(white, white, white, i < 2u ? homingBits213(0x42a00000u) : 0.0f);
            (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
        const uint32_t after = at<uint32_t>(kData_Ptr_ModelSystem_t213);
        (void)Gs_SetFrameMask(0u, at<uint32_t>(at<uint32_t>(after + 4u) + 0x40u));
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00195928, mugen-2 0x001973c8; cluster C06968
// The homing shot effect (self+0x60): the model *(self+0x64), the head self+0x6c and the tail self+0x78.
// With the game's flag word clear it draws a flat line from head to tail when self+0x94 is nonzero. Otherwise
// self+0x94 picks: 0 the model's atomics (alpha preset 1 for the atomic whose *(+0x10)+4 is 20000), 1 the trail, other
// values nothing. The trail first moves the shot: while bit 0 of self+0x3c is set the head follows the matrix
// *(self+0x90), and (when the slot result of self+0x84 is nonzero, or self+0xb0 <= self+0xa0) the direction turns to the
// target; the tail is head + direction * speed. Then a textured quad turned to the camera is drawn unless both ends are
// farther than 2000 from it or its side vector is not longer than 1. Returns 1.
// Frame 0x180: matrix +0 (flat) or +0x40, velocity +0x80, heading +0x90, direction +0xa0, to-camera +0xb0 / +0xc0,
// side +0xd0, corners +0xe0, uv +0x110; s0..s5 +0x130, ra +0x160, f20 +0x168, f21 +0x170.
int32_t Game_DrawHomingEffect_C06968(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x180u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 0x130u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x160u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x170u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[21]));
    ::ga2::store<uint32_t>(frame.addr() + 0x168u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t sp = frame.addr();
    const uint32_t base = self.addr;
    const uint32_t shot = base + 0x60u;

    const uint32_t slotResult = Game_GetSlotResult(gptr<void>(at<uint32_t>(shot + 0x24u)));
    const uint32_t kind = at<uint32_t>(shot + 8u) + (slotResult != 0u ? 0x20u : 0x8u);
    const float scale = homingBits213(0x3a83126eu);

    if (Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213))) == 0u)
    {
        if (at<uint32_t>(shot + 0x34u) == 0u)
            return 1;
        homingTrailState213(sp, false);
        const float alpha = t213vu::fade(homingBits213(0x437f0000u), at<float>(kind + 0x14u), at<float>(shot + 0x2cu));
        Axl_BeginPrimitive_C04761(2u);
        Axl_SetVec4(alpha, 0.0f, alpha, alpha);
        (void)Axl_AddChunkPoint_C04765(at<float>(shot + 0xcu) * scale, 0.0f, at<float>(shot + 0x14u) * scale);
        (void)Axl_AddChunkPoint_C04765(at<float>(shot + 0x18u) * scale, 0.0f, at<float>(shot + 0x20u) * scale);
        (void)Axl_CountAndFlush_C04764();
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }

    const uint32_t mode = at<uint32_t>(shot + 0x34u);
    if (mode == 0u)
    {
        homingModels213(shot);
        return 1;
    }
    if (mode != 1u)
        return 1;

    homingTrailState213(sp + 0x40u, true);
    homingHead213(sp, base, slotResult, kind, 0x2fcu, 0x180u);
    homingDirection213(sp, shot);

    const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
    const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
    const uint32_t cameras = at<uint32_t>(system + 0xcu);
    const uint32_t index = Game_GetWord448(gptr<void>(game));
    const uint32_t camera = at<uint32_t>(cameras + (index << 2u));
    homingToCamera213(sp, shot, camera);
    const uint32_t direction = sp + 0xa0u;
    const uint32_t toHead = sp + 0xb0u;
    const uint32_t toTail = sp + 0xc0u;
    if (2000.0f < t213vu::length(toHead))
    {
        if (2000.0f < t213vu::length(toTail))
            return 1;
    }

    const uint32_t side = sp + 0xd0u;
    t213vu::cross(direction, toHead, side);
    const float width = t213vu::length(side);
    const float full = at<uint32_t>(shot + 0x44u) == 0u ? at<float>(shot + 0x48u) : 1.0f;
    const float thickness = t213vu::fade(full, at<float>(kind + 0x14u), at<float>(shot + 0x2cu));
    if (!(1.0f < width))
        return 1;
    homingQuad213(sp, shot, ::ga2::fdivS(thickness * 0.5f, width), kData_Tbl_HomingUv_t213,
                  [] { return homingWord213(at<uint32_t>(kData_Word_HomingTexture_t213)); });
    return 1;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001a39b0, eigou-1 0x001a8f30, eigou-2 0x001a4538; cluster C02392
// C06968 of mugen-1 and the eigou discs. Differences: the game's flag word is read directly; the flat line's colour
// follows *(*(self+0x68)+8); the camera range is a static taken once from *(block+0xc); the trail's full thickness is
// 1.0 only when self+0xa4 is nonzero and the flag word is 2; the texture comes from Game_C02388(*(*(self+0x68)+8)).
int32_t Game_DrawHomingEffect_C02392(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlock = 0x28u, kFlag = 0x4f0u, kOwner = 0x360u;
#else
    constexpr uint32_t kBlock = 0x24u, kFlag = 0x450u, kOwner = 0x340u;
#endif
    ::ga2::GuestFrame frame(0x180u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 0x130u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x160u, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x170u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[21]));
    ::ga2::store<uint32_t>(frame.addr() + 0x168u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t sp = frame.addr();
    const uint32_t base = self.addr;
    const uint32_t shot = base + 0x60u;

    const uint32_t slotResult = Game_GetSlotResult(gptr<void>(at<uint32_t>(shot + 0x24u)));
    const uint32_t kind = at<uint32_t>(shot + 8u) + (slotResult != 0u ? kBlock : 0xcu);
    const float scale = homingBits213(0x3a83126eu);

    if (at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + kFlag) == 0u)
    {
        if (at<uint32_t>(shot + 0x34u) == 0u)
            return 1;
        homingTrailState213(sp, false);
        const float alpha = t213vu::fade(homingBits213(0x437f0000u), at<float>(kind + 0x14u), at<float>(shot + 0x2cu));
        Axl_BeginPrimitive_C04761(2u);
        const bool plain = at<uint32_t>(at<uint32_t>(shot + 8u) + 8u) == 0u;
        Axl_SetVec4((plain ? 1.0f : 0.0f) * alpha, (plain ? 0.0f : 0.5f) * alpha, alpha, alpha);
        (void)Axl_AddChunkPoint_C04765(at<float>(shot + 0xcu) * scale, 0.0f, at<float>(shot + 0x14u) * scale);
        (void)Axl_AddChunkPoint_C04765(at<float>(shot + 0x18u) * scale, 0.0f, at<float>(shot + 0x20u) * scale);
        (void)Axl_CountAndFlush_C04764();
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }

    const uint32_t mode = at<uint32_t>(shot + 0x34u);
    if (mode == 0u)
    {
        homingModels213(shot);
        return 1;
    }
    if (mode != 1u)
        return 1;

    homingTrailState213(sp + 0x40u, true);
    homingHead213(sp, base, slotResult, kind, kOwner, 0x190u);
    homingDirection213(sp, shot);

    const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
    const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
    const uint32_t index = at<uint32_t>(game + kFlag);
    const uint32_t camera = at<uint32_t>(at<uint32_t>(system + 0xcu) + (index << 2u));
    const uint32_t rangeSet = at<uint32_t>(kData_Word_HomingRangeSet_t213);
    homingToCamera213(sp, shot, camera);
    if (rangeSet == 0u)
    {
        const uint32_t range = at<uint32_t>(kind + 0xcu);
        at<uint32_t>(kData_Word_HomingRangeSet_t213) = 1u;
        at<uint32_t>(kData_Static_HomingRange_t213) = range;
    }
    const uint32_t direction = sp + 0xa0u;
    const uint32_t toHead = sp + 0xb0u;
    const uint32_t toTail = sp + 0xc0u;
    const float headDistance = t213vu::length(toHead);
    const float range = at<float>(kData_Static_HomingRange_t213);
    if (range < headDistance)
    {
        if (range < t213vu::length(toTail))
            return 1;
    }

    const uint32_t side = sp + 0xd0u;
    t213vu::cross(direction, toHead, side);
    const float width = t213vu::length(side);
    float full = at<float>(shot + 0x48u);
    if (at<uint32_t>(shot + 0x44u) != 0u && at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + kFlag) == 2u)
        full = 1.0f;
    const float thickness = t213vu::fade(full, at<float>(kind + 0x14u), at<float>(shot + 0x2cu));
    if (!(1.0f < width))
        return 1;
    homingQuad213(sp, shot, ::ga2::fdivS(thickness * 0.5f, width), kData_Tbl_HomingUvB_t213, [shot] {
        return static_cast<uint64_t>(static_cast<int64_t>(
            Game_C02388(static_cast<int32_t>(at<uint32_t>(at<uint32_t>(shot + 8u) + 8u)))));
    });
    return 1;
}
#endif
GA2_END_DISC_NS
