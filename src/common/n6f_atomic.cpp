// A per-object depth/visibility update (N6, fast-path natives, group F): the recompiled original runs the declined call.
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    inline bool overlaps4(uint32_t a, uint32_t b, uint32_t blen) // [a, a+4) and [b, b+blen) share a RAM byte
    {
        return ((a - b) & PS2_RAM_MASK) < blen || ((b - a) & PS2_RAM_MASK) < 4u;
    }
}

// orig zettai 0x00118720, mugen-1 0x00118878, mugen-2 0x001187a0, eigou-1 0x00118878, eigou-2 0x00118878; cluster 437
// The assert string inlined in it is AxlAtomicGetBoundingBox's "pFrame != NULL" (axl_clump.h line 0x266; name hint of the
// cluster). Descriptive name: updates the object's flag (+0x10) and depth (+0xc). Object words: +0x20 frame object,
// +0x24 model/atomic object, +0x28 force flag. With the force flag set the flag becomes 1; otherwise the model object (+0x24) is
// consulted: nonzero words +0x14 or +0x18 give depth 0 and return without touching the flag; else the flag is 1 when
// 0 < float(+0xd4) < 1.0, else 0, and a zero word +0xd8 gives depth -1.0f and returns. A flag of 0 gives depth 0.
// Otherwise the depth is the z of the vector (model +0x70..+0x78) + (frame's frame +0x18..+0x20, 1.0) transformed by
// the matrix at kData_Matrix_2cefe0 (sceVu0ApplyMatrix on a 16-byte stack local; the VU0 state follows).
// Decline condition: the frame object word (+0x20) is 0 on the path that reaches it (the assert; UNVERIFIED).
// Hoisting: the original stores the flag (+0x10) before it tests +0x20. The native decides everything read-only from the
// entry state, and declines when [+0x10, +0x14) overlaps any word the original reads after that store (+0xd8 of the
// model object, +0x18 of the frame object, the frame's three floats, the model's three floats, the matrix) or when
// any of those addresses is not RAM. The remaining stores (flag, depth) happen in the original's order.
void Common_UpdateAtomicDepth(gptr<void> obj)
{
    const uint32_t o = obj.addr;
    if (Ps2IsSpecialAddress(o) || Ps2IsSpecialAddress(o + 0x2fu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const uint32_t flagAddr = o + 0x10u;
    const uint32_t model = field<uint32_t>(obj, 0x24);
    const bool force = field<int32_t>(obj, 0x28) != 0;
    if (Ps2IsSpecialAddress(model) || Ps2IsSpecialAddress(model + 0xdbu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    int32_t flag = 1;
    bool noDepth = false; // the model's word +0xd8 is zero: depth -1.0f
    if (!force)
    {
        if (at<int32_t>(model + 0x14u) != 0 || at<int32_t>(model + 0x18u) != 0)
        {
            field<int32_t>(obj, 0xc) = 0; // no flag store on this path
            return;
        }
        const float alpha = at<float>(model + 0xd4u);
        flag = (alpha < 1.0f && 0.0f < alpha) ? 1 : 0;
        noDepth = at<int32_t>(model + 0xd8u) == 0;
        // the flag store comes before the original reads +0xd8
        if (overlaps4(flagAddr, model + 0xd8u, 4u))
            ::ga2::decline("write aliases a hoisted read"); // UNVERIFIED: the flag store aliases the word read after it
    }
    if (noDepth || flag == 0)
    {
        field<int32_t>(obj, 0x10) = flag;
        if (noDepth)
            field<uint32_t>(obj, 0xc) = 0xbf800000u;
        else
            field<int32_t>(obj, 0xc) = 0;
        return;
    }
    const uint32_t frame = field<uint32_t>(obj, 0x20); // s1
    if (frame == 0u)
        ::ga2::decline("assert C05648"); // UNVERIFIED: the assert (pFrame != NULL)
    if (Ps2IsSpecialAddress(frame + 0x18u) || Ps2IsSpecialAddress(frame + 0x1bu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const uint32_t child = at<uint32_t>(frame + 0x18u); // v1: the frame's frame (positions at +0x18..+0x20)
    if (Ps2IsSpecialAddress(child + 0x18u) || Ps2IsSpecialAddress(child + 0x23u) || Ps2IsSpecialAddress(model + 0x70u) ||
        Ps2IsSpecialAddress(model + 0x7bu) || Ps2IsSpecialAddress(kData_Matrix_2cefe0) || Ps2IsSpecialAddress(kData_Matrix_2cefe0 + 0x3fu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    // the flag store must not change what the original reads after it
    if (overlaps4(flagAddr, frame + 0x18u, 4u) || overlaps4(flagAddr, child + 0x18u, 12u) || overlaps4(flagAddr, model + 0x70u, 12u) ||
        overlaps4(flagAddr, kData_Matrix_2cefe0, 0x40u))
        ::ga2::decline("write aliases a hoisted read"); // UNVERIFIED: the flag store aliases a word read after it
    field<int32_t>(obj, 0x10) = flag;
    ::ga2::GuestFrame local(0x30);
    const gptr<float> v = local.ptr<float>(0);
    v[0] = at<float>(model + 0x70u) + at<float>(child + 0x18u);
    v[1] = at<float>(model + 0x74u) + at<float>(child + 0x1cu);
    v[3] = 1.0f;
    v[2] = at<float>(model + 0x78u) + at<float>(child + 0x20u);
    sceVu0ApplyMatrix(v, gptr<float>(kData_Matrix_2cefe0), v);
    field<float>(obj, 0xc) = v[2];
}

GA2_END_DISC_NS
