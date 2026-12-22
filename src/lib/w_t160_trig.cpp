// Wave t160, lib: cos (C05475) and sin (C05476), the argument reduction wrappers of fdlibm's s_cos.c / s_sin.c over the
// kernels. Present on mugen-1, eigou-1 and eigou-2. Frame 0x20: the reduced y[2] at +0, ra at +0x10.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00276ec8, eigou-1 0x00283c48, eigou-2 0x00277f38; cluster C05475
// SDK symbol database match: cos. |x| <= pi/4 goes to __kernel_cos; inf and NaN give x - x; else the quadrant of
// __ieee754_rem_pio2 picks the kernel and the negations are 0 - value.
uint64_t Libc_cos(uint64_t x)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    const int32_t high = static_cast<int32_t>(x >> 32) & 0x7fffffff;
    if (high <= 0x3fe921fb)
        return Libc_kernel_cos(x, 0u);
    if (high > 0x7fefffff)
        return Libgcc_subdf3(x, x);
    const uint32_t sp = frame.addr();
    const int32_t quadrant = Libc_ieee754_rem_pio2(x, ::ga2::gptr<uint64_t>(sp)) & 3;
    const uint64_t y0 = ::ga2::load<uint64_t>(sp);
    const uint64_t y1 = ::ga2::load<uint64_t>(sp + 8u);
    if (quadrant == 1)
        return Libgcc_subdf3(0u, Libc_kernel_sin(y0, y1, 1));
    if (quadrant == 2)
        return Libgcc_subdf3(0u, Libc_kernel_cos(y0, y1));
    if (quadrant == 0)
        return Libc_kernel_cos(y0, y1);
    return Libc_kernel_sin(y0, y1, 1);
}

// orig mugen-1 0x00276ff0, eigou-1 0x00283d70, eigou-2 0x00278060; cluster C05476
// SDK symbol database match: sin. As cos, with the kernels in sine order.
uint64_t Libc_sin(uint64_t x)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    const int32_t high = static_cast<int32_t>(x >> 32) & 0x7fffffff;
    if (high <= 0x3fe921fb)
        return Libc_kernel_sin(x, 0u, 0);
    if (high > 0x7fefffff)
        return Libgcc_subdf3(x, x);
    const uint32_t sp = frame.addr();
    const int32_t quadrant = Libc_ieee754_rem_pio2(x, ::ga2::gptr<uint64_t>(sp)) & 3;
    const uint64_t y0 = ::ga2::load<uint64_t>(sp);
    const uint64_t y1 = ::ga2::load<uint64_t>(sp + 8u);
    if (quadrant == 1)
        return Libc_kernel_cos(y0, y1);
    if (quadrant == 2)
        return Libgcc_subdf3(0u, Libc_kernel_sin(y0, y1, 1));
    if (quadrant == 0)
        return Libc_kernel_sin(y0, y1, 1);
    return Libgcc_subdf3(0u, Libc_kernel_cos(y0, y1));
}
#endif
GA2_END_DISC_NS
