// t60, game: rebuilds the yaw basis of an object (cluster C06439; mugen-1, eigou-1 and eigou-2 only).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x002aa7b8, eigou-1 0x002b87a8, eigou-2 0x002ab838; cluster C06439
// descriptive name: stores sin(angle) at +0x1a0, 0 at +0x1a4 and cos(angle) at +0x1a8 of the object (sinf C05481 called
// first, cosf C05478 second), then turns the 4x4 matrix at the object + 0x780 (+0x870 on eigou-1) about Y by the angle in
// place (sceVu0RotMatrixY C05161 with out = m). The listing covers the entry routine of a larger gap range; only it is
// translated.
void Game_SetYawBasis_C06439(::ga2::gptr<void> object, float angle)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMatrixOffset = 0x870u;
#else
    constexpr uint32_t kMatrixOffset = 0x780u;
#endif
    const float s = Libc_sinf(angle);
    ::ga2::field<uint32_t>(object, 0x1a4u) = 0u;
    ::ga2::field<float>(object, 0x1a0u) = s;
    const float c = Libc_cosf(angle);
    ::ga2::field<float>(object, 0x1a8u) = c;
    const ::ga2::gptr<float> matrix(object.addr + kMatrixOffset);
    sceVu0RotMatrixY(matrix, matrix, angle);
}
#endif
GA2_END_DISC_NS
