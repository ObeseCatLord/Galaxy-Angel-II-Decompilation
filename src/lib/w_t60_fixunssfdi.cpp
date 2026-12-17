// t60, lib: float to unsigned 64-bit conversion of the C runtime (cluster C06060).
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x0027d468, mugen-1 0x00299068, mugen-2 0x0027ef28, eigou-1 0x002a5de8, eigou-2 0x0029a0e8; cluster C06060
// descriptive name: __fixunssfdi in the shape of libgcc2.c's __fixunssfDI (every operation through the double soft-float
// routines): a negative input gives 0; else b = x * 2^-32, the high word v = (unsigned) b << 32, the remainder x - (double) v
// (a v with bit 63 set is converted as the halved value, rounding bit kept, and doubled), added to v after its (unsigned)
// conversion, or subtracted as (unsigned) -r when the remainder comes out negative. The listing's `bgez` has a nop delay slot
// (its printed "(Delay Slot)" instruction is the first of the negative path).
uint64_t Libgcc_fixunssfdi_C06060(float a)
{
    const uint64_t x = Libgcc_extendsfdf2(a);
    if (Libgcc_cmpdf2(x, 0u) < 0)
        return 0u;
    const uint64_t b = Libgcc_muldf3(x, 0x3df0000000000000ull); // 2^-32 (ori 0xf7c0; dsll32 14)
    uint64_t v = static_cast<uint64_t>(Libgcc_dptoul(b)) << 32;
    uint64_t d;
    if (static_cast<int64_t>(v) < 0)
    {
        const uint64_t halved = (v & 1u) | (v >> 1);
        const uint64_t half = Libgcc_floatdidf(halved);
        d = Libgcc_adddf3(half, half);
    }
    else
    {
        d = Libgcc_floatdidf(v);
    }
    const uint64_t r = Libgcc_subdf3(x, d);
    if (Libgcc_cmpdf2(r, 0u) < 0)
    {
        // UNVERIFIED: unreachable for a float (the remainder x - (high word) is never negative)
        v -= static_cast<uint64_t>(Libgcc_dptoul(Libgcc_subdf3(0u, r)));
    }
    else
    {
        v += static_cast<uint64_t>(Libgcc_dptoul(r));
    }
    return v;
}
GA2_END_DISC_NS
