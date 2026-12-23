// t220: the draw routine of a homing beam (C02367; mugen-1 and the eigou discs only). Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t220.h"
#include "ga2/fpu.h"
#include "game/w_t213_vu.h"
#include "game/w_t214_common.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The game manager's current model index, the unit's target and the manager's texture holder; the record's second
    // half when the slot result is set.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex220b = 0x4f0u, kTarget220b = 0x360u, kHolder220b = 0x6f8u, kSecond220b = 0x24u;
#else
    constexpr uint32_t kIndex220b = 0x450u, kTarget220b = 0x340u, kHolder220b = 0x634u, kSecond220b = 0x20u;
#endif

    // Offsets in the effect's block at self+0x60.
    constexpr uint32_t kRecord = 0x4u, kStart = 0x8u, kEnd = 0x14u, kOwner = 0x20u, kAge = 0x28u, kSource = 0x2cu,
                       kState = 0x30u, kElapsed = 0x3cu, kAimed = 0x40u, kDelay = 0x48u;
    // Offsets in the record.
    constexpr uint32_t kSpeed = 0xcu, kLife = 0x10u, kFadeLife = 0x14u;

    uint32_t game220b() { return load<uint32_t>(kData_Ptr_Game_t220); }

    // The position object of the current model: *(*(system + 0xc) + index * 4).
    uint32_t currentModel220b()
    {
        const uint32_t game = game220b();
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t220);
        const uint32_t index = load<uint32_t>(game + kIndex220b);
        const uint32_t table = load<uint32_t>(system + 0xcu);
        return load<uint32_t>(table + (index << 2));
    }

    uint32_t texture220b(uint32_t slot)
    {
        return load<uint32_t>(load<uint32_t>(game220b() + kHolder220b) + slot);
    }

    void begin220b()
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
    }

    void loadIdentity220b(uint32_t matrix)
    {
        t213vu::identity(matrix);
        AxlAddMatrix(1u, gptr<float>(matrix));
        (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Word_RenderTexture_t220)));
    }

    // Every branch ends with alpha preset 0 and the Z writes on again.
    void finish220b()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }

    // Without a current model: a blue-green line in the ground plane from the start to the end, scaled by 0.001.
    void drawFlatLine220b(uint32_t sp, uint32_t state, uint32_t record)
    {
        begin220b();
        w214::stateBlock(0u, 0u, 0u, 0u);
        loadIdentity220b(sp);
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_ClearFlag(2);
        Axl_SetFlag(4);
        const float alpha = t213vu::fade(w214::fb(0x437f0000u), load<float>(record + kFadeLife), load<float>(state + kAge));
        Axl_BeginPrimitive_C04761(2u);
        Axl_SetVec4(0.0f, alpha * 0.5f, alpha, alpha);
        const float scale = w214::fb(0x3a83126eu);
        (void)Axl_AddChunkPoint_C04765(load<float>(state + kStart) * scale, 0.0f,
                                       load<float>(state + kStart + 8u) * scale);
        (void)Axl_AddChunkPoint_C04765(load<float>(state + kEnd) * scale, 0.0f, load<float>(state + kEnd + 8u) * scale);
        (void)Axl_CountAndFlush_C04764();
        finish220b();
    }

    // The four corners (x -/+ half, y -/+ half, z, 1) around the point at `centre`, at `quad` with stride 0x10.
    void squareAround220b(uint32_t centre, uint32_t quad, float half)
    {
        const float x = load<float>(centre);
        const float y = load<float>(centre + 4u);
        const float z = load<float>(centre + 8u) + 0.0f;
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t corner = quad + 0x10u * i;
            store<float>(corner, (i & 1u) != 0u ? x + half : x - half);
            store<float>(corner + 4u, (i & 2u) != 0u ? y + half : y - half);
            store<float>(corner + 8u, z);
            store<float>(corner + 0xcu, 1.0f);
        }
    }

    void startStrip220b()
    {
        Axl_BeginPrimitive_C04761(0x13u);
        const float white = w214::fb(0x437f0000u);
        Axl_SetVec4(white, white, white, w214::fb(0x43000000u));
    }

    void point220b(uint32_t at)
    {
        (void)Axl_AddChunkPoint_C04765(load<float>(at), load<float>(at + 4u), load<float>(at + 8u));
    }

    // The quad at the start whose texture is frame n of a 4 x 4 sheet, n going from 0 to 16 over the record's life.
    void drawSheetQuad220b(uint32_t sp, uint32_t state, uint32_t record)
    {
        const uint32_t centre = sp + 0x80u, quad = sp + 0x90u;
        squareAround220b(centre, quad, w214::fb(0x41200000u));
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture220b(0x10u)), 0);
        const float life = load<float>(record + kLife);
        const float left = (life - load<float>(state + kAge)) * w214::fb(0x41800000u);
        const int32_t frameNumber = ::ga2::cvtWS(::ga2::fdivS(left, life));
        startStrip220b();
        const float cell = w214::fb(0x3e800000u);
        const float row = static_cast<float>(frameNumber / 4) * cell;
        const float column = static_cast<float>(frameNumber % 4) * cell;
        for (int32_t i = 0; i < 4; ++i)
        {
            const float v = row + static_cast<float>(i / 2) * cell;
            const float u = column + static_cast<float>(i % 2) * cell;
            Axl_SetVec2Slot(u, v, 0u);
            point220b(quad + 0x10u * static_cast<uint32_t>(i));
        }
        (void)Axl_CountAndFlush_C04764();
    }

    // The second quad at the start: half side 10 times the part of the life that is left.
    void drawShrinkingQuad220b(uint32_t sp, uint32_t state, uint32_t record)
    {
        const uint32_t centre = sp + 0x80u, quad = sp + 0xd0u, uv = sp + 0x110u;
        const float life = load<float>(record + kLife);
        const float left = life - load<float>(state + kAge);
        const uint32_t texture = texture220b(0x14u);
        const float half = w214::fb(0x41200000u) * ::ga2::fdivS(left, life);
        squareAround220b(centre, quad, half);
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);
        w214::copy32(uv, kData_Table_AuraUv_C02367_t220);
        startStrip220b();
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(load<float>(uv + 8u * i), load<float>(uv + 8u * i + 4u), 0u);
            point220b(quad + 0x10u * i);
        }
        (void)Axl_CountAndFlush_C04764();
    }

    // State 0: the two quads at the start, in the space of the current model's view matrix (+0x20).
    void drawLaunch220b(uint32_t sp, uint32_t state, uint32_t record)
    {
        begin220b();
        w214::stateBlock(0u, 0u, 0u, 0u);
        const uint32_t unit = sp + 0x40u;
        loadIdentity220b(unit);
        w214::flags();

        const uint32_t centre = sp + 0x80u;
        const float x = load<float>(state + kStart);
        const uint32_t model = currentModel220b();
        const float y = load<float>(state + kStart + 4u);
        const float z = load<float>(state + kStart + 8u);
        store<float>(centre, x);
        store<float>(centre + 4u, y);
        store<float>(centre + 8u, z);
        store<float>(centre + 0xcu, 1.0f);
        const uint32_t view = model + 0x20u;
        t213vu::transform(view, centre, centre, 1u);
        AxlAddMatrix(0u, gptr<float>(unit));

        drawSheetQuad220b(sp, state, record);
        drawShrinkingQuad220b(sp, state, record);
        AxlAddMatrix(0u, gptr<float>(view));
        finish220b();
    }

    // Turns the direction (frame +0x170) towards the owner's target when it is within the cone (cosine 0.95), bending
    // its y by the distance, and marks the effect as aimed.
    void aimAtTarget220b(uint32_t sp, uint32_t state, uint32_t record, uint32_t target)
    {
        const uint32_t direction = sp + 0x170u, toTarget = sp + 0x180u;
        const uint32_t at = target + 0x190u;
        const float x = load<float>(state + kStart);
        const float y = load<float>(state + kStart + 4u);
        const float z = load<float>(state + kStart + 8u);
        store<float>(toTarget, load<float>(at) - x);
        store<float>(toTarget + 4u, load<float>(at + 4u) - y);
        const float targetZ = load<float>(at + 8u);
        store<float>(toTarget + 0xcu, 1.0f);
        store<float>(toTarget + 8u, targetZ - z);
        const float distance = t213vu::length(toTarget);
        t213vu::normalize(toTarget);

        namespace vu = ::ga2::vu0;
        vu::Vec vf4 = vu::lqc2(direction);
        const vu::Vec vf5 = vu::lqc2(toTarget);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        const float cosine = vu::lane<vu::x>(vf4);
        const float speed = load<float>(record + kSpeed);
        if (!(w214::fb(0x3f733333u) <= cosine))
            return;
        t213vu::scale(toTarget, speed, direction);

        const float towards = load<float>(toTarget + 4u);
        const float lift = load<float>(direction + 4u);
        const float thousand = w214::fb(0x447a0000u), half = w214::fb(0x3f000000u), span = w214::fb(0x43fa0000u);
        if (0.0f <= towards)
        {
            // the sum is made in double: lift + (bend + 0.5)
            const uint64_t wideLift = Libgcc_extendsfdf2(lift);
            const float bend = ::ga2::fdivS((thousand - distance) * half, span);
            const uint64_t offset = Libgcc_adddf3(Libgcc_extendsfdf2(bend), 0x3fe0000000000000ull);
            store<float>(direction + 4u, Libgcc_truncdfsf2(Libgcc_adddf3(wideLift, offset)));
        }
        else
        {
            const float bend = ::ga2::fdivS((thousand - distance) * half, span) + half;
            store<float>(direction + 4u, lift - bend);
        }
        t213vu::normalize(direction);
        store<uint32_t>(state + kAimed, 1u);
    }

    // While bit 0 of self+0x3c is set: the start moves to the source matrix, the direction is its z axis, possibly turned
    // towards the target (at once with the slot result, otherwise from the time +0x48 on), and the end is start +
    // direction x speed.
    void steer220b(uint32_t sp, uint32_t state, uint32_t record, uint32_t slotResult)
    {
        const uint32_t direction = sp + 0x170u;
        const uint32_t source = load<uint32_t>(state + kSource);
        store<float>(state + kStart, load<float>(source + 0x30u));
        store<float>(state + kStart + 4u, load<float>(source + 0x34u));
        const float z = load<float>(source + 0x38u);
        store<uint32_t>(direction, 0u);
        store<float>(state + kStart + 8u, z);
        store<uint32_t>(direction + 4u, 0u);
        store<float>(direction + 8u, 1.0f);
        store<uint32_t>(direction + 0xcu, 0u);
        t213vu::transform(source, direction, direction, 1u);

        if (slotResult != 0u || load<float>(state + kDelay) <= load<float>(state + kElapsed))
        {
            const uint32_t target = load<uint32_t>(load<uint32_t>(state + kOwner) + kTarget220b);
            if (target != 0u)
                aimAtTarget220b(sp, state, record, target);
        }
        t213vu::scale(direction, load<float>(record + kSpeed), direction);

        const float dx = load<float>(direction);
        const float dy = load<float>(direction + 4u);
        const float dz = load<float>(direction + 8u);
        const float x = load<float>(state + kStart);
        const float y = load<float>(state + kStart + 4u);
        const float startZ = load<float>(state + kStart + 8u);
        store<float>(state + kEnd, dx + x);
        store<float>(state + kEnd + 4u, dy + y);
        store<float>(state + kEnd + 8u, dz + startZ);
    }

    // The beam (end - start) and the vectors from both its ends to the current model, at frame +0x190, +0x1a0, +0x1b0.
    void beamVectors220b(uint32_t sp, uint32_t state)
    {
        const uint32_t beam = sp + 0x190u, fromStart = sp + 0x1a0u, fromEnd = sp + 0x1b0u;
        float start[3], end[3];
        for (uint32_t k = 0; k < 3u; ++k)
        {
            start[k] = load<float>(state + kStart + 4u * k);
            end[k] = load<float>(state + kEnd + 4u * k);
        }
        store<uint32_t>(beam + 0xcu, 0u);
        for (uint32_t k = 0; k < 3u; ++k)
            store<float>(beam + 4u * k, end[k] - start[k]);
        (void)t213vu::length(beam);

        const uint32_t model = currentModel220b();
        for (uint32_t k = 0; k < 3u; ++k)
            store<float>(fromStart + 4u * k, load<float>(model + 4u * k) - start[k]);
        store<float>(fromStart + 0xcu, 1.0f);
        for (uint32_t k = 0; k < 3u; ++k)
            store<float>(fromEnd + 4u * k, load<float>(model + 4u * k) - end[k]);
        store<float>(fromEnd + 0xcu, 1.0f);
    }

    // True when both ends are farther from the current model than the limit, which is the speed of the first beam drawn.
    bool outOfRange220b(uint32_t sp, uint32_t record)
    {
        if (load<uint32_t>(kData_Word_RangeSet_C02367_t220) == 0u)
        {
            const float speed = load<float>(record + kSpeed);
            store<uint32_t>(kData_Word_RangeSet_C02367_t220, 1u);
            store<float>(kData_Float_Range_C02367_t220, speed);
        }
        const float startDistance = t213vu::length(sp + 0x1a0u);
        const float limit = load<float>(kData_Float_Range_C02367_t220);
        if (!(limit < startDistance))
            return false;
        return limit < t213vu::length(sp + 0x1b0u);
    }

    // The width of the beam: 1 when aimed, else 10, faded in and out over 0.1 of the record's time.
    float beamWidth220b(uint32_t state, uint32_t record)
    {
        const uint32_t aimed = load<uint32_t>(state + kAimed);
        const float life = load<float>(record + kFadeLife);
        const float width = aimed != 0u ? w214::fb(0x3f800000u) : w214::fb(0x41200000u);
        const float span = w214::fb(0x3dccccccu);
        const float age = load<float>(state + kAge);
        const float start = life - span;
        if (start < age)
            return width * ::ga2::fdivS(age - start, span);
        if (age < span)
            return width * ::ga2::fdivS(age, span);
        return width;
    }

    // The corners start +/- side and end +/- side (three floats each) at frame +0x1d0.
    void beamCorners220b(uint32_t sp, uint32_t state)
    {
        const uint32_t side = sp + 0x1c0u, corners = sp + 0x1d0u;
        for (uint32_t k = 0; k < 3u; ++k)
        {
            const float start = load<float>(state + kStart + 4u * k);
            const float end = load<float>(state + kEnd + 4u * k);
            const float offset = load<float>(side + 4u * k);
            store<float>(corners + 4u * k, start + offset);
            store<float>(corners + 0xcu + 4u * k, start - offset);
            store<float>(corners + 0x18u + 4u * k, end + offset);
            store<float>(corners + 0x24u + 4u * k, end - offset);
        }
    }

    // The textured strip over the four corners, alpha 80 at the start and 0 at the end, with the frame mask 0.
    void drawBeamStrip220b(uint32_t sp)
    {
        const uint32_t corners = sp + 0x1d0u, uv = sp + 0x200u;
        w214::copy32(uv, kData_Table_BeamUv_C02367_t220);
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture220b(0x4u)), 0);
        (void)Gs_SetFrameMask(0u, 0u);
        Axl_BeginPrimitive_C04761(0x13u);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            Axl_SetVec2Slot(load<float>(uv + 8u * i), load<float>(uv + 8u * i + 4u), 0u);
            const float white = w214::fb(0x437f0000u);
            Axl_SetVec4(white, white, white, i < 2u ? w214::fb(0x42a00000u) : 0.0f);
            point220b(corners + 0xcu * i);
        }
        (void)Axl_CountAndFlush_C04764();
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t220);
        (void)Gs_SetFrameMask(0u, load<uint32_t>(load<uint32_t>(system + 4u) + 0x40u));
    }

    // State 1: the beam itself.
    void drawBeam220b(uint32_t sp, uint32_t self, uint32_t record, uint32_t slotResult)
    {
        const uint32_t state = self + 0x60u;
        begin220b();
        w214::stateBlock(0u, 0u, 0u, 1u);
        loadIdentity220b(sp + 0x130u);
        w214::flags();

        if ((load<uint32_t>(self + 0x3cu) & 1u) != 0u)
            steer220b(sp, state, record, slotResult);
        beamVectors220b(sp, state);
        if (outOfRange220b(sp, record))
            return; // leaves the state block as it is

        const uint32_t side = sp + 0x1c0u;
        t213vu::cross(sp + 0x190u, sp + 0x1a0u, side);
        const float length = t213vu::length(side);
        const float width = beamWidth220b(state, record);
        if (!(1.0f < length))
            return; // as above
        t213vu::scale(side, ::ga2::fdivS(width * 0.5f, length), side);
        beamCorners220b(sp, state);
        drawBeamStrip220b(sp);
        finish220b();
    }

    void saveCaller220b(const ::ga2::GuestFrame &frame)
    {
        for (uint32_t i = 0; i < 7u; ++i)
            w114::save(frame, 0x220u + 8u * i, w114::kS0 + i);
        w114::save(frame, 0x258u, w114::kRa);
        for (uint32_t i = 0; i < 4u; ++i)
            w214::saveF(frame, 0x260u + 8u * i, 20u + i);
    }
}

