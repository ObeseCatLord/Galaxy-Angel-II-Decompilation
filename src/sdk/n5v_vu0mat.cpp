// libvu0's matrix builders (N5): built from the libvu0 primitives of n5v_vu0.cpp, as the original calls them (its
// locals are on the guest stack, here a GuestFrame: dead stack, not compared). The VU0 register state they leave is
// that of their last primitive, which the native primitives write back. Names: the analyzer's SDK symbol database.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00249940, mugen-1 0x00263540, mugen-2 0x0024b3f0, eigou-1 0x002702b8, eigou-2 0x002645b0; cluster 5163
// The world-to-camera matrix for a camera at p looking along zd with up yd: a local matrix W = unit, W0 =
// normalize(yd x zd), W2 = normalize(zd), W1 = W2 x W0, translated by p, then out = inverse(W).
void sceVu0CameraMatrix(gptr<float> out, gptr<float> p, gptr<float> zd, gptr<float> yd)
{
    ::ga2::GuestFrame frame(0x50);
    const gptr<float> w = frame.ptr<float>(0x00);
    const gptr<float> tmp = frame.ptr<float>(0x40);
    sceVu0UnitMatrix(w);
    Vu0_OuterProduct(tmp, yd, zd);
    sceVu0Normalize(w, tmp);
    sceVu0Normalize(frame.ptr<float>(0x20), zd);
    Vu0_OuterProduct(frame.ptr<float>(0x10), frame.ptr<float>(0x20), w);
    sceVu0TransMatrix(w, w, p);
    sceVu0InversMatrix(out, w);
}

// orig zettai 0x002499f0, mugen-1 0x002635f0, mugen-2 0x0024b4a0, eigou-1 0x00270368, eigou-2 0x00264660; cluster 5164
// out = transpose of the rows normalize(-l0), normalize(-l1), normalize(-l2), (0, 0, 0, 1).
void sceVu0NormalLightMatrix(gptr<float> out, gptr<float> l0, gptr<float> l1, gptr<float> l2)
{
    ::ga2::GuestFrame frame(0x10);
    const gptr<float> tmp = frame.ptr<float>(0x00);
    const float minus1 = ::ga2::floatFromBits(0xbf800000u);
    Vu0_ScaleVector(tmp, l0, minus1);
    sceVu0Normalize(out, tmp);
    Vu0_ScaleVector(tmp, l1, minus1);
    sceVu0Normalize(gptr<float>(out.addr + 0x10u), tmp);
    Vu0_ScaleVector(tmp, l2, minus1);
    sceVu0Normalize(gptr<float>(out.addr + 0x20u), tmp);
    field<float>(out, 0x30) = 0.0f;
    field<float>(out, 0x3c) = ::ga2::floatFromBits(0x3f800000u);
    field<float>(out, 0x38) = 0.0f;
    field<float>(out, 0x34) = 0.0f;
    sceVu0TransposeMatrix(out, out);
}

// orig zettai 0x00249ab0, mugen-1 0x002636b0, mugen-2 0x0024b560, eigou-1 0x00270428, eigou-2 0x00264720; cluster 5165
// out = the rows c0, c1, c2, a (four vector copies).
void sceVu0LightColorMatrix(gptr<float> out, gptr<float> c0, gptr<float> c1, gptr<float> c2, gptr<float> a)
{
    Vu0_CopyVector(out, c0);
    Vu0_CopyVector(gptr<float>(out.addr + 0x10u), c1);
    Vu0_CopyVector(gptr<float>(out.addr + 0x20u), c2);
    Vu0_CopyVector(gptr<float>(out.addr + 0x30u), a);
}

// orig zettai 0x00249b18, mugen-1 0x00263718, mugen-2 0x0024b5c8, eigou-1 0x00270490, eigou-2 0x00264788; cluster 5166
// The view-to-screen matrix: out = unit with out00 = out11 = scrz, out22 = 0, out23 = 1, out32 = 1, out33 = 0, then
// out = S * out where S = unit with S00 = ax, S11 = ay, S22 = (farz*nearz)*(zmax-zmin)/(farz-nearz) as computed
// below, S30 = cx, S31 = cy, S32 = (-zmax*nearz + zmin*farz)/(farz-nearz). Float operations in the original's order.
void sceVu0ViewScreenMatrix(gptr<float> out, float scrz, float ax, float ay, float cx, float cy, float zmin, float zmax,
                            float nearz, float farz)
{
    float f0 = -zmin;
    float f20 = -zmax;
    f0 = f0 + zmax;
    float f21 = farz * nearz;
    f20 = f20 * nearz;
    const float f17 = zmin * farz;
    float f19 = -nearz;
    f21 = f21 * f0;
    f20 = f20 + f17;
    f19 = f19 + farz;
    f21 = ::ga2::fdivS(f21, f19);
    f20 = ::ga2::fdivS(f20, f19);
    // The original saves the incoming callee-saved registers below the
    // caller's stack and uses the first 0x40 bytes for its scale matrix.
    ::ga2::GuestFrame frame(0xa0);
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::store<uint64_t>(frame.addr() + 0x40u, _mm_cvtsi128_si64(ctx->r[16]));
    ::ga2::store<uint64_t>(frame.addr() + 0x50u, _mm_cvtsi128_si64(ctx->r[31]));
    for (unsigned i = 0; i < 7; ++i)
        ::ga2::store<float>(frame.addr() + 0x60u + i * 8u, ctx->f[20u + i]);
    ::ga2::abi::setScalarReg(ctx->r[16], out.addr);
    const gptr<float> s = frame.ptr<float>(0x00);
    sceVu0UnitMatrix(out);
    const float one = ::ga2::floatFromBits(0x3f800000u);
    field<float>(out, 0x14) = scrz;
    field<float>(out, 0x00) = scrz;
    field<uint32_t>(out, 0x28) = 0u;
    field<uint32_t>(out, 0x3c) = 0u;
    field<float>(out, 0x2c) = one;
    field<float>(out, 0x38) = one;
    sceVu0UnitMatrix(s);
    field<float>(s, 0x00) = ax;
    field<float>(s, 0x14) = ay;
    field<float>(s, 0x28) = f21;
    field<float>(s, 0x30) = cx;
    field<float>(s, 0x34) = cy;
    field<float>(s, 0x38) = f20;
    sceVu0MulMatrix(out, s, out);
    ::ga2::abi::setScalarReg(ctx->r[16], ::ga2::load<uint64_t>(frame.addr() + 0x40u));
    ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(frame.addr() + 0x50u));
    for (unsigned i = 0; i < 7; ++i)
        ctx->f[20u + i] = ::ga2::load<float>(frame.addr() + 0x60u + i * 8u);
}
GA2_END_DISC_NS
