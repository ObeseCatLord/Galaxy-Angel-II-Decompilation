// Wave t56, game: the scaled offset setter of a unit object (C01936). Names are descriptive (no symbols); every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

// orig zettai 0x00171420, mugen-1 0x0017bd78, mugen-2 0x00172ec0, eigou-1 0x0017fbd8, eigou-2 0x0017c898; cluster C01936
// descriptive name: a float f = 1.0 - g / 1000.0 where g is Game_GetFloatByRange168(self) (zettai, mugen-2) or
// Game_GetFloatByState16C(self) (mugen-1, eigou-1, eigou-2). When f is below 0 the flag word (+0x2c0; +0x30c on mugen-1 and eigou-2,
// +0x320 on eigou-1) is cleared and nothing else is written. Otherwise f is capped at 1.0, the flag word becomes 1, the three
// floats after it become x * f, y * f, z * f, the 16 bytes at vec are copied (lq / sq, address & ~15) to the vector slot (+0x2e0;
// +0x320, +0x340) and the float after the three (+0x2d0; +0x31c, +0x330) becomes w * f. $t9 is left holding the copied quad.
void Game_SetScaledOffsetByDistance_C01936(float x, float y, float z, float w, gptr<void> self, gptr<const void> vec)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFlag = 0x2C0, kX = 0x2C4, kY = 0x2C8, kZ = 0x2CC, kW = 0x2D0, kVec = 0x2E0;
    const float distance = Game_GetFloatByRange168(self);
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x320, kX = 0x324, kY = 0x328, kZ = 0x32C, kW = 0x330, kVec = 0x340;
    const float distance = Game_GetFloatByState16C(self);
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kFlag = 0x30C, kX = 0x310, kY = 0x314, kZ = 0x318, kW = 0x31C, kVec = 0x320;
    const float distance = Game_GetFloatByState16C(self);
#endif
    const float one = floatFromBits(0x3F800000u);
    const float thousand = floatFromBits(0x447A0000u);
    const float zero = floatFromBits(0u);
    float f = one - ::ga2::fdivS(distance, thousand);
    if (f < zero)
    {
        field<uint32_t>(self, kFlag) = 0u;
        return;
    }
    if (one < f)
        f = one;
    const float fx = x * f;
    const float fy = y * f;
    field<uint32_t>(self, kFlag) = 1u;
    const float fz = z * f;
    field<float>(self, kX) = fx;
    field<float>(self, kY) = fy;
    field<float>(self, kZ) = fz;
    const __m128i quad = ::ga2::load128(vec.addr);
    ::ga2::setGpr128(25u, quad);
    ::ga2::store128(self.addr + kVec, quad);
    field<float>(self, kW) = w * f;
}
GA2_END_DISC_NS
