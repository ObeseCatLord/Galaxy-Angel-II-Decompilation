// t83: coordinate setter of the Axl static packet records (C04802), sibling of the wave t6 setters in w_t6_record.cpp.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x00233448, mugen-1 0x0024cea8, mugen-2 0x00234ef8, eigou-1 0x00259ba8, eigou-2 0x0024df18; cluster C04802
// The word +0x2c (a0) and four corner halfwords of the record at zettai 0x2cf4e0: x from f12 at +0x20, y from f13 at +0x22,
// x from f14 at +0x28, y from f15 at +0x2a. Each is the halfword at zettai 0x2cf368 (x) or 0x2cf36c (y) plus
// cvt.w.s(value * 16.0), the low 16 bits (the same scaling as Axl_SetRecordCorners4_2cf4a0, C04797). The four products
// are formed in the order f15, f12, f13, f14.
void Axl_SetRecordCorners4_2cf4e0(uint32_t a0, float f12, float f13, float f14, float f15)
{
    using ::ga2::at;
    const uint32_t b = kData_Pkt_2cf4e0;
    const float sixteen = ::ga2::floatFromBits(0x41800000u);
    const uint32_t baseX = at<uint16_t>(kData_Half_2cf368);
    const uint32_t baseY = at<uint16_t>(kData_Half_2cf36c);
    const float p15 = f15 * sixteen;
    at<uint32_t>(b + 0x2cu) = a0;
    const float p12 = f12 * sixteen;
    const float p13 = f13 * sixteen;
    const float p14 = f14 * sixteen;
    const uint32_t y1 = baseY + static_cast<uint32_t>(::ga2::cvtWS(p15));
    const uint32_t x0 = baseX + static_cast<uint32_t>(::ga2::cvtWS(p12));
    const uint32_t y0 = baseY + static_cast<uint32_t>(::ga2::cvtWS(p13));
    const uint32_t x1 = baseX + static_cast<uint32_t>(::ga2::cvtWS(p14));
    at<uint16_t>(b + 0x2au) = static_cast<uint16_t>(y1);
    at<uint16_t>(b + 0x20u) = static_cast<uint16_t>(x0);
    at<uint16_t>(b + 0x22u) = static_cast<uint16_t>(y0);
    at<uint16_t>(b + 0x28u) = static_cast<uint16_t>(x1);
}
GA2_END_DISC_NS
