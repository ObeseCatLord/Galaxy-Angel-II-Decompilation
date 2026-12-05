// libmpeg motion-compensation reference setup (N6, group A).
#include "ga2gen.h"

#include "ga2/data_addr_n6_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00254240, mugen-1 0x0026de40, mugen-2 0x00255cf0, eigou-1 0x0027abc0, eigou-2 0x0026eeb0; cluster 5293
// libmpeg _getRef0 (SDK symbol database match): fills the two prediction descriptors (luma at +0x48, chroma at +0xb8,
// 0x1c bytes per slot of the decoder context's current row) of the row `ctx->+0x820` (rows 0x140 apart from +0x5a0) for
// one motion vector: source address (+0), start column (+4), the two run lengths (+8/+0xc), the line stride (+0x10), the
// two reference addresses (+0x14/+0x18), and stores the two selected function pointers (tables of eight, index from the
// vector's half-pel flags) into the row's slot words (+0x5c8, +0x5d8), then counts the slot (+0x6cc of the row).
// `pic` is a picture with the plane base at +0 and the width in macroblocks at +0x10. The result register is not used.
void Mpeg_getRef0(gptr<void> ctx, gptr<void> pic, int32_t p3, int32_t p4, int32_t p5, int32_t p6, int32_t p7, int32_t p8, int32_t p9, int32_t p10, int32_t p11,
                  int32_t p12)
{
    const uint32_t t7 = ctx.addr;
    const int32_t row = field<int32_t>(ctx, 0x820);
    int32_t rowOff = row * 0x140;
    const int32_t dstBase = field<int32_t>(ctx, 0x830);
    const int32_t slot = at<int32_t>(t7 + 0x6ccu + static_cast<uint32_t>(rowOff));
    const uint32_t rowBase = t7 + static_cast<uint32_t>(rowOff + 0x5a0);
    const uint32_t chroma = rowBase + static_cast<uint32_t>(slot * 0x1c + 0xb8); // piVar11
    const uint32_t luma = rowBase + static_cast<uint32_t>(slot * 0x1c + 0x48);   // piVar10
    const int32_t shift = p11; // sllv/srav use the low five bits

    int32_t v = p10 >> 1;
    if (p11 != 0)
        v = v << 1;
    int32_t col = v + p8 + (p5 + p3);          // t3
    int32_t y = (p9 >> 1) + p7;                // t2
    const int32_t stride = field<int32_t>(pic, 0x10);
    const int32_t planeBase = field<int32_t>(pic, 0);
    const int32_t by = y >> 4;
    const int32_t bx = col >> 4;
    const int32_t mb = by * stride + bx;
    const int32_t ref0 = planeBase + mb * 0x180;            // s3
    const int32_t ref1 = (mb + stride) * 0x180 + planeBase; // s4
    const int32_t yRem = y - by * 16;
    const uint32_t slotRow = t7 + static_cast<uint32_t>(slot * 4 + rowOff);
    col = col - bx * 16;                                    // t3 (remainder)
    const int32_t odd10 = p10 & 1;
    const int32_t odd9 = p9 & 1;

    field<int32_t>(gptr<void>(luma), 4) = yRem;
    at<int32_t>(slotRow + 0x5a8u) = ref0;
    at<int32_t>(slotRow + 0x5b8u) = ref1;
    field<int32_t>(gptr<void>(luma), 0) = dstBase + (p4 + p5) * 0x20;
    if (odd10 == 0)
    {
        if (col + (p6 << (shift & 31)) < 0x11)
        {
            field<int32_t>(gptr<void>(luma), 8) = p6;
            field<int32_t>(gptr<void>(luma), 0xc) = 0;
        }
        else
        {
            const int32_t first = (0x10 >> (shift & 31)) - (col >> (shift & 31));
            field<int32_t>(gptr<void>(luma), 8) = first;
            field<int32_t>(gptr<void>(luma), 0xc) = p6 - first;
        }
    }
    else
    {
        if (col + (p6 << (shift & 31)) < 0x10)
        {
            field<int32_t>(gptr<void>(luma), 8) = p6;
            field<int32_t>(gptr<void>(luma), 0xc) = 0;
        }
        else
        {
            const int32_t first = (0x10 >> (shift & 31)) - (col >> (shift & 31)) - 1;
            field<int32_t>(gptr<void>(luma), 8) = first;
            field<int32_t>(gptr<void>(luma), 0xc) = p6 - first;
        }
    }

    int32_t lumaBase; // t0: the base the chroma addresses use
    if (field<int32_t>(ctx, 0x87c) == 0)
    {
        const int32_t r = field<int32_t>(ctx, 0x820);
        const int32_t base = at<int32_t>(t7 + static_cast<uint32_t>(r * 0x140) + 0x5a0u) + slot * 0x600;
        lumaBase = base;
        field<int32_t>(gptr<void>(luma), 0x14) = base + col * 16;
        field<int32_t>(gptr<void>(luma), 0x18) = base + col * 16 + 0x300;
    }
    else
    {
        lumaBase = ref0;
        field<int32_t>(gptr<void>(luma), 0x18) = ref1 + col * 16;
        field<int32_t>(gptr<void>(luma), 0x14) = ref0 + col * 16;
    }
    const int32_t p9half = (p9 + static_cast<int32_t>(static_cast<uint32_t>(p9) >> 31)) >> 1;
    const int32_t p10sgn = p10 + static_cast<int32_t>(static_cast<uint32_t>(p10) >> 31);
    const int32_t p10half = p10sgn >> 1;
    const int32_t idxHi = (p12 << 2);
    const int32_t p6half = p6 >> 1;
    const int32_t p5half = p5 >> 1;
    field<int32_t>(gptr<void>(luma), 0x10) = 0x10 << (shift & 31);
    const int32_t y2 = ((p9 + static_cast<int32_t>(static_cast<uint32_t>(p9) >> 31)) >> 2) + (p7 >> 1);
    int32_t col2; // t3
    if (p11 == 0)
        col2 = ((p10sgn >> 2) + (p8 >> 1)) + (p5half + p3);
    else
        col2 = (((p10sgn >> 2) << 1) + (p8 >> 1)) + (p5half + p3);
    const int32_t by2 = y2 >> 3;
    const int32_t bx2 = col2 >> 3;
    const int32_t col2Rem = col2 - bx2 * 8;
    const int32_t odd10half = p10half & 1;
    const int32_t odd9half = p9half & 1;
    const int32_t idxA = idxHi | (odd9 << 1) | odd10;

    field<int32_t>(gptr<void>(chroma), 4) = y2 - by2 * 8;
    field<int32_t>(gptr<void>(chroma), 0) = dstBase + (p4 + p5half) * 0x10 + 0x200;
    if (odd10half == 0)
    {
        if (col2Rem + (p6half << (shift & 31)) < 9)
        {
            field<int32_t>(gptr<void>(chroma), 8) = p6half;
            field<int32_t>(gptr<void>(chroma), 0xc) = 0;
        }
        else
        {
            const int32_t first = (8 >> (shift & 31)) - (col2Rem >> (shift & 31));
            field<int32_t>(gptr<void>(chroma), 8) = first;
            field<int32_t>(gptr<void>(chroma), 0xc) = p6half - first;
        }
    }
    else
    {
        if (col2Rem + (p6half << (shift & 31)) < 8)
        {
            field<int32_t>(gptr<void>(chroma), 8) = p6half;
            field<int32_t>(gptr<void>(chroma), 0xc) = 0;
        }
        else
        {
            const int32_t first = (8 >> (shift & 31)) - (col2Rem >> (shift & 31)) - 1;
            field<int32_t>(gptr<void>(chroma), 8) = first;
            field<int32_t>(gptr<void>(chroma), 0xc) = p6half - first;
        }
    }
    const int32_t off = (((by2 - by) * 2) + (bx2 - bx)) * 0x180;
    if (field<int32_t>(ctx, 0x87c) == 0)
    {
        const int32_t a = lumaBase + off;
        field<int32_t>(gptr<void>(chroma), 0x18) = a + (col2Rem * 8 + 0x400);
        field<int32_t>(gptr<void>(chroma), 0x14) = a + (col2Rem * 8 + 0x100);
    }
    else
    {
        const int32_t c = col2Rem * 8 + 0x100;
        int32_t first;
        if (static_cast<uint32_t>(off + c) < 0x301u)
            first = ref0 + off + c;
        else
            first = ref1 + off + c - 0x300;
        field<int32_t>(gptr<void>(chroma), 0x14) = first;
        field<int32_t>(gptr<void>(chroma), 0x18) = ref1 + off + col2Rem * 8 + 0x100;
    }
    field<int32_t>(gptr<void>(chroma), 0x10) = 8 << (shift & 31);
    const uint32_t fnA = at<uint32_t>(kData_MpegRef0FuncsA + static_cast<uint32_t>(idxA) * 4u);
    const int32_t row2 = field<int32_t>(ctx, 0x820);
    const int32_t idxB = idxHi | (odd9half << 1) | odd10half;
    const uint32_t counter = t7 + 0x6ccu + static_cast<uint32_t>(row2 * 0x140);
    const uint32_t slotRow2 = t7 + static_cast<uint32_t>(slot * 4 + row2 * 0x140);
    const int32_t n = at<int32_t>(counter);
    at<uint32_t>(slotRow2 + 0x5c8u) = fnA;
    const uint32_t fnB = at<uint32_t>(kData_MpegRef0FuncsB + static_cast<uint32_t>(idxB) * 4u);
    at<int32_t>(counter) = n + 1;
    at<uint32_t>(slotRow2 + 0x5d8u) = fnB;
}
GA2_END_DISC_NS
