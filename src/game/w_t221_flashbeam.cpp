// orig zettai 0x00191c40, mugen-2 0x001936e0; cluster C06956
// t221: the draw routine of a homing beam effect with a flash at its source (it also steers the shot).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t213.h"
#include "ga2/data_addr_wave_t221.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "game/w_t213_vu.h"

#include <bit>
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    inline float bits221(uint32_t v) { return std::bit_cast<float>(v); }
    inline uint64_t word221(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The calls from the alpha preset to SetFlag(4) that all three kinds of drawing share; the identity matrix goes to
    // `matrix`, `zstate4` is the value of Z state 4 and `flag2` picks SetFlag(2) or ClearFlag(2).
    void flashState221(uint32_t matrix, uint32_t zstate4, bool flag2)
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, zstate4);
        t213vu::identity(matrix);
        AxlAddMatrix(1u, gptr<float>(matrix));
        (void)Axl_SetRenderParam7_C04746(word221(at<uint32_t>(kData_Word_RenderTexture_t213)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        if (flag2)
            Axl_SetFlag(2);
        else
            Axl_ClearFlag(2);
        Axl_SetFlag(4);
    }

    // The alpha preset and Z state put back at the end of a drawing.
    void flashRestore221()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }

    // The matrix of the current camera: +0x20 of entry number Game_GetWord448(game) of the model system's table.
    uint32_t flashCameraEntry221()
    {
        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
        const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
        const uint32_t table = at<uint32_t>(system + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(game));
        return at<uint32_t>(table + (index << 2u));
    }

    // The game's flag word clear: a flat line from head to tail on the map.
    void flashLine221(uint32_t sp, uint32_t shot, uint32_t kind)
    {
        flashState221(sp, 0u, false);
        const float alpha = t213vu::fade(bits221(0x437f0000u), at<float>(kind + 0x14u), at<float>(shot + 0x28u));
        Axl_BeginPrimitive_C04761(2u);
        Axl_SetVec4(0.0f, alpha * 0.5f, alpha, alpha);
        const float scale = bits221(0x3a83126eu);
        (void)Axl_AddChunkPoint_C04765(at<float>(shot + 8u) * scale, 0.0f, at<float>(shot + 0x10u) * scale);
        (void)Axl_AddChunkPoint_C04765(at<float>(shot + 0x14u) * scale, 0.0f, at<float>(shot + 0x1cu) * scale);
        (void)Axl_CountAndFlush_C04764();
        flashRestore221();
    }

    // The four corners (16 bytes apart, w 1.0) of the square of half side `half` around (x, y) at depth z.
    void flashSquare221(uint32_t corners, float x, float y, float z, float half)
    {
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t corner = corners + 0x10u * i;
            at<float>(corner) = (i & 1u) != 0u ? x + half : x - half;
            at<float>(corner + 4u) = (i & 2u) != 0u ? y + half : y - half;
            at<float>(corner + 8u) = z;
            at<float>(corner + 0xcu) = 1.0f;
        }
    }

    // The first square of the flash: half side 10, the frame of a 4x4 sheet picked by the elapsed part of the time.
    void flashSheet221(uint32_t shot, uint32_t kind, uint32_t corners)
    {
        const float life = at<float>(kind + 0x10u);
        const float left = (life - at<float>(shot + 0x28u)) * 16.0f;
        const int32_t frame = ::ga2::cvtWS(::ga2::fdivS(left, life));
        Axl_BeginPrimitive_C04761(0x13u);
        const float white = bits221(0x437f0000u);
        Axl_SetVec4(white, white, white, bits221(0x43000000u));
        const float row = static_cast<float>(frame / 4) * 0.25f;
        const float column = static_cast<float>(frame % 4) * 0.25f;
        for (int32_t i = 0; i < 4; ++i)
        {
            Axl_SetVec2Slot(column + static_cast<float>(i % 2) * 0.25f, row + static_cast<float>(i / 2) * 0.25f, 0u);
            const uint32_t corner = corners + 0x10u * static_cast<uint32_t>(i);
            (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
    }

    // The second square of the flash: half side 10 times the part of the time left, the uv pairs of the table.
    void flashGlow221(uint32_t sp)
    {
        const uint32_t uv = sp + 0x110u;
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint64_t>(uv + 8u * i) = at<uint64_t>(kData_Tbl_FlashUv_t221 + 8u * i);
        Axl_BeginPrimitive_C04761(0x13u);
        const float white = bits221(0x437f0000u);
        Axl_SetVec4(white, white, white, bits221(0x43000000u));
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(at<float>(uv + 8u * i), at<float>(uv + 8u * i + 4u), 0u);
            const uint32_t corner = sp + 0xd0u + 0x10u * i;
            (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
    }

    // Mode 0: the two squares of the flash, drawn flat at the head's place in the camera's view (the camera matrix is
    // applied here, and the identity loaded around the drawing). Frame: matrix +0x40, centre +0x80, corners +0x90 and
    // +0xd0, uv +0x110.
    void flashSquares221(uint32_t sp, uint32_t shot, uint32_t kind)
    {
        flashState221(sp + 0x40u, 0u, true);

        const uint32_t centre = sp + 0x80u;
        const float headX = at<float>(shot + 8u);
        const float headY = at<float>(shot + 0xcu);
        const float headZ = at<float>(shot + 0x10u);
        at<float>(centre) = headX;
        at<float>(centre + 4u) = headY;
        at<float>(centre + 8u) = headZ;
        at<float>(centre + 0xcu) = 1.0f;
        const uint32_t cameraMatrix = flashCameraEntry221() + 0x20u;
        t213vu::transform(cameraMatrix, centre, centre, 1u);
        AxlAddMatrix(0u, gptr<float>(sp + 0x40u));

        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
        flashSquare221(sp + 0x90u, at<float>(centre), at<float>(centre + 4u), at<float>(centre + 8u) + 0.0f, 10.0f);
        (void)Axl_SetRasterTextureState_C04711(word221(at<uint32_t>(at<uint32_t>(game + 0x584u) + 0x1cu)), 0);
        flashSheet221(shot, kind, sp + 0x90u);

        const float life = at<float>(kind + 0x10u);
        const float part = ::ga2::fdivS(life - at<float>(shot + 0x28u), life);
        const uint32_t gameAgain = at<uint32_t>(kData_Ptr_Game_t213);
        const uint32_t texture = at<uint32_t>(at<uint32_t>(gameAgain + 0x584u) + 0x20u);
        flashSquare221(sp + 0xd0u, at<float>(centre), at<float>(centre + 4u), at<float>(centre + 8u) + 0.0f,
                       10.0f * part);
        (void)Axl_SetRasterTextureState_C04711(word221(texture), 0);
        flashGlow221(sp);

        AxlAddMatrix(0u, gptr<float>(cameraMatrix));
        flashRestore221();
    }

    // Turns the velocity (sp+0x170, at entry the model's forward direction) to the point *(*(shot+0x20)+0x2fc)+0x180
    // when that pointer is set and the point is within the cone (dot of 0.95 or more).
    void flashSteer221(uint32_t sp, uint32_t shot, uint32_t kind)
    {
        const uint32_t owner = at<uint32_t>(at<uint32_t>(shot + 0x20u) + 0x2fcu);
        if (owner == 0u)
            return;
        const uint32_t target = owner + 0x180u;
        const uint32_t velocity = sp + 0x170u;
        const uint32_t heading = sp + 0x180u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(heading + 4u * i) = at<float>(target + 4u * i) - at<float>(shot + 8u + 4u * i);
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
        if (!(bits221(0x3f733333u) <= vu::lane<vu::x>(vf4)))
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
        at<uint32_t>(shot + 0x40u) = 1u;
    }

    // While bit 0 of self+0x3c is set: the head is the translation of the matrix *(shot+0x2c), the velocity its forward
    // direction (steered when the slot result is nonzero or shot+0x48 <= shot+0x3c) times the speed, and the tail is
    // head plus velocity.
    void flashMove221(uint32_t sp, uint32_t base, uint32_t slotResult, uint32_t kind)
    {
        const uint32_t shot = base + 0x60u;
        const uint32_t velocity = sp + 0x170u;
        if ((at<uint32_t>(base + 0x3cu) & 1u) == 0u)
            return;
        const uint32_t matrix = at<uint32_t>(shot + 0x2cu);
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(shot + 8u + 4u * i) = at<float>(matrix + 0x30u + 4u * i);
        at<uint32_t>(velocity) = 0u;
        at<uint32_t>(velocity + 4u) = 0u;
        at<float>(velocity + 8u) = 1.0f;
        at<uint32_t>(velocity + 0xcu) = 0u;
        t213vu::transform(matrix, velocity, velocity, 1u);
        if (slotResult != 0u || at<float>(shot + 0x48u) <= at<float>(shot + 0x3cu))
            flashSteer221(sp, shot, kind);
        t213vu::scale(velocity, at<float>(kind + 0xcu), velocity);
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(shot + 0x14u + 4u * i) = at<float>(velocity + 4u * i) + at<float>(shot + 8u + 4u * i);
    }

    // The head-to-tail vector at sp+0x190 (w 0; its length goes to Q and t9 only), and camera minus head at sp+0x1a0,
    // camera minus tail at sp+0x1b0 (both w 1).
    void flashVectors221(uint32_t sp, uint32_t shot)
    {
        const uint32_t direction = sp + 0x190u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(direction + 4u * i) = at<float>(shot + 0x14u + 4u * i) - at<float>(shot + 8u + 4u * i);
        at<uint32_t>(direction + 0xcu) = 0u;
        (void)t213vu::length(direction);

        const uint32_t camera = flashCameraEntry221();
        const uint32_t toHead = sp + 0x1a0u;
        const uint32_t toTail = sp + 0x1b0u;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(toHead + 4u * i) = at<float>(camera + 4u * i) - at<float>(shot + 8u + 4u * i);
        at<float>(toHead + 0xcu) = 1.0f;
        for (uint32_t i = 0; i < 3u; ++i)
            at<float>(toTail + 4u * i) = at<float>(camera + 4u * i) - at<float>(shot + 0x14u + 4u * i);
        at<float>(toTail + 0xcu) = 1.0f;
    }

    // The side vector of the beam at sp+0x1c0, scaled to half the beam's thickness. False when nothing is to be drawn:
    // both ends farther than 2000, or the side vector not longer than 1.
    bool flashSide221(uint32_t sp, uint32_t shot, uint32_t kind)
    {
        const uint32_t direction = sp + 0x190u;
        const uint32_t toHead = sp + 0x1a0u;
        const uint32_t toTail = sp + 0x1b0u;
        const float reach = 2000.0f;
        if (reach < t213vu::length(toHead))
        {
            if (reach < t213vu::length(toTail))
                return false;
        }
        const uint32_t side = sp + 0x1c0u;
        t213vu::cross(direction, toHead, side);
        const float width = t213vu::length(side);
        const float full = at<uint32_t>(shot + 0x40u) != 0u ? 1.0f : 10.0f;
        const float thickness = t213vu::fade(full, at<float>(kind + 0x14u), at<float>(shot + 0x28u));
        if (!(1.0f < width))
            return false;
        t213vu::scale(side, ::ga2::fdivS(thickness * 0.5f, width), side);
        return true;
    }

    // The textured quad of the beam: corners (sp+0x1d0) head +- side and tail +- side, alpha 80 at the head end and 0
    // at the tail end.
    void flashBeamQuad221(uint32_t sp, uint32_t shot)
    {
        const uint32_t side = sp + 0x1c0u;
        const uint32_t corners = sp + 0x1d0u;
        for (uint32_t end = 0; end < 2u; ++end)
        {
            const uint32_t point = shot + (end == 0u ? 8u : 0x14u);
            const uint32_t out = corners + 0x18u * end;
            for (uint32_t i = 0; i < 3u; ++i)
            {
                const float value = at<float>(point + 4u * i);
                const float half = at<float>(side + 4u * i);
                at<float>(out + 4u * i) = value + half;
                at<float>(out + 0xcu + 4u * i) = value - half;
            }
        }
        const uint32_t uv = sp + 0x200u;
        for (uint32_t i = 0; i < 4u; ++i)
            at<uint64_t>(uv + 8u * i) = at<uint64_t>(kData_Tbl_FlashBeamUv_t221 + 8u * i);
        const uint32_t game = at<uint32_t>(kData_Ptr_Game_t213);
        (void)Axl_SetRasterTextureState_C04711(word221(at<uint32_t>(at<uint32_t>(game + 0x584u) + 0xcu)), 0);
        (void)Gs_SetFrameMask(0u, 0u);
        Axl_BeginPrimitive_C04761(0x13u);
        const float white = bits221(0x437f0000u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t corner = corners + 0xcu * i;
            Axl_SetVec2Slot(at<float>(uv + 8u * i), at<float>(uv + 8u * i + 4u), 0u);
            Axl_SetVec4(white, white, white, i < 2u ? bits221(0x42a00000u) : 0.0f);
            (void)Axl_AddChunkPoint_C04765(at<float>(corner), at<float>(corner + 4u), at<float>(corner + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
        const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t213);
        (void)Gs_SetFrameMask(0u, at<uint32_t>(at<uint32_t>(system + 4u) + 0x40u));
        flashRestore221();
    }

    // Mode 1: move and steer the shot, then draw its beam turned to the camera.
    void flashBeam221(uint32_t sp, uint32_t base, uint32_t slotResult, uint32_t kind)
    {
        const uint32_t shot = base + 0x60u;
        flashState221(sp + 0x130u, 1u, true);
        flashMove221(sp, base, slotResult, kind);
        flashVectors221(sp, shot);
        if (flashSide221(sp, shot, kind))
            flashBeamQuad221(sp, shot);
    }
}

// The effect at self+0x60: the kind block *(self+0x64)+0x8 (+0x20 when the slot result of self+0x80 is nonzero), the
// head self+0x68 and the tail self+0x74. With the game's flag word (Game_GetWord448) clear it draws a flat line from
// head to tail when self+0x90 is nonzero. Otherwise self+0x90 picks: 0 the two squares of the flash at the head, 1 the
// beam (which first moves and steers the shot), other values nothing. Returns 1.
// Frame 0x280: s0..s6 +0x220, ra +0x258, f20..f23 +0x260.
int32_t Game_DrawFlashBeamEffect_C06956(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x280u);
    for (unsigned i = 0; i < 7u; ++i)
        w114::save(frame, 0x220u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x258u, w114::kRa);
    for (unsigned i = 0; i < 4u; ++i)
        ::ga2::store<uint32_t>(frame.addr() + 0x260u + 8u * i, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20u + i]));
    const uint32_t sp = frame.addr();
    const uint32_t base = self.addr;
    const uint32_t shot = base + 0x60u;

    const uint32_t slotResult = Game_GetSlotResult(gptr<void>(at<uint32_t>(shot + 0x20u)));
    const uint32_t kind = at<uint32_t>(shot + 4u) + (slotResult != 0u ? 0x20u : 0x8u);

    const uint32_t flag = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213)));
    const uint32_t mode = at<uint32_t>(shot + 0x30u);
    if (flag == 0u)
    {
        if (mode != 0u)
            flashLine221(sp, shot, kind);
    }
    else if (mode == 0u)
        flashSquares221(sp, shot, kind);
    else if (mode == 1u)
        flashBeam221(sp, base, slotResult, kind);
    return 1;
}
GA2_END_DISC_NS
#endif
