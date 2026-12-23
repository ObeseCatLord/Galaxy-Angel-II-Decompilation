// orig zettai 0x001c8ef0, mugen-2 0x001ca990; cluster C07178
// t221: the draw routine of a beam effect that is cut off at a plane and capped with crossed quads.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t221_clip.h"

#include <bit>
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// The effect at self+0x60: the kind block *(self+0x64)+8, the start point self+0x68, the end point self+0x74 and the
// object *(self+0x80). The thickness fades from 400 by the time self+0x84. With the game's flag word (Game_GetWord448)
// clear both cut flags are cleared and everything is drawn on the map. Otherwise the beam is cut at a plane: self+0x94 /
// self+0x98 say that the start / the end has a plane dot of 0 or more; both set draws nothing, one set puts a cap at the
// crossing point (self+0xa0) and the strips end there. Then the cap at the start, two half quads at the start and two
// strips are drawn. Returns 1.
// Frame 0x240: matrix +0, sides +0x40..+0x70, point +0x80, quaternion +0x90, turn +0xa0, E/F +0xe0, corners +0x100,
// uv +0x130, plane +0x150, matrix +0x160, ends +0x1a0 / +0x1b0, H +0x1c0; s0..s7, fp +0x1d0, ra +0x218, f20..f22 +0x220.
int32_t Game_DrawClippedBeamEffect_C07178(gptr<void> self)
{
    constexpr t221clip::Shot kShot = {8u, 0x14u, 0x20u, 0x190u, 0x34u, 0x40u};
    ::ga2::GuestFrame frame(0x240u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 0x1d0u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x210u, 30u);
    w114::save(frame, 0x218u, w114::kRa);
    for (unsigned i = 0; i < 3u; ++i)
        ::ga2::store<uint32_t>(frame.addr() + 0x220u + 8u * i, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20u + i]));
    const uint32_t sp = frame.addr();
    const uint32_t shot = self.addr + 0x60u;

    const uint32_t record = at<uint32_t>(shot + 4u);
    t221clip::state(sp);

    const float thickness =
        t213vu::fade(t221clip::bits(0x43c80000u), at<float>(record + 8u + 0x10u), at<float>(shot + 0x24u));
    t221clip::sides(sp, shot, kShot, [thickness] { return thickness; });
    t221clip::copyUv(sp, kData_Tbl_ClipBeamUv_t221);
    t221clip::texture(0x584u, 0x84u);

    // Asked again at every corner: the flag word of the game.
    const auto space = [] { return Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Game_t213))) != 0u; };
    if (!space())
        t221clip::uncut(shot, kShot);
    else if (!t221clip::cut(sp, shot, kShot, kData_Mtx_ClipView_t221, space))
    {
        t221clip::restore();
        return 1;
    }
    t221clip::body(sp, shot, kShot, [thickness] { return thickness; }, 0x584u, 0x88u, space);
    t221clip::restore();
    return 1;
}
GA2_END_DISC_NS
#endif
