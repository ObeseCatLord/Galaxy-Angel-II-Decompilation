// t49: a VU0 macro-mode matrix builder of the common library (the look-at variant of Vu0_BuildBasisMatrix_C00771).
#include "ga2gen.h"

#include <cstdint>
#include <cstring>

#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

// orig zettai 0x12c578, mugen-1 0x12cdf0, mugen-2 0x12cc38, eigou-1 0x12cf50, eigou-2 0x12cdf0; cluster C00770
// Builds a 4x4 matrix at out from the direction target - pos (a VU0 vector subtraction, all four lanes) and the vector at
// b: the identity first (vf4 = (0, 0, 0, 1), vf5, vf6, vf7 its mr32 rotations, stored at +0x30, +0x20, +0x10, +0), then
// the orthonormal rows through C00750 (a = the direction, kept in a 16 byte stack local), transposes the 3x3 part of the
// rows (the words +4/+0x10, +8/+0x20 and +0x18/+0x24 swap) and stores the x, y and z words of pos at +0x30, +0x34 and
// +0x38 (the w word stays 1.0). The words are copied as raw 32-bit float registers (LWC1/SWC1).
void Vu0_BuildLookAtBasisMatrix_C00770(uint64_t out, gptr<float> pos, gptr<float> target, uint64_t b)
{
    namespace vu = ::ga2::vu0;
    T37Entry g(kAddr_Vu0_BuildLookAtBasisMatrix_C00770, 0x50);
    ::ga2::GuestFrame frame(0x50u); // the original's frame; the direction is the local at sp + 0, its first copy at sp + 0x10
    const uint32_t o = static_cast<uint32_t>(out);
    const uint32_t local = frame.addr();

    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::lqc2(target.addr);
    vu::Vec vf5 = vu::lqc2(pos.addr);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(local + 0x10u, vf4);
    ::ga2::store<uint64_t>(local, ::ga2::load<uint64_t>(local + 0x10u));
    ::ga2::store<uint64_t>(local + 8u, ::ga2::load<uint64_t>(local + 0x18u));
    vf4 = vu::sub<vu::XYZW>(vf4, vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    vf5 = vu::mr32<vu::XYZW>(vf5, vf4);
    vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::sqc2(o + 0x30u, vf4);
    vu::sqc2(o + 0x20u, vf5);
    vu::sqc2(o + 0x10u, vf6);
    vu::sqc2(o, vf7);

    if (g)
    {
        g.reg(A1, sext(local));
        g.reg(A2, b);
    }
    uint64_t ep = g.begin(0x64u, kAddr_Vu0_BuildOrthonormalBasis_C00750, 0x6cu);
    Vu0_BuildOrthonormalBasis_C00750(out, gptr<float>(local), b);
    if (!g.resume(ep))
        return;

    const uint32_t f3 = field<uint32_t>(gptr<void>(o), 4);
    const uint32_t f0 = field<uint32_t>(gptr<void>(o), 0x10);
    const uint32_t f1 = field<uint32_t>(gptr<void>(o), 0x20);
    const uint32_t f4 = field<uint32_t>(gptr<void>(o), 8);
    const uint32_t f5 = field<uint32_t>(gptr<void>(o), 0x18);
    const uint32_t f2 = field<uint32_t>(gptr<void>(o), 0x24);
    field<uint32_t>(gptr<void>(o), 4) = f0;
    field<uint32_t>(gptr<void>(o), 8) = f1;
    field<uint32_t>(gptr<void>(o), 0x18) = f2;
    field<uint32_t>(gptr<void>(o), 0x10) = f3;
    field<uint32_t>(gptr<void>(o), 0x20) = f4;
    field<uint32_t>(gptr<void>(o), 0x24) = f5;
    const uint32_t px = field<uint32_t>(pos, 0);
    field<uint32_t>(gptr<void>(o), 0x30) = px;
    const uint32_t py = field<uint32_t>(pos, 4);
    field<uint32_t>(gptr<void>(o), 0x34) = py;
    const uint32_t pz = field<uint32_t>(pos, 8);
    field<uint32_t>(gptr<void>(o), 0x38) = pz;
    if (g)
    {
        auto *ctx = g.ctx();
        std::memcpy(&ctx->f[0], &pz, 4);
        std::memcpy(&ctx->f[1], &py, 4);
        std::memcpy(&ctx->f[2], &f2, 4);
        std::memcpy(&ctx->f[3], &f3, 4);
        std::memcpy(&ctx->f[4], &f4, 4);
        std::memcpy(&ctx->f[5], &f5, 4);
        g.leave(0xc0u);
    }
}
GA2_END_DISC_NS
