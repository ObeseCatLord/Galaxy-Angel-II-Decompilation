// t108: the sine kernel of the program's math library (newlib / fdlibm k_sin.c, __kernel_sin; mugen-1, eigou-1 and eigou-2 only).
// Doubles travel as 64 bit integers (soft float): every operation goes through the libgcc routines in the order of the listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t108.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x00279fa8, eigou-1 0x00286d28, eigou-2 0x0027b018; cluster C05496
// __kernel_sin (SDK symbol database match: __kernel_sin; fdlibm k_sin.c) of the double x with the tail y and the flag iy (the whole
// register a2): when the high word of x with the sign cleared is at most 0x3E3FFFFF and (int)x (Libgcc_dptoli) is 0, the result
// is x. Otherwise z = x * x, v = z * x, r = S2 + z * (S3 + z * (S4 + z * (S5 + z * S6))) with the seven doubles at the kData_Dbl_KernelSin
// addresses (slots 5 and 6 are both the S1 slot: the listing reads the first for iy == 0, the second for iy != 0); iy == 0 gives
// x + v * (S1 + z * r), else x - ((z * (0.5 * y - v * r) - y) - v * S1), each operation a libgcc call in the listing's order.
uint64_t Libc_kernel_sin(uint64_t x, uint64_t y, int64_t iy)
{
    // The original's own frame (0x40 bytes): Libgcc_dptoli builds its frame below the live sp, as under the original's frame.
    ::ga2::GuestFrame frame(0x40u);
    using ::ga2::at;
    const int64_t ix = (static_cast<int64_t>(x) >> 32) & 0x7FFFFFFF; // dsra32, and with 0x7FFFFFFF
    if (!(0x3E3FFFFFll < ix))
    {
        if (Libgcc_dptoli(x) == 0)
            return x;
    }
    const uint64_t z = Libgcc_muldf3(x, x);
    const uint64_t v = Libgcc_muldf3(z, x);
    uint64_t r = Libgcc_adddf3(Libgcc_muldf3(z, at<uint64_t>(kData_Dbl_KernelSin0_t108)), at<uint64_t>(kData_Dbl_KernelSin1_t108));
    r = Libgcc_adddf3(Libgcc_muldf3(z, r), at<uint64_t>(kData_Dbl_KernelSin2_t108));
    r = Libgcc_adddf3(Libgcc_muldf3(z, r), at<uint64_t>(kData_Dbl_KernelSin3_t108));
    r = Libgcc_adddf3(Libgcc_muldf3(z, r), at<uint64_t>(kData_Dbl_KernelSin4_t108));
    if (iy == 0)
    {
        const uint64_t t = Libgcc_adddf3(Libgcc_muldf3(z, r), at<uint64_t>(kData_Dbl_KernelSin5_t108));
        return Libgcc_adddf3(x, Libgcc_muldf3(v, t));
    }
    const uint64_t half = 0x3FE0000000000000ull; // ori 0xFF80, dsll32 14
    const uint64_t hy = Libgcc_muldf3(y, half);
    const uint64_t vr = Libgcc_muldf3(v, r);
    uint64_t t = Libgcc_subdf3(hy, vr);
    t = Libgcc_muldf3(z, t);
    t = Libgcc_subdf3(t, y);
    const uint64_t vs = Libgcc_muldf3(v, at<uint64_t>(kData_Dbl_KernelSin6_t108));
    t = Libgcc_subdf3(t, vs);
    return Libgcc_subdf3(x, t);
}
#endif
GA2_END_DISC_NS
