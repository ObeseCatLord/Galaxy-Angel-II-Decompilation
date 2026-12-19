// Wave t117, common: C00858 (the heading in degrees of a point transformed by a matrix). No symbols: the name is descriptive.
// Every number that differs between the discs is taken from that disc's instruction listing (only the data word's address).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t117.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "../game/w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x001312f8, mugen-1 0x00131c78, mugen-2 0x001319b8, eigou-1 0x00131dd8, eigou-2 0x00131c78; cluster C00858
// Descriptive name: 0 when bit 0 of the word at +0x14 is clear. Otherwise the 12 bytes of the vector at the pointer +0x10 (with
// w = 1.0f, stored at +0x10 of the 0x30 byte frame; the copy is two doublewords, the float over the upper word) are multiplied by the
// 4x4 matrix at Common_GetWord20(the word at +4 of the object the global word kData_Ptr_C00858 points to) with the VU0 macro sequence
// (vmulax, vmadday, vmaddaz, vmaddw; the result at the frame base; vf4 .. vf9 and ACC stay as the original leaves them). The result's x
// and z are the arguments (y, x) of Libc_Atan2fWrapper_C05484; the angle in radians times 57.29578 (0x42652ee1) is converted with
// cvt.w.s and returned as a heading: a negative one gets 360 (0x168) added. Frame 0x30: ra at +0x20.
int32_t Common_HeadingOfTransformedPoint_C00858(gptr<void> self)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31])));
    if ((field<uint32_t>(self, 0x14u) & 1u) == 0u)
        return 0;
    const uint32_t vector = field<uint32_t>(self, 0x10u);
    const uint32_t manager = ::ga2::at<uint32_t>(kData_Ptr_C00858);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x10u, ::ga2::load<uint64_t>(vector));
    ::ga2::store<uint64_t>(sp + 0x18u, ::ga2::load<uint64_t>(vector + 8u));
    ::ga2::store<float>(sp + 0x1Cu, 1.0f);
    const uint32_t matrix = Common_GetWord20(gptr<void>(::ga2::at<uint32_t>(manager + 4u)));
    t35vu::multiplyRows(sp + 0x10u, matrix, sp, 1);
    const float x = ::ga2::load<float>(sp);
    const float z = ::ga2::load<float>(sp + 8u);
    const float angle = Libc_Atan2fWrapper_C05484(x, z);
    int32_t heading = ::ga2::cvtWS(angle * ::ga2::floatFromBits(0x42652EE1u));
    if (heading < 0)
        heading = heading + 0x168;
    return heading;
}

GA2_END_DISC_NS
