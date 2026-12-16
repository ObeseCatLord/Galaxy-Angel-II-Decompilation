// t40: VU0 macro-mode vector routines of the common library.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t40_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

namespace
{
    namespace vu = ::ga2::vu0;
    constexpr uint32_t kFpuCondition = 0x800000u; // FCR31 bit 23, set by c.lt.s / c.le.s

    // vaddy.x / vaddz.x: x += y, then x += z (the xyz dot product after a vmul.xyz)
    vu::Vec sumXyz(vu::Vec value)
    {
        value = vu::add<vu::X>(value, value, vu::bc<vu::y>(value));
        return vu::add<vu::X>(value, value, vu::bc<vu::z>(value));
    }

    // vsqrt Q, vf5x; vaddq.x vf5, vf0, Q; vdiv Q, vf0w, vf5x; vsub.xyzw vf6, vf0, vf0; vmulq.xyz vf6, vf4, Q: the
    // sequence that normalises vf4 into vf6 (w = 0) and leaves vf5 = (|v|, ...) and Q = 1 / |v|.
    struct Normalizer
    {
        vu::Vec vf5;
        vu::Vec vf6;
    };
    Normalizer normalize(vu::Vec vf4, vu::Vec vf5, vu::Vec vf6)
    {
        const vu::Vec vf0 = vu::reg(0);
        float q = vu::sqrt(vu::lane<vu::x>(vf5));
        vf5 = vu::addq<vu::X>(vf5, vf0, q);
        q = vu::div(vu::lane<vu::w>(vf0), vu::lane<vu::x>(vf5));
        vu::setQ(q);
        vf6 = vu::sub<vu::XYZW>(vf6, vf0, vf0);
        vf6 = vu::mulq<vu::XYZ>(vf6, vf4, q);
        return {vf5, vf6};
    }
}

// orig zettai 0x103d48, mugen-1 0x103da8, mugen-2 0x103dd0, eigou-1 0x103da8, eigou-2 0x103da8; cluster C00065
// Tests whether the point is within radius of the segment from a to b (closest point of the segment, by the three cases:
// before a, beyond b, along it).
uint32_t Common_PointNearSegment_C00065(float radius, gptr<const void> point, gptr<const void> a, gptr<const void> b)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    Entry g(kAddr_Common_PointNearSegment_C00065, 0x30);
    const uint32_t frame = static_cast<uint32_t>(g.get(SP)) - 0x30u;
    float f0 = ctx->f[0], f1 = ctx->f[1], f2 = ctx->f[2], f3 = ctx->f[3];
    bool condition = (ctx->fcr31 & kFpuCondition) != 0u;
    uint32_t result = 0u;
    const uint32_t jr = 0x134u; // JR at 0x103e7c on zettai (entry + 0x134)

    vu::Vec vf4 = vu::lqc2(b.addr);
    vu::Vec vf5 = vu::lqc2(a.addr);
    vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
    const vu::Vec ab = vf4;
    vf4 = vu::lqc2(point.addr);
    vf5 = vu::lqc2(a.addr);
    vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
    const vu::Vec ap = vf4;
    vf4 = ab;
    vf5 = ap;
    vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
    ctx->r[25] = vu::qmfc2(vf4);
    f3 = vu::lane<vu::x>(vf4);
    f0 = 0.0f;
    condition = f3 < f0;
    if (condition)
    {
        // The point lies before a: distance to a.
        vf4 = ap;
        vf5 = ap;
        vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
        ctx->r[25] = vu::qmfc2(vf4);
        f1 = vu::lane<vu::x>(vf4);
        f0 = radius * radius;
        condition = f1 <= f0;
        result = condition ? 1u : 0u;
    }
    else
    {
        vf4 = ab;
        vf5 = ab;
        vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
        ctx->r[25] = vu::qmfc2(vf4);
        f1 = vu::lane<vu::x>(vf4);
        condition = f1 <= f3;
        if (condition)
        {
            // Beyond b: distance to b.
            vf4 = vu::lqc2(point.addr);
            vf5 = vu::lqc2(b.addr);
            vf4 = vu::sub<vu::XYZ>(vf4, vf4, vf5);
            const vu::Vec bp = vf4;
            vf4 = bp;
            vf5 = bp;
            vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
            ctx->r[25] = vu::qmfc2(vf4);
            f1 = vu::lane<vu::x>(vf4);
            f0 = radius * radius;
            condition = f1 <= f0;
            result = condition ? 1u : 0u;
        }
        else
        {
            // Along the segment: |ap|^2 - (ab.ap)^2 / |ab|^2 against radius^2.
            vf4 = ap;
            vf5 = ap;
            vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
            ctx->r[25] = vu::qmfc2(vf4);
            f0 = vu::lane<vu::x>(vf4);
            f1 = ::ga2::fdivS(f3, f1);
            f2 = radius * radius;
            f1 = f1 * f3;
            f0 = f0 - f1;
            condition = f0 <= f2;
            result = condition ? 1u : 0u;
        }
    }
    vu::set(4, vf4);
    vu::set(5, vf5);
    ctx->f[0] = f0;
    ctx->f[1] = f1;
    ctx->f[2] = f2;
    ctx->f[3] = f3;
    ctx->fcr31 = (ctx->fcr31 & ~kFpuCondition) | (condition ? kFpuCondition : 0u);
    g.put(V0, result);
    g.put32(V1, frame + 0x20u);
    g.leave(jr);
    return result;
}

