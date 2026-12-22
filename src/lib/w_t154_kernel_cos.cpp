// Wave t154, lib: __kernel_cos (fdlibm k_cos.c, SDK symbol database match) in soft double operations.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

// orig mugen-1 0x00279180, eigou-1 0x00285f00, eigou-2 0x0027a1f0; cluster C05494
// cos(x + y) on [-pi/4, pi/4]: tiny |x| (high word below 0x3E400000) with (int)x == 0 gives 1; else
// z = x*x, r = z*(C1 + ... + z*C6) and, below |x| high word 0x3FD33333, 1 - (z/2 - (z*r - x*y)); else with
// qx = 0.28125 above 0x3FE90000, else |x|/4 (high word - 0x00200000, low word 0): (1 - qx) - ((z/2 - qx) - (z*r - x*y)).
uint64_t Libc_kernel_cos(uint64_t x, uint64_t y)
{
    ::ga2::GuestFrame frame(0x40u);
    const int32_t ix = static_cast<int32_t>(static_cast<uint32_t>(x >> 32) & 0x7FFFFFFFu);
    constexpr uint64_t kOne = 0x3FF0000000000000ull, kHalf = 0x3FE0000000000000ull;
    if (ix <= 0x3E3FFFFF && Libgcc_dptoli(x) == 0)
        return kOne;
    const uint64_t z = Libgcc_muldf3(x, x);
    const auto constant = [](uint32_t address) { return ::ga2::load<uint64_t>(address); };
    uint64_t t = Libgcc_muldf3(z, constant(kData_Dbl_KernelCos_C6_t154));
    t = Libgcc_adddf3(t, constant(kData_Dbl_KernelCos_C5_t154));
    t = Libgcc_muldf3(z, t);
    t = Libgcc_adddf3(t, constant(kData_Dbl_KernelCos_C4_t154));
    t = Libgcc_muldf3(z, t);
    t = Libgcc_adddf3(t, constant(kData_Dbl_KernelCos_C3_t154));
    t = Libgcc_muldf3(z, t);
    t = Libgcc_adddf3(t, constant(kData_Dbl_KernelCos_C2_t154));
    t = Libgcc_muldf3(z, t);
    t = Libgcc_adddf3(t, constant(kData_Dbl_KernelCos_C1_t154));
    const uint64_t r = Libgcc_muldf3(z, t);
    if (ix <= 0x3FD33332)
    {
        const uint64_t hz = Libgcc_muldf3(z, kHalf);
        const uint64_t zr = Libgcc_muldf3(z, r);
        const uint64_t xy = Libgcc_muldf3(x, y);
        return Libgcc_subdf3(kOne, Libgcc_subdf3(hz, Libgcc_subdf3(zr, xy)));
    }
    const uint64_t qx = ix > 0x3FE90000 ? 0x3FD2000000000000ull
                                        : static_cast<uint64_t>(static_cast<uint32_t>(ix) + 0xFFE00000u) << 32;
    const uint64_t hz = Libgcc_subdf3(Libgcc_muldf3(z, kHalf), qx);
    const uint64_t a = Libgcc_subdf3(kOne, qx);
    const uint64_t zr = Libgcc_muldf3(z, r);
    const uint64_t xy = Libgcc_muldf3(x, y);
    return Libgcc_subdf3(a, Libgcc_subdf3(hz, Libgcc_subdf3(zr, xy)));
}

#endif
GA2_END_DISC_NS
