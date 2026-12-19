// Wave t134, common: the angle between two vectors (C00764). The cluster's address range in the function table also holds the
// leaf routines that follow it (quaternion product and so on); only the code from the entry to its JR (12bff0..12c0b4 on zettai) is this
// function. No symbols: the name is descriptive. The VU0 sequences go through t35vu; vf4 .. vf6 and Q are left as the original leaves them.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "../game/w_t35_vu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t reg(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }
    // lqc2 vf4, (address); vmul.xyz / vaddy.x / vaddz.x; vsqrt; vwaitq; vaddq.x; vdiv; vsub; vwaitq; vmulq.xyz; sqc2 vf6, (address)
    void normaliseAt(uint32_t address)
    {
        vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        vf6 = t35vu::normalise(vf4, vf5, vf6);
        vu::sqc2(address, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
    }
}

// orig zettai 0x0012bff0, mugen-1 0x0012c868, mugen-2 0x0012c6b0, eigou-1 0x0012c9c8, eigou-2 0x0012c868; cluster C00764
// Descriptive name: the angle between two direction vectors. Frame 0x30 (ra at +0x20). The first 16 bytes of each vector (two
// doublewords) are copied to the frame at +0 and +0x10 and normalised there (xyz scaled by 1 / length, w = 0); with
// c = sceVu0InnerProduct of the two copies the result is atan2(sqrt.s(1.0 - c * c), c) (the float left in f0 by the last call).
float Common_AngleBetweenVectors_C00764(gptr<void> a, gptr<void> b)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint64_t>(sp + 0x20u, reg(31u));
    const uint64_t a8 = load<uint64_t>(a.addr + 8u), b8 = load<uint64_t>(b.addr + 8u);
    const uint64_t a0 = load<uint64_t>(a.addr), b0 = load<uint64_t>(b.addr);
    store<uint64_t>(sp + 0x00u, a0);
    store<uint64_t>(sp + 0x08u, a8);
    store<uint64_t>(sp + 0x10u, b0);
    store<uint64_t>(sp + 0x18u, b8);
    normaliseAt(sp);
    normaliseAt(sp + 0x10u);
    const float c = sceVu0InnerProduct(gptr<float>(sp), gptr<float>(sp + 0x10u));
    float f12 = ::ga2::floatFromBits(0x3f800000u);
    const float square = c * c;
    f12 = f12 - square;
    f12 = sqrtf(fabsf(f12)); // sqrt.s f12, f12 (FPU_SQRT_S)
    return Libc_Atan2fWrapper_C05484(f12, c);
}
GA2_END_DISC_NS