// orig zettai 0x104950, mugen-1 0x1049b0, mugen-2 0x1049d8, eigou-1 0x1049b0, eigou-2 0x1049b0; cluster C00076
// Builds the 4x4 look-at style matrix at out (column vectors stored with stride 0x10): the normalised direction from
// eye (a1) to target (a2) is the third row, its cross product with the up vector (a3), normalised, the first row, and
// the cross of those the second; the fourth row holds the negated dot products with the eye and 0, 0, 0, 1 closes it.
void Common_LookAtMatrix_C00076(gptr<void> out, gptr<const void> eye, gptr<const void> target, gptr<const void> up)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    Entry g(kAddr_Common_LookAtMatrix_C00076, 0x30);
    const uint32_t frame = static_cast<uint32_t>(g.get(SP)) - 0x30u;
    const vu::Vec vf0 = vu::reg(0);

    // forward = normalise(target - eye)
    vu::Vec vf4 = vu::lqc2(target.addr);
    vu::Vec vf5 = vu::lqc2(eye.addr);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::Vec vf6 = vu::reg(6);
    vf5 = vu::mul<vu::XYZ>(vf5, vf4, vf4);
    vf5 = sumXyz(vf5);
    Normalizer n = normalize(vf4, vf5, vf6);
    vf5 = n.vf5;
    vf6 = n.vf6;
    const vu::Vec forward = vf6;

    // right = normalise(forward x up)
    vf4 = forward;
    vf5 = vu::lqc2(up.addr);
    vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
    vf4 = vu::opmsub(vf4, acc, vf5, vf4);
    vf5 = vu::mul<vu::XYZ>(vf5, vf4, vf4);
    vf5 = sumXyz(vf5);
    n = normalize(vf4, vf5, vf6);
    vf5 = n.vf5;
    vf6 = n.vf6;
    const vu::Vec right = vf6;

    // newUp = right x forward
    vf4 = right;
    vf5 = forward;
    acc = vu::opmula(acc, vf4, vf5);
    vf4 = vu::opmsub(vf4, acc, vf5, vf4);
    const vu::Vec newUp = vf4;

    const auto lane = [](vu::Vec v, int i) {
        float r[4];
        _mm_storeu_ps(r, v);
        return r[i];
    };
    float f0 = -lane(right, 0);
    float f1 = -lane(right, 1);
    float f2 = -lane(right, 2);
    field<float>(out, 0x00) = f0;
    field<float>(out, 0x10) = f1;
    field<float>(out, 0x20) = f2;

    vf4 = right;
    vf5 = vu::lqc2(eye.addr);
    vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
    ctx->r[25] = vu::qmfc2(vf4);
    f0 = vu::lane<vu::x>(vf4);
    f1 = lane(newUp, 0);
    f2 = lane(newUp, 1);
    float f3 = lane(newUp, 2);
    field<float>(out, 0x30) = f0;
    field<float>(out, 0x04) = f1;
    field<float>(out, 0x14) = f2;
    field<float>(out, 0x24) = f3;

    vf4 = newUp;
    vf5 = vu::lqc2(eye.addr);
    vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
    ctx->r[25] = vu::qmfc2(vf4);
    f0 = -vu::lane<vu::x>(vf4);
    f1 = lane(forward, 0);
    f2 = lane(forward, 1);
    f3 = lane(forward, 2);
    field<float>(out, 0x08) = f1;
    field<float>(out, 0x34) = f0;
    field<float>(out, 0x18) = f2;
    field<float>(out, 0x28) = f3;

    vf4 = forward;
    vf5 = vu::lqc2(eye.addr);
    vf4 = sumXyz(vu::mul<vu::XYZ>(vf4, vf4, vf5));
    ctx->r[25] = vu::qmfc2(vf4);
    f0 = -vu::lane<vu::x>(vf4);
    f1 = 1.0f; // lui at,0x3f80; mtc1 at,f1
    ::ga2::abi::setScalarReg(ctx->r[1], 0x3f800000u);
    field<uint32_t>(out, 0x0c) = 0u;
    field<float>(out, 0x3c) = f1;
    field<uint32_t>(out, 0x1c) = 0u;
    field<float>(out, 0x38) = f0;
    field<uint32_t>(out, 0x2c) = 0u;

    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::setAcc(acc);
    ctx->f[0] = f0;
    ctx->f[1] = f1;
    ctx->f[2] = f2;
    ctx->f[3] = f3;
    (void)vf0;
    g.put32(V0, frame + 0x20u);
    g.put32(V1, frame + 0x10u);
    g.leave(0x188u);
}
GA2_END_DISC_NS
