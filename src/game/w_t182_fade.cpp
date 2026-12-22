// t182: the timed ring around the screen centre (C04175), drawn with C04176.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00204288, mugen-1 0x0021d9b8, mugen-2 0x00205d30, eigou-1 0x0022a670, eigou-2 0x0021ea28; cluster C04175
// State self +4 (signed; negative does nothing): the time +8 over the length +0xc goes through curve 2 (Cg_SampleCurve).
// State 0 draws the ring with scale 1 - curve, state 1 with scale curve, both at (320, 240) with radius sqrt(160000),
// thickness 64 and colour 0x80000000; other states do nothing. Descriptive name.
void Game_DrawTimedRing_C04175(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    if (R5900Context *ctx = ::ga2::g_env.ctx)
        ::ga2::store<uint64_t>(frame.addr(), static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31])));
    const int32_t state = field<int32_t>(self, 0x4);
    if (state < 0)
        return;
    const float length = field<float>(self, 0xc);
    const float position = ::ga2::fdivS(field<float>(self, 0x8), length);
    if (state != 0 && state != 1)
        return;
    const float sample = Cg_SampleCurve(position, 2);
    const float radius = std::sqrt(std::fabs(::ga2::floatFromBits(0x481c4000u))); // sqrt.s f14, f14
    const float scale = state == 0 ? ::ga2::floatFromBits(0x3f800000u) - sample : sample;
    Game_DrawFadeRing_C04176(0x80000000u, ::ga2::floatFromBits(0x43a00000u), ::ga2::floatFromBits(0x43700000u), radius,
                             ::ga2::floatFromBits(0x42800000u), scale);
}
GA2_END_DISC_NS
