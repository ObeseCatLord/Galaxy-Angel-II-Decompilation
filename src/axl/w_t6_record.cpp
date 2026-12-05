// Setters of the static packet records of the Axl library (wave t6): four bytes into a record (C04781, C04788, C04795,
// C04800) and the coordinates of a record's corners (C04782, C04785, C04789, C04797, C04801). The records are the blocks
// C04771 initialises; the coordinate setters scale their float arguments by 16 (cvt.w.s, ga2::cvtWS) and add the halfwords
// at zettai 0x2cf368 / 0x2cf36c (C04801: subtract half of the words at 0x2cf360 / 0x2cf364 and add 0x800, shifted by 4).
// All stores are RAM stores; the addresses of the data on each disc are in data_addr_wave_t6.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    // sb x4: the low byte of each argument (a3 first, as the original stores it)
    void setBytes(uint32_t base, uint32_t off, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
    {
        at<uint8_t>(base + off + 3u) = static_cast<uint8_t>(a3);
        at<uint8_t>(base + off + 0u) = static_cast<uint8_t>(a0);
        at<uint8_t>(base + off + 1u) = static_cast<uint8_t>(a1);
        at<uint8_t>(base + off + 2u) = static_cast<uint8_t>(a2);
    }

    // halfword = (halfword at zettai 0x2cf368 or 0x2cf36c) + cvt.w.s(v * 16), the low 16 bits
    uint16_t cornerX(float v)
    {
        return static_cast<uint16_t>(static_cast<uint32_t>(at<uint16_t>(kData_Half_2cf368)) + static_cast<uint32_t>(::ga2::cvtWS(v * 16.0f)));
    }
    uint16_t cornerY(float v)
    {
        return static_cast<uint16_t>(static_cast<uint32_t>(at<uint16_t>(kData_Half_2cf36c)) + static_cast<uint32_t>(::ga2::cvtWS(v * 16.0f)));
    }
} // namespace

// orig zettai 0x002328e0, mugen-1 0x0024c340, mugen-2 0x00234390, eigou-1 0x00259040, eigou-2 0x0024d3b0; cluster 4781
// The low bytes of the four arguments into bytes +0x18..+0x1b of the record at zettai 0x2cf5f0.
void Axl_SetRecordBytes_2cf5f0(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    setBytes(kData_Pkt_2cf5f0, 0x18, a0, a1, a2, a3);
}

// orig zettai 0x00232d50, mugen-1 0x0024c7b0, mugen-2 0x00234800, eigou-1 0x002594b0, eigou-2 0x0024d820; cluster 4788
// The low bytes of the four arguments into bytes +0x20..+0x23 of the record at zettai 0x2cf690.
void Axl_SetRecordBytes_2cf690(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    setBytes(kData_Pkt_2cf690, 0x20, a0, a1, a2, a3);
}

// orig zettai 0x00233280, mugen-1 0x0024cce0, mugen-2 0x00234d30, eigou-1 0x002599e0, eigou-2 0x0024dd50; cluster 4795
// The low bytes of the four arguments into bytes +0x18..+0x1b of the record at zettai 0x2cf4a0.
void Axl_SetRecordBytes_2cf4a0(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    setBytes(kData_Pkt_2cf4a0, 0x18, a0, a1, a2, a3);
}

// orig zettai 0x002333c0, mugen-1 0x0024ce20, mugen-2 0x00234e70, eigou-1 0x00259b20, eigou-2 0x0024de90; cluster 4800
// The low bytes of the four arguments into bytes +0x18..+0x1b of the record at zettai 0x2cf4e0.
void Axl_SetRecordBytes_2cf4e0(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    setBytes(kData_Pkt_2cf4e0, 0x18, a0, a1, a2, a3);
}

// orig zettai 0x002329c8, mugen-1 0x0024c428, mugen-2 0x00234478, eigou-1 0x00259128, eigou-2 0x0024d498; cluster 4782
// Four words (+0x24, +0x2c, +0x34, +0x3c) and eight corner halfwords (+0x20, +0x22, +0x28, +0x2a, +0x30, +0x32, +0x38, +0x3a;
// x from f12, f14, f16, f18 and y from f13, f15, f17, f19) of the record at zettai 0x2cf5f0.
void Axl_SetRecordCorners8_2cf5f0(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, float f12, float f13, float f14, float f15, float f16, float f17, float f18, float f19)
{
    const uint32_t b = kData_Pkt_2cf5f0;
    at<uint32_t>(b + 0x34u) = a2;
    at<uint32_t>(b + 0x24u) = a0;
    at<uint32_t>(b + 0x2cu) = a1;
    at<uint32_t>(b + 0x3cu) = a3;
    const uint16_t x0 = cornerX(f12), y0 = cornerY(f13), x1 = cornerX(f14), y1 = cornerY(f15);
    const uint16_t x2 = cornerX(f16), y2 = cornerY(f17), x3 = cornerX(f18), y3 = cornerY(f19);
    at<uint16_t>(b + 0x20u) = x0;
    at<uint16_t>(b + 0x22u) = y0;
    at<uint16_t>(b + 0x28u) = x1;
    at<uint16_t>(b + 0x2au) = y1;
    at<uint16_t>(b + 0x30u) = x2;
    at<uint16_t>(b + 0x32u) = y2;
    at<uint16_t>(b + 0x38u) = x3;
    at<uint16_t>(b + 0x3au) = y3;
}

