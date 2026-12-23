// orig eigou-1 0x001e89a8; cluster C03182
// t221: the draw routine of a clipped beam effect with a model at its end.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t221_clip.h"

#include <bit>
#include <cstdint>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The game's word at +0x4f0: 0 on the map.
    inline uint32_t modelBeamMode221() { return at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t213) + 0x4f0u); }

    // The beam from self+0x70 to self+0x7c around the object *(self+0x90), with the thickness self+0x8c. With the game
    // word 0 or 5 it is not cut and both cut flags (self+0xa8 / self+0xac) are cleared. False when the plane hides it
    // all.
    bool modelBeamDraw221(uint32_t sp, uint32_t shot)
    {
        constexpr t221clip::Shot kShot = {0x10u, 0x1cu, 0x30u, 0x1a0u, 0x48u, 0x50u};
        const auto thickness = [shot] { return at<float>(shot + 0x2cu); };
        t221clip::sides(sp, shot, kShot, thickness);
        t221clip::copyUv(sp, kData_Tbl_EigouBeamUv_t221);
        t221clip::texture(0x6f8u, 0xc0u);

        const uint32_t mode = modelBeamMode221();
        const auto space = [] { return modelBeamMode221() != 0u; };
        if (mode == 0u || mode == 5u)
            t221clip::uncut(shot, kShot);
        else if (!t221clip::cut(sp, shot, kShot, kData_Mtx_ClipView_t221, space))
            return false;
        t221clip::body(sp, shot, kShot, thickness, 0x6f8u, 0xc4u, space);
        return true;
    }

    // The model of the kind self+0xa0 (nothing for kind 2), from the table of records at self+0x68: its matrix (record
    // +0x10) is set to the identity moved to the beam's end, scaled by 0.001 with the y place dropped when the game word
    // is 0, and the clump's frame and atomics are updated and rendered.
    void modelBeamModel221(uint32_t shot)
    {
        const uint32_t records = shot + 8u;
        const uint32_t kind = at<uint32_t>(shot + 0x40u);
        if (kind == 2u)
            return;
        t213vu::identity(at<uint32_t>(records + (kind << 2u)) + 0x10u);

        const uint32_t placed = at<uint32_t>(shot + 0x40u);
        const float endX = at<float>(shot + 0x1cu);
        const uint32_t record = at<uint32_t>(records + (placed << 2u));
        at<float>(record + 0x40u) = endX;
        at<float>(record + 0x44u) = at<float>(shot + 0x20u);
        at<float>(record + 0x48u) = at<float>(shot + 0x24u);

        if (modelBeamMode221() == 0u)
        {
            const float scale = t221clip::bits(0x3a83126eu);
            for (uint32_t i = 0; i < 3u; ++i)
                at<float>(record + 0x10u + 0x14u * i) = at<float>(record + 0x10u + 0x14u * i) * scale;
            const uint32_t moved = at<uint32_t>(records + (placed << 2u));
            const float x = at<float>(moved + 0x40u);
            const float y = at<float>(moved + 0x44u);
            const float z = at<float>(moved + 0x48u);
            at<float>(moved + 0x40u) = x * scale;
            at<float>(moved + 0x44u) = y * 0.0f;
            at<float>(moved + 0x48u) = z * scale;
        }

        const uint32_t updated = at<uint32_t>(records + (placed << 2u));
        (void)EffectModelClumpUpdateFrame(t221clip::word(at<uint32_t>(updated)), gptr<float>(updated + 0x10u));

        const uint32_t list = at<uint32_t>(records + (at<uint32_t>(shot + 0x40u) << 2u));
        const uint32_t clump = at<uint32_t>(list);
        uint32_t node = at<uint32_t>(list + 8u);
        int32_t count = static_cast<int32_t>(at<uint32_t>(clump + 0x1cu));
        if (count > 0)
        {
            do
            {
                (void)AxlAtomicRender(t221clip::word(at<uint32_t>(node)));
                --count;
                node = at<uint32_t>(node + 0x18u);
            } while (count != 0);
        }
    }
}

// The effect at self+0x60. While self+0x9c is set the beam is drawn: from self+0x70 to self+0x7c around the object
// *(self+0x90), cut at a plane unless the game's word at +0x4f0 is 0 or 5 (as C07178 does; nothing more is drawn, the
// model included, when both ends are on the cut side). Then the model of the kind self+0xa0 is drawn at the end. Returns
// 1.
// Frame 0x230: matrix +0, the beam's work +0x40..+0x1cf; s0..s7, fp +0x1d0, ra +0x218, f20 +0x220, f21 +0x228.
int32_t Game_DrawClippedModelBeamEffect_C03182(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x230u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 0x1d0u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x210u, 30u);
    w114::save(frame, 0x218u, w114::kRa);
    for (unsigned i = 0; i < 2u; ++i)
        ::ga2::store<uint32_t>(frame.addr() + 0x220u + 8u * i, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20u + i]));
    const uint32_t sp = frame.addr();
    const uint32_t shot = self.addr + 0x60u;

    t221clip::state(sp);
    if (at<uint32_t>(shot + 0x3cu) == 0u || modelBeamDraw221(sp, shot))
        modelBeamModel221(shot);
    t221clip::restore();
    return 1;
}
GA2_END_DISC_NS
#endif
