// t220: the draw routine of a beam with a square at its start and a model at its end (C03094; mugen-1 and the eigou
// discs only). The beam part is that of C03064 (w_t220_cross_common.h) with other offsets and no fade. Names are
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
    // The game manager's texture holder.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHolder220d = 0x6f8u;
#else
    constexpr uint32_t kHolder220d = 0x634u;
#endif
    constexpr w220x::Layout kLayout220d = {0xcu, 0x18u, 0x2cu, 0x44u, 0x48u, 0x50u, 0u};

    // Offsets in the effect's block at self+0x60 beyond the layout's: the two model objects, the width, whether the beam
    // is drawn and which object is (2: none).
    constexpr uint32_t kModels220d = 0x4u, kWidth220d = 0x28u, kShown220d = 0x38u, kMode220d = 0x3cu;

    uint32_t texture220d(uint32_t slot)
    {
        return load<uint32_t>(load<uint32_t>(w220x::game() + kHolder220d) + slot);
    }

    // False when the ends are both on the non-negative side of the plane, which leaves out the model as well.
    bool drawBeamPart220d(uint32_t sp, uint32_t state)
    {
        w220x::startOffsets(sp, state, kLayout220d);
        w220x::turnBoth(sp, [&] { return load<uint32_t>(state + kLayout220d.owner) + 0x1a0u; });

        const float width = load<float>(state + kWidth220d);
        const float diagonal = width * 0.5f * w214::fb(0x3fb50265u);
        w220x::scale4(sp + w220x::kEndTurned, diagonal, sp + w220x::kDiagonalA);
        w220x::scale4(sp + w220x::kSideTurned, diagonal, sp + w220x::kDiagonalB);
        for (const uint32_t at : {w220x::kEndTurned, w220x::kEndTurnedBack, w220x::kSideTurned, w220x::kSideTurnedBack})
            w220x::scale4(sp + at, width * 0.5f, sp + at);
        w214::copy32(sp + w220x::kUv, kData_Table_BeamUv_C03094_t220);
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture220d(0x70u)), 0);

        // with model 5, or none, the ends are not tested against the plane
        const uint32_t model = load<uint32_t>(w220x::game() + w220x::kIndex);
        if (model != 0u && model != 5u)
        {
            if (!w220x::drawCrossings(sp, state, kLayout220d))
                return false;
        }
        else
        {
            store<uint32_t>(state + kLayout220d.startSide, 0u);
            store<uint32_t>(state + kLayout220d.endSide, 0u);
        }
        w220x::drawSquare(sp, 0u, state + kLayout220d.start);
        w220x::drawBeam(sp, state, kLayout220d, load<uint32_t>(state + kLayout220d.owner) + 0x1a0u,
                        [&] { return load<float>(state + kWidth220d) * 0.5f; }, [] { return texture220d(0x74u); });
        return true;
    }

    uint32_t modelObject220d(uint32_t state, uint32_t mode)
    {
        return load<uint32_t>(state + kModels220d + (mode << 2));
    }

    // The model object of the mode: unit matrix (+0x10) moved to the end of the beam, shrunk by 0.001 into the ground
    // plane when there is no current model, then its clump updated and its atomics rendered.
    void drawEndModel220d(uint32_t state)
    {
        const uint32_t first = load<uint32_t>(state + kMode220d);
        if (first == 2u)
            return;
        t213vu::identity(modelObject220d(state, first) + 0x10u);

        const uint32_t mode = load<uint32_t>(state + kMode220d);
        const float x = load<float>(state + kLayout220d.end);
        const uint32_t object = modelObject220d(state, mode);
        store<float>(object + 0x40u, x);
        store<float>(object + 0x44u, load<float>(state + kLayout220d.end + 4u));
        store<float>(object + 0x48u, load<float>(state + kLayout220d.end + 8u));
        if (load<uint32_t>(w220x::game() + w220x::kIndex) == 0u)
        {
            const float scale = w214::fb(0x3a83126eu);
            for (uint32_t k = 0; k < 3u; ++k)
            {
                const uint32_t diagonal = object + 0x10u + 0x14u * k;
                store<float>(diagonal, load<float>(diagonal) * scale);
            }
            const uint32_t again = modelObject220d(state, mode);
            const float tx = load<float>(again + 0x40u);
            const float ty = load<float>(again + 0x44u);
            const float tz = load<float>(again + 0x48u);
            store<float>(again + 0x40u, tx * scale);
            store<float>(again + 0x44u, ty * 0.0f);
            store<float>(again + 0x48u, tz * scale);
        }
        const uint32_t last = modelObject220d(state, mode);
        (void)EffectModelClumpUpdateFrame(w214::sx(load<uint32_t>(last)), gptr<float>(last + 0x10u));
        w214::renderAtomics(modelObject220d(state, load<uint32_t>(state + kMode220d)));
    }

    void saveCaller220d(const ::ga2::GuestFrame &frame)
    {
        for (uint32_t i = 0; i < 6u; ++i)
            w114::save(frame, 0x1d0u + 8u * i, w114::kS0 + i);
        w114::save(frame, 0x200u, 22u);
        w114::save(frame, 0x208u, 23u);
        w114::save(frame, 0x210u, 30u);
        w114::save(frame, 0x218u, w114::kRa);
        w214::saveF(frame, 0x220u, 20u);
        w214::saveF(frame, 0x228u, 21u);
    }
}

// orig mugen-1 0x001d2460, eigou-1 0x001d9bf8, eigou-2 0x001d2ff8; cluster C03094
// descriptive name: the draw routine of a beam from self+0x6c to self+0x78, width self+0x88, with a square at its start
// turned with the owner (self+0x8c), drawn while self+0x98 is set, and the model object of mode self+0x9c (objects at
// self+0x64) at its end. Returns 1.
int32_t Game_DrawCrossBeamWithModel_C03094(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x230u);
    saveCaller220d(frame);
    const uint32_t sp = frame.addr();
    const uint32_t state = self.addr + 0x60u;
    (void)Gs_SetAlphaPreset(0u, 1u);
    w214::stateBlock(0u, 0u, 0u, 1u);
    t213vu::identity(sp);
    AxlAddMatrix(1u, gptr<float>(sp));
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Word_RenderTexture_t220)));
    w214::flags();

    bool withModel = true;
    if (load<uint32_t>(state + kShown220d) != 0u)
        withModel = drawBeamPart220d(sp, state);
    if (withModel)
        drawEndModel220d(state);
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
