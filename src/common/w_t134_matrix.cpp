// Wave t134, common: two routines that read three rotation angles out of a 4x4 matrix (row vectors, the layout of the sceVu0 matrix
// helpers) and write them to a vector; the matrix is rebuilt from the angles with sceVu0RotMatrixY/X and Z and the VU0 row
// products of the original, and one more row is turned through it before the last atan2. No symbols: the names are descriptive.
// Written like C02141 (w_t117_aim.cpp): the VU0 macro sequences go through t35vu, and vf4 .. vf9 and ACC are left as the original leaves them.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "../game/w_t35_vu.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::store;

    uint64_t reg(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }
    float fl(uint32_t base, uint32_t offset) { return field<float>(gptr<void>(base), offset); }
    // sqrt.s ("c1 0xD0344": fd = f13, ft = f13), FPU_SQRT_S: the root of the magnitude
    float fsqrtS(float v) { return sqrtf(fabsf(v)); }
    void saveFrame(uint32_t sp)
    {
        store<uint64_t>(sp + 0xE0u, reg(18u));
        store<uint64_t>(sp + 0xE8u, reg(19u));
        store<uint64_t>(sp + 0xD0u, reg(16u));
        store<uint64_t>(sp + 0xD8u, reg(17u));
        store<uint64_t>(sp + 0xF0u, reg(31u));
    }
}

// orig zettai 0x0012b420, mugen-1 0x0012bc98, mugen-2 0x0012bae0, eigou-1 0x0012bdf8, eigou-2 0x0012bc98; cluster C00751
// Descriptive name: frame 0x100 (s0 +0xD0, s1 +0xD8, s2 +0xE0, s3 +0xE8, ra +0xF0). m = a0, out = a1. out[2] = -atan2(m[4], m[0]),
// out[1] = atan2(m[8], sqrt(m[0]^2 + m[4]^2)) (the squares added in that order, sqrt.s); then s1 (frame +0x10) = identity,
// s0 (+0x50) = identity turned by sceVu0RotMatrixY(out[1]), s1 = s1 * s0 (four rows); s0 (+0x90) = identity turned by
// sceVu0RotMatrixZ(out[2]), s1 = s1 * s0; the vector (m[1], m[5], m[9], m[13]) at +0 is turned through s1 (one row) and
// out[0] = -atan2(v[2], v[1]).
void Common_MatrixToAnglesYZ_C00751(gptr<float> m, gptr<float> out)
{
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t sp = frame.addr();
    saveFrame(sp);
    const uint32_t src = m.addr, dst = out.addr;
    const float f2 = fl(src, 0x00), f3 = fl(src, 0x10), f1 = fl(src, 0x20), f0 = fl(src, 0x30);
    store<float>(sp + 0x08u, f1);
    store<float>(sp + 0x0Cu, f0);
    store<float>(sp + 0x00u, f2);
    store<float>(sp + 0x04u, f3);
    float r = Libc_Atan2fWrapper_C05484(f3, f2);
    r = -r;
    float f13 = fl(sp, 0), g1 = fl(sp, 4);
    f13 = f13 * f13;
    g1 = g1 * g1;
    field<float>(gptr<void>(dst), 8) = r;
    f13 = f13 + g1;
    f13 = fsqrtS(f13);
    r = Libc_Atan2fWrapper_C05484(fl(sp, 8), f13);
    field<float>(gptr<void>(dst), 4) = r;
    const uint32_t s1 = sp + 0x10u;
    t35vu::makeIdentity(s1);
    uint32_t s0 = sp + 0x50u;
    t35vu::makeIdentity(s0);
    sceVu0RotMatrixY(gptr<float>(s0), gptr<float>(s0), fl(dst, 4));
    t35vu::multiplyRows(s0, s1, s1, 4);
    s0 = sp + 0x90u;
    t35vu::makeIdentity(s0);
    sceVu0RotMatrixZ(gptr<float>(s0), gptr<float>(s0), fl(dst, 8));
    t35vu::multiplyRows(s0, s1, s1, 4);
    const float w3 = fl(src, 0x34), w0 = fl(src, 0x04), w1 = fl(src, 0x14), w2 = fl(src, 0x24);
    store<float>(sp + 0x00u, w0);
    store<float>(sp + 0x04u, w1);
    store<float>(sp + 0x08u, w2);
    store<float>(sp + 0x0Cu, w3);
    t35vu::multiplyRows(sp, s1, sp, 1);
    r = Libc_Atan2fWrapper_C05484(fl(sp, 8), fl(sp, 4));
    field<float>(gptr<void>(dst), 0) = -r;
}

// orig zettai 0x0012b688, mugen-1 0x0012bf00, mugen-2 0x0012bd48, eigou-1 0x0012c060, eigou-2 0x0012bf00; cluster C00752
// Descriptive name: the same frame. out[2] = atan2(m[1], m[5]); out[0] = -atan2(m[9], sqrt(m[5]^2 + m[1]^2)); s1 = identity,
// s0 = identity turned by sceVu0RotMatrixX(out[0]), s1 = s1 * s0; s0 (+0x90) turned by sceVu0RotMatrixZ(out[2]), s1 = s1 * s0; the
// vector (m[0], m[4], m[8], m[12]) is turned through s1 (one row) and out[1] = atan2(v[2], v[0]).
void Common_MatrixToAnglesXZ_C00752(gptr<float> m, gptr<float> out)
{
    ::ga2::GuestFrame frame(0x100u);
    const uint32_t sp = frame.addr();
    saveFrame(sp);
    const uint32_t src = m.addr, dst = out.addr;
    const float f2 = fl(src, 0x04), f3 = fl(src, 0x14), f1 = fl(src, 0x24), f0 = fl(src, 0x34);
    store<float>(sp + 0x08u, f1);
    store<float>(sp + 0x0Cu, f0);
    store<float>(sp + 0x00u, f2);
    store<float>(sp + 0x04u, f3);
    float r = Libc_Atan2fWrapper_C05484(f2, f3);
    float f13 = fl(sp, 4), g1 = fl(sp, 0);
    f13 = f13 * f13;
    field<float>(gptr<void>(dst), 8) = r;
    g1 = g1 * g1;
    f13 = f13 + g1;
    f13 = fsqrtS(f13);
    r = Libc_Atan2fWrapper_C05484(fl(sp, 8), f13);
    r = -r;
    const uint32_t s1 = sp + 0x10u;
    t35vu::makeIdentity(s1);
    field<float>(gptr<void>(dst), 0) = r;
    uint32_t s0 = sp + 0x50u;
    t35vu::makeIdentity(s0);
    sceVu0RotMatrixX(gptr<float>(s0), gptr<float>(s0), fl(dst, 0));
    t35vu::multiplyRows(s0, s1, s1, 4);
    s0 = sp + 0x90u;
    t35vu::makeIdentity(s0);
    sceVu0RotMatrixZ(gptr<float>(s0), gptr<float>(s0), fl(dst, 8));
    t35vu::multiplyRows(s0, s1, s1, 4);
    const float w3 = fl(src, 0x30), w0 = fl(src, 0x00), w1 = fl(src, 0x10), w2 = fl(src, 0x20);
    store<float>(sp + 0x00u, w0);
    store<float>(sp + 0x04u, w1);
    store<float>(sp + 0x08u, w2);
    store<float>(sp + 0x0Cu, w3);
    t35vu::multiplyRows(sp, s1, sp, 1);
    r = Libc_Atan2fWrapper_C05484(fl(sp, 8), fl(sp, 0));
    field<float>(gptr<void>(dst), 4) = r;
}
GA2_END_DISC_NS
