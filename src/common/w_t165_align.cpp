// Wave t165, common: the rotation matrix that turns one direction towards another, limited to a largest angle (VU0 macro
// mode). Identical on all five discs.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    void normaliseAt(uint32_t address)
    {
        const vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        t35vu::normalise(vf4, vf5, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::sqc2(address, vf6);
    }

    // vf4 (already loaded) x the quadword at `second` -> `destination` (vopmula / vopmsub, sqc2)
    void crossWith(uint32_t second, uint32_t destination)
    {
        vu::Vec vf4 = vu::reg(4);
        const vu::Vec vf5 = vu::lqc2(second);
        const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
        vf4 = vu::opmsub(vf4, acc, vf5, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setAcc(acc);
        vu::sqc2(destination, vf4);
    }

    // lqc2 vf4; vmul.xyz vf4, vf4, vf4; vaddy.x; vaddz.x; vsqrt Q, vf4x; cfc2.ni t9, Q: the length of the quadword
    float lengthAt(uint32_t address)
    {
        vu::Vec vf4 = vu::lqc2(address);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
        t35vu::setGprLow(25, vu::bits(vu::q()));
        return vu::q();
    }
}

// orig zettai 0x1040d0, mugen-1 0x104130, mugen-2 0x104158, eigou-1 0x104130, eigou-2 0x104130; cluster C00067
// descriptive name: writes to `out` a rotation built from the directions `from` and `to` (both normalised in place). The
// angle between them is acos of the clamped dot product. Up to maxAngle the quaternion is (cross / s, s / 2) with
// s = sqrt((angle + 1) * 2) - the angle, not the dot product, as the program has it - and the result is 0; a tiny s writes
// diag(-1, -1, -1, 1). Above maxAngle the rotation is by maxAngle about the normalised cross product (result 1); when that
// cross product is tiny the axis comes from (-y, -z, x) of `from`, and when this one is tiny too, the identity (result 0).
// Frame 0x70: quaternion +0, cross +0x10, the helper vector +0x20, s0 +0x30, s1 +0x38, s2 +0x40, s3 +0x48, s4 +0x50,
// ra +0x58, f20 +0x60.
int32_t Common_BuildAlignRotation_C00067(gptr<float> out, gptr<float> from, gptr<float> to, float maxAngle)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    const uint32_t cross = sp + 0x10u, helper = sp + 0x20u;
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x50, w114::kS4);
    ::ga2::store<float>(sp + 0x60u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x58, w114::kRa);
    Libc_memset(gptr<void>(cross), 0, 0x10u);
    Libc_memset(gptr<void>(helper), 0, 0x10u);
    Axl_QuatIdentity(gptr<float>(sp));
    normaliseAt(from.addr);
    normaliseAt(to.addr);

    float dot;
    {
        vu::Vec vf4 = vu::lqc2(from.addr);
        const vu::Vec vf5 = vu::lqc2(to.addr);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        dot = vu::lane<vu::x>(vf4);
    }
    const float one = floatFromBits(0x3F800000u), minusOne = floatFromBits(0xBF800000u);
    if (one <= dot)
        dot = one;
    else if (dot <= minusOne)
        dot = minusOne;
    const float angle = Libc_acosf_C05483(dot);
    vu::set(4, vu::lqc2(from.addr));
    const float tiny = floatFromBits(0x38D1B717u);

    if (angle <= maxAngle)
    {
        crossWith(to.addr, cross);
        float f0 = angle + one;
        f0 = f0 + f0;
        const float s = sqrtf(fabsf(f0)); // sqrt.s ("c1 0x304": fd = f12, ft = f0), FPU_SQRT_S
        if (std::fabs(s) < tiny)
        {
            // UNVERIFIED: unreachable, the angle is in [0, pi] so s is at least sqrt(2)
            at<float>(out.addr + 0x3cu) = one;
            at<float>(out.addr + 0x28u) = minusOne;
            at<float>(out.addr + 0x00u) = minusOne;
            for (uint32_t offset = 0x04u; offset <= 0x10u; offset += 4u)
                at<uint32_t>(out.addr + offset) = 0u;
            at<float>(out.addr + 0x14u) = minusOne;
            for (uint32_t offset = 0x18u; offset <= 0x24u; offset += 4u)
                at<uint32_t>(out.addr + offset) = 0u;
            for (uint32_t offset = 0x2cu; offset <= 0x38u; offset += 4u)
                at<uint32_t>(out.addr + offset) = 0u;
            return 0;
        }
        float x = at<float>(cross);
        float y = at<float>(cross + 4u);
        float z = at<float>(cross + 8u);
        x = ::ga2::fdivS(x, s);
        const float w = s * floatFromBits(0x3F000000u);
        y = ::ga2::fdivS(y, s);
        at<float>(sp + 0x0cu) = w;
        at<float>(sp + 0x00u) = x;
        z = ::ga2::fdivS(z, s);
        at<float>(sp + 0x04u) = y;
        at<float>(sp + 0x08u) = z;
        Axl_QuatToMatrix(out, gptr<float>(sp));
        return 0;
    }

    crossWith(to.addr, cross);
    if (lengthAt(cross) < tiny)
    {
        const float fy = -at<float>(from.addr + 4u);
        const float fz = -at<float>(from.addr + 8u);
        const float fx = at<float>(from.addr);
        at<float>(helper + 8u) = fx;
        at<float>(helper) = fy;
        at<float>(helper + 4u) = fz;
        vu::set(4, vu::lqc2(from.addr));
        crossWith(helper, cross);
        if (lengthAt(cross) < tiny)
        {
            t35vu::makeIdentity(out.addr);
            return 0;
        }
        vu::set(4, vu::sub<vu::XYZW>(vu::reg(4), vu::reg(0), vu::reg(0))); // the delay slot of the bc1f
    }
    normaliseAt(cross);
    Axl_AxisAngleToQuat(gptr<float>(sp), gptr<float>(cross), maxAngle);
    Axl_QuatToMatrix(out, gptr<float>(sp));
    return 1;
}
GA2_END_DISC_NS