// orig zettai 0x00232c18, mugen-1 0x0024c678, mugen-2 0x002346c8, eigou-1 0x00259378, eigou-2 0x0024d6e8; cluster 4785
// As Axl_SetRecordCorners8_2cf5f0 for the record at zettai 0x2cf630 (words +0x24, +0x34, +0x44, +0x54; halfwords +0x20, +0x22,
// +0x30, +0x32, +0x40, +0x42, +0x50, +0x52).
void Axl_SetRecordCorners8_2cf630(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, float f12, float f13, float f14, float f15, float f16, float f17, float f18, float f19)
{
    const uint32_t b = kData_Pkt_2cf630;
    at<uint32_t>(b + 0x44u) = a2;
    at<uint32_t>(b + 0x24u) = a0;
    at<uint32_t>(b + 0x34u) = a1;
    at<uint32_t>(b + 0x54u) = a3;
    const uint16_t x0 = cornerX(f12), y0 = cornerY(f13), x1 = cornerX(f14), y1 = cornerY(f15);
    const uint16_t x2 = cornerX(f16), y2 = cornerY(f17), x3 = cornerX(f18), y3 = cornerY(f19);
    at<uint16_t>(b + 0x20u) = x0;
    at<uint16_t>(b + 0x22u) = y0;
    at<uint16_t>(b + 0x30u) = x1;
    at<uint16_t>(b + 0x32u) = y1;
    at<uint16_t>(b + 0x40u) = x2;
    at<uint16_t>(b + 0x42u) = y2;
    at<uint16_t>(b + 0x50u) = x3;
    at<uint16_t>(b + 0x52u) = y3;
}

// orig zettai 0x00232e38, mugen-1 0x0024c898, mugen-2 0x002348e8, eigou-1 0x00259598, eigou-2 0x0024d908; cluster 4789
// As Axl_SetRecordCorners8_2cf630 for the record at zettai 0x2cf690 (every offset 8 higher: words +0x2c, +0x3c, +0x4c, +0x5c;
// halfwords +0x28, +0x2a, +0x38, +0x3a, +0x48, +0x4a, +0x58, +0x5a).
void Axl_SetRecordCorners8_2cf690(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, float f12, float f13, float f14, float f15, float f16, float f17, float f18, float f19)
{
    const uint32_t b = kData_Pkt_2cf690;
    at<uint32_t>(b + 0x4cu) = a2;
    at<uint32_t>(b + 0x2cu) = a0;
    at<uint32_t>(b + 0x3cu) = a1;
    at<uint32_t>(b + 0x5cu) = a3;
    const uint16_t x0 = cornerX(f12), y0 = cornerY(f13), x1 = cornerX(f14), y1 = cornerY(f15);
    const uint16_t x2 = cornerX(f16), y2 = cornerY(f17), x3 = cornerX(f18), y3 = cornerY(f19);
    at<uint16_t>(b + 0x28u) = x0;
    at<uint16_t>(b + 0x2au) = y0;
    at<uint16_t>(b + 0x38u) = x1;
    at<uint16_t>(b + 0x3au) = y1;
    at<uint16_t>(b + 0x48u) = x2;
    at<uint16_t>(b + 0x4au) = y2;
    at<uint16_t>(b + 0x58u) = x3;
    at<uint16_t>(b + 0x5au) = y3;
}

// orig zettai 0x00233308, mugen-1 0x0024cd68, mugen-2 0x00234db8, eigou-1 0x00259a68, eigou-2 0x0024ddd8; cluster 4797
// The word +0x3c and four corner halfwords (+0x28 x from f12, +0x2a y from f13, +0x38 x from f14, +0x3a y from f15) of the
// record at zettai 0x2cf4a0.
void Axl_SetRecordCorners4_2cf4a0(uint32_t a0, float f12, float f13, float f14, float f15)
{
    const uint32_t b = kData_Pkt_2cf4a0;
    at<uint32_t>(b + 0x3cu) = a0;
    const uint16_t x0 = cornerX(f12), y0 = cornerY(f13), x1 = cornerX(f14), y1 = cornerY(f15);
    at<uint16_t>(b + 0x28u) = x0;
    at<uint16_t>(b + 0x2au) = y0;
    at<uint16_t>(b + 0x38u) = x1;
    at<uint16_t>(b + 0x3au) = y1;
}

// orig zettai 0x002333e0, mugen-1 0x0024ce40, mugen-2 0x00234e90, eigou-1 0x00259b40, eigou-2 0x0024deb0; cluster 4801
// The word +0x2c (t0, the fifth argument) and four halfwords of the record at zettai 0x2cf4e0: (a0 - w/2 + 0x800) << 4 at +0x20,
// (a1 - h/2 + 0x800) << 4 at +0x22, (a2 - w/2 + 0x800) << 4 at +0x28 and (a3 - h/2 + 0x800) << 4 at +0x2a, where w and h are
// the words at zettai 0x2cf360 and 0x2cf364 (logical shifts).
void Axl_SetRecordCentered4_2cf4e0(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0)
{
    const uint32_t b = kData_Pkt_2cf4e0;
    const uint32_t halfW = at<uint32_t>(kData_Word_2cf360) >> 1;
    const uint32_t halfH = at<uint32_t>(kData_Word_2cf364) >> 1;
    at<uint32_t>(b + 0x2cu) = t0;
    a2 -= halfW;
    a3 -= halfH;
    a0 -= halfW;
    a1 -= halfH;
    a0 += 0x800u;
    a1 += 0x800u;
    a2 += 0x800u;
    a3 += 0x800u;
    at<uint16_t>(b + 0x20u) = static_cast<uint16_t>(a0 << 4);
    at<uint16_t>(b + 0x22u) = static_cast<uint16_t>(a1 << 4);
    at<uint16_t>(b + 0x28u) = static_cast<uint16_t>(a2 << 4);
    at<uint16_t>(b + 0x2au) = static_cast<uint16_t>(a3 << 4);
}

GA2_END_DISC_NS
