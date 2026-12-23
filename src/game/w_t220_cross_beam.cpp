// t220: the draw routine of a beam with a square at its start (C03064; mugen-1 and the eigou discs only). Names are
// descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t220.h"
#include "game/w_t220_cross_common.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // eigou-1 keeps a copy of the turning axis (a row of the matrix in *(b+0x28)) at frame +0xe0, so everything from
    // there up sits 0x10 higher; the other discs read the axis at the owner's +0x1a0.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShift220c = 0x10u, kFrame220c = 0x250u;
    constexpr uint32_t kAxis220c = 0xe0u;
#else
    constexpr uint32_t kShift220c = 0u, kFrame220c = 0x240u;
#endif
    constexpr w220x::Layout kLayout220c = {0x8u, 0x14u, 0x20u, 0x38u, 0x3cu, 0x40u, kShift220c};

    // Offsets in the effect's block at self+0x60 beyond the layout's.
    constexpr uint32_t kRecord220c = 0x4u, kAge220c = 0x24u, kSquareTexture220c = 0x50u, kBeamTexture220c = 0x54u;
    // Offsets in the record.
    constexpr uint32_t kFadeLife220c = 0x10u, kWidth220c = 0x1cu;

    // The record's width, faded in and out over 0.1 of its time.
    float beamWidth220c(uint32_t state, uint32_t record)
    {
        const float span = w214::fb(0x3dccccccu);
        const float limit = load<float>(record + kFadeLife220c) - span;
        const float age = load<float>(state + kAge220c);
        const float width = load<float>(record + kWidth220c);
        if (limit < age)
            return width * ::ga2::fdivS(age - limit, span);
        if (age < span)
            return width * ::ga2::fdivS(age, span);
        return width;
    }

    uint32_t axis220c(uint32_t sp, uint32_t state)
    {
#if GA2_DISC_IS(EIGOU_1)
        (void)state;
        return sp + kAxis220c;
#else
        (void)sp;
        return load<uint32_t>(state + kLayout220c.owner) + 0x1a0u;
#endif
    }

    // The owner's point turned by +/- 45 degrees gives the four offsets (half the width long) and the two diagonals
    // (half the width times 1.4141).
    void buildOffsets220c(uint32_t sp, uint32_t state, float width)
    {
        w220x::startOffsets(sp, state, kLayout220c);
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t matrix = load<uint32_t>(state + 0x28u);
        ::ga2::store128(sp + kAxis220c, ::ga2::load128(matrix + 0x20u));
#endif
        w220x::turnBoth(sp, [&] { return axis220c(sp, state); });

        const float half = width * 0.5f;
        const float diagonal = half * w214::fb(0x3fb50265u);
        w220x::scale4(sp + w220x::kEndTurned, diagonal, sp + kShift220c + w220x::kDiagonalA);
        w220x::scale4(sp + w220x::kSideTurned, diagonal, sp + kShift220c + w220x::kDiagonalB);
        for (const uint32_t at : {w220x::kEndTurned, w220x::kEndTurnedBack, w220x::kSideTurned, w220x::kSideTurnedBack})
            w220x::scale4(sp + at, half, sp + at);
    }

    void saveCaller220c(const ::ga2::GuestFrame &frame)
    {
        for (uint32_t i = 0; i < 6u; ++i)
            w114::save(frame, 0x1d0u + kShift220c + 8u * i, w114::kS0 + i);
        w114::save(frame, 0x200u + kShift220c, 22u);
        w114::save(frame, 0x208u + kShift220c, 23u);
        w114::save(frame, 0x210u + kShift220c, 30u);
        w114::save(frame, 0x218u + kShift220c, w114::kRa);
        for (uint32_t i = 0; i < 3u; ++i)
            w214::saveF(frame, 0x220u + kShift220c + 8u * i, 20u + i);
    }
}

// orig mugen-1 0x001cd910, eigou-1 0x001d4fb0, eigou-2 0x001ce4a8; cluster C03064
// descriptive name: the draw routine of a beam (record *(self+0x64)+8) from self+0x68 to self+0x74, with a square at its
// start turned with the owner (self+0x80). With a current model the ends are tested against a plane built from the
// global basis matrix, and a square is drawn where the beam crosses it. Returns 1.
int32_t Game_DrawCrossBeam_C03064(gptr<void> self)
{
    ::ga2::GuestFrame frame(kFrame220c);
    saveCaller220c(frame);
    const uint32_t sp = frame.addr();
    const uint32_t state = self.addr + 0x60u;
    (void)Gs_SetAlphaPreset(0u, 1u);
    const uint32_t record = load<uint32_t>(state + kRecord220c) + 8u;
    w214::stateBlock(0u, 0u, 0u, 1u);
    t213vu::identity(sp);
    AxlAddMatrix(1u, gptr<float>(sp));
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Word_RenderTexture_t220)));
    w214::flags();

    const float width = beamWidth220c(state, record);
    buildOffsets220c(sp, state, width);
    w214::copy32(sp + kShift220c + w220x::kUv, kData_Table_BeamUv_C03064_t220);
    (void)Axl_SetRasterTextureState_C04711(w214::sx(load<uint32_t>(state + kSquareTexture220c)), 0);

    bool draw = true;
    if (load<uint32_t>(w220x::game() + w220x::kIndex) != 0u)
        draw = w220x::drawCrossings(sp, state, kLayout220c);
    else
    {
        store<uint32_t>(state + kLayout220c.startSide, 0u);
        store<uint32_t>(state + kLayout220c.endSide, 0u);
    }
    if (draw)
    {
        w220x::drawSquare(sp, kShift220c, state + kLayout220c.start);
        w220x::drawBeam(sp, state, kLayout220c, axis220c(sp, state), [&] { return width * 0.5f; },
                        [&] { return load<uint32_t>(state + kBeamTexture220c); });
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
