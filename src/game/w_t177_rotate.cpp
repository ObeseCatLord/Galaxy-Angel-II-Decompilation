// Wave t177, game: turns the basis of an object towards a direction by at most angle * step (VU0 macro mode).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001792e8, mugen-1 0x00183fe0, mugen-2 0x0017ad88, eigou-1 0x00187f00, eigou-2 0x00184b00; cluster C02038
// descriptive name: builds the rotation (C00067, at most `step * angle`) from the object's direction row +0x90 to `target`,
// and applies it to the four rows at +0x70 .. +0xa0; the last row (+0xa0, the position) is put back afterwards.
void Game_TurnBasisTowards_C02038(gptr<void> self, gptr<float> target, float angle, float step)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x60, w114::kS0);
    w114::save(frame, 0x68, w114::kRa);
    const uint32_t sp = frame.addr(), object = self.addr;
    const uint32_t matrix = sp, from = sp + 0x40u, savedRow = sp + 0x50u;
    {
        const __m128i row = ::ga2::load128(object + 0x90u);
        ::ga2::setGpr128(25, row);
        ::ga2::store128(from, row);
    }
    t35vu::makeIdentity(matrix);
    (void)Common_BuildAlignRotation_C00067(gptr<float>(matrix), gptr<float>(from), target, step * angle);
    {
        const __m128i row = ::ga2::load128(object + 0xa0u);
        ::ga2::setGpr128(25, row);
        ::ga2::store128(savedRow, row);
    }
    vu::sqc2(object + 0xa0u, vu::reg(0));
    t35vu::multiplyRows(object + 0x70u, matrix, object + 0x70u, 4u);
    const __m128i row = ::ga2::load128(savedRow);
    ::ga2::setGpr128(25, row);
    ::ga2::store128(object + 0xa0u, row);
}
GA2_END_DISC_NS