// orig mugen-1 0x0019f498, eigou-1 0x001a4988, eigou-2 0x001a0020; cluster C02367
// descriptive name: the draw routine of a homing beam (record *(self+0x64)+8, or +0x20 (eigou-1 +0x24) past it when
// the slot result of self+0x80 is set). Without a current model: in states other than 0 (self+0x90) a flat line. With
// one: state 0 draws the two launch quads, state 1 steers and draws the beam. Returns 1. Frame 0x280: unit matrices
// +0, +0x40, +0x130; launch centre +0x80, quads +0x90 and +0xd0, texture coordinates +0x110 and +0x200; direction +0x170,
// to-target +0x180, beam +0x190, to-model +0x1a0 and +0x1b0, side +0x1c0, corners +0x1d0; saves from +0x220.
int32_t Game_DrawHomingBeam_C02367(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x280u);
    saveCaller220b(frame);
    const uint32_t sp = frame.addr();
    const uint32_t state = self.addr + 0x60u;
    const uint32_t slotResult = Game_GetSlotResult(gptr<void>(load<uint32_t>(state + kOwner)));
    const uint32_t records = load<uint32_t>(state + kRecord);
    const uint32_t record = slotResult != 0u ? records + kSecond220b : records + 8u;
    const uint32_t game = game220b();
    const bool hasModel = load<uint32_t>(game + kIndex220b) != 0u;
    const uint32_t mode = load<uint32_t>(state + kState);
    if (!hasModel)
    {
        if (mode != 0u)
            drawFlatLine220b(sp, state, record);
    }
    else if (mode == 0u)
        drawLaunch220b(sp, state, record);
    else if (mode == 1u)
        drawBeam220b(sp, self.addr, record, slotResult);
    return 1;
}
#endif
GA2_END_DISC_NS
