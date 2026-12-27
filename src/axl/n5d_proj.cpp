// Axl projection and vector-record setup (N5, group D). These functions have no VU0 instruction of their own: they call the
// SDK's libvu0 natives (sceVu0UnitMatrix, Vu0_CopyVector), which leave the VU0 registers as the original callees do.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00230108, mugen-1 0x00249b68, mugen-2 0x00231bb8, eigou-1 0x00256868, eigou-2 0x0024abd8; cluster 4740
// Builds three 4x4 matrices at obj+0x00, +0x40 and +0x80 (each starts as sceVu0UnitMatrix) from nine floats p0..p8 (p8 on
// the stack) and the program's two floats ProjCenterX/ProjCenterY (zettai 0x2cf1a0/0x2cf1a4), and stores p7 and p8 into the
// two floats after them (ProjNear/ProjFar, 0x2cf1a8/0x2cf1ac). With k = p8 - p7, cx, cy the two floats: +0x00 = p1*p0, +0x14 =
// p2*p0, +0x28 = (p5-p6)/k, +0x30 = p3, +0x34 = p4, +0x38 = (p6*p8 - p5*p7)/k, +0x3c = 1.0, +0x40 = (p1*p0)/cx, +0x54 =
// (p2*p0)/cy, +0x68 = 2/k, +0x78 = (-p8 - p7)/k, +0x7c = 1.0, +0x80 = cx, +0x94 = cy, +0xa8 = (p5-p6)*0.5, +0xb0 = p3, +0xb4 =
// p4, +0xb8 = (p6+p5)*0.5, +0xbc = 1.0, +0xc0 = k/(cx+cx), +0xc4 = k/(cy+cy), +0xc8 = (p8+p7)*0.5, +0xcc = k*0.5; all other
// elements stay unit-matrix values. (Looks like a projection/view-volume setup; the program names nothing here.)
void Axl_SetupProjectionMatrices(gptr<void> obj, float p0, float p1, float p2, float p3, float p4, float p5, float p6, float p7, float p8)
{
    const float one = ::ga2::floatFromBits(0x3f800000u);
    const float half = ::ga2::floatFromBits(0x3f000000u);
    const float two = ::ga2::floatFromBits(0x40000000u);
    sceVu0UnitMatrix(gptr<float>(obj.addr));
    sceVu0UnitMatrix(gptr<float>(obj.addr + 0x40u));
    sceVu0UnitMatrix(gptr<float>(obj.addr + 0x80u));
    // names follow the original's registers: A=p0 B=p1 C=p2 D=p3 E=p4 F=p5 G=p6 H=p7 I=p8
    const float A = p0, B = p1, C = p2, D = p3, E = p4, F = p5, G = p6, H = p7, I = p8;
    float f3 = G * I;
    float f0 = F * H;
    const float f2 = I - H;
    field<float>(obj, 0x30) = D;
    float f5 = F - G;
    field<float>(obj, 0x34) = E;
    float f21 = B * A;
    field<float>(obj, 0x3c) = one;
    f3 = f3 - f0;
    float f22 = C * A;
    const float f7 = ::ga2::fdivS(f5, f2);
    float f6 = I + H;
    field<float>(obj, 0x00) = f21;
    float f20 = G + F;
    field<float>(obj, 0x14) = f22;
    const float f9 = f2 * half;
    f5 = f5 * half;
    f3 = ::ga2::fdivS(f3, f2);
    f20 = f20 * half;
    field<float>(obj, 0x28) = f7;
    f6 = f6 * half;
    float f1 = -I;
    float f4 = ::ga2::fdivS(two, f2);
    f1 = f1 - H;
    field<float>(obj, 0x38) = f3;
    f0 = at<float>(kData_ProjCenterX);
    f21 = ::ga2::fdivS(f21, f0);
    field<float>(obj, 0x40) = f21;
    f0 = at<float>(kData_ProjCenterY);
    field<float>(obj, 0x68) = f4;
    f22 = ::ga2::fdivS(f22, f0);
    field<float>(obj, 0x7c) = one;
    f1 = ::ga2::fdivS(f1, f2);
    field<float>(obj, 0x78) = f1;
    field<float>(obj, 0x54) = f22;
    f0 = at<float>(kData_ProjCenterX);
    field<float>(obj, 0x80) = f0;
    f1 = at<float>(kData_ProjCenterY);
    field<float>(obj, 0xb0) = D;
    field<float>(obj, 0xb4) = E;
    field<float>(obj, 0xb8) = f20;
    field<float>(obj, 0xa8) = f5;
    field<float>(obj, 0x94) = f1;
    field<float>(obj, 0xbc) = one;
    at<float>(kData_ProjNear) = H;
    f0 = at<float>(kData_ProjCenterX);
    at<float>(kData_ProjFar) = I;
    f0 = f0 + f0;
    f0 = ::ga2::fdivS(f2, f0);
    field<float>(obj, 0xc0) = f0;
    f1 = at<float>(kData_ProjCenterY);
    field<float>(obj, 0xcc) = f9;
    f1 = f1 + f1;
    field<float>(obj, 0xc8) = f6;
    const float f2b = ::ga2::fdivS(f2, f1);
    field<float>(obj, 0xc4) = f2b;
}

// orig zettai 0x0022ff20, mugen-1 0x00249980, mugen-2 0x002319d0, eigou-1 0x00256680, eigou-2 0x0024a9f0; cluster 4739
// Sibling of Axl_SetupProjectionMatrices (same nine float arguments p0..p8, p8 on the stack): three unit matrices at obj+0,
// +0x40, +0x80, then sceVu0ViewScreenMatrix(obj, p0..p8) (the matrix at +0 is its output), then the program's floats
// ProjCenterX/Y (cx, cy) and ProjNear/ProjFar (= p7, p8) as in C04740. With k = p8 - p7: +0x6c = 1.0, +0x7c = 0, +0x78 =
// (p8*p7*-2)/k, +0x68 = (p8+p7)/k, +0x40 = p0/cx, +0x54 = p0/cy, +0x80 = p1*cx, +0x94 = p2*cy, +0xa8 = (p5-p6)*0.5, +0xb0 = p3,
// +0xb4 = p4, +0xb8 = (p6+p5)*0.5, +0xbc = 1.0, +0xc0 = k/(cx+cx), +0xc4 = k/(cy+cy), +0xc8 = (p8+p7)*0.5, +0xcc = k*0.5.
void Axl_SetupViewScreenMatrices(gptr<void> obj, float p0, float p1, float p2, float p3, float p4, float p5, float p6, float p7, float p8)
{
    ::ga2::GuestFrame frame(0x80);
    auto *ctx = ::ga2::g_env.ctx;
    for (unsigned i = 0; i < 3; ++i)
        ::ga2::store<uint64_t>(frame.addr() + 0x10u + 8u * i, _mm_cvtsi128_si64(ctx->r[16u + i]));
    ::ga2::store<uint64_t>(frame.addr() + 0x28u, _mm_cvtsi128_si64(ctx->r[31]));
    for (unsigned i = 0; i < 9; ++i)
        ::ga2::store<float>(frame.addr() + 0x30u + 8u * i, ctx->f[20u + i]);
    const float one = ::ga2::floatFromBits(0x3f800000u);
    const float half = ::ga2::floatFromBits(0x3f000000u);
    const float negTwo = ::ga2::floatFromBits(0xc0000000u);
    sceVu0UnitMatrix(gptr<float>(obj.addr));
    sceVu0UnitMatrix(gptr<float>(obj.addr + 0x40u));
    sceVu0UnitMatrix(gptr<float>(obj.addr + 0x80u));
    ::ga2::abi::setScalarReg(ctx->r[16], obj.addr);
    ::ga2::abi::setScalarReg(ctx->r[17], obj.addr + 0x40u);
    ::ga2::abi::setScalarReg(ctx->r[18], obj.addr + 0x80u);
    ctx->f[20] = p5;
    ctx->f[21] = p0;
    ctx->f[22] = p6;
    ctx->f[23] = p1;
    ctx->f[24] = p7;
    ctx->f[25] = p8;
    ctx->f[26] = p2;
    ctx->f[27] = p3;
    ctx->f[28] = p4;
    // The ninth float is passed in the caller's stack slot.
    ::ga2::store<float>(frame.addr(), p8);
    constexpr uint32_t afterView = kAddr_Axl_SetupViewScreenMatrices + 0xa8u;
    ::ga2::abi::setScalarReg(ctx->r[31], afterView);
    sceVu0ViewScreenMatrix(gptr<float>(obj.addr), p0, p1, p2, p3, p4, p5, p6, p7, p8);
    const float A = p0, B = p1, C = p2, D = p3, E = p4, F = p5, G = p6, H = p7, I = p8;
    float f2 = I * H;
    float f1 = at<float>(kData_ProjCenterX);
    const float f3 = I - H;
    float f4 = I + H;
    f1 = ::ga2::fdivS(A, f1);
    f2 = f2 * negTwo;
    float f5 = G + F;
    const float f8 = f4 * half;
    float f20 = F - G;
    const float f6 = f3 * half;
    f2 = ::ga2::fdivS(f2, f3);
    f5 = f5 * half;
    field<float>(obj, 0x40) = f1;
    f20 = f20 * half;
    f1 = at<float>(kData_ProjCenterY);
    field<float>(obj, 0x6c) = one;
    float f21 = ::ga2::fdivS(A, f1);
    field<uint32_t>(obj, 0x7c) = 0u;
    field<float>(obj, 0x78) = f2;
    f4 = ::ga2::fdivS(f4, f3);
    field<float>(obj, 0x54) = f21;
    field<float>(obj, 0x68) = f4;
    float f0 = at<float>(kData_ProjCenterX);
    float f23 = B * f0;
    field<float>(obj, 0x80) = f23;
    f0 = at<float>(kData_ProjCenterY);
    field<float>(obj, 0xa8) = f20;
    float f26 = C * f0;
    field<float>(obj, 0xb0) = D;
    field<float>(obj, 0xb4) = E;
    field<float>(obj, 0xb8) = f5;
    field<float>(obj, 0xbc) = one;
    field<float>(obj, 0x94) = f26;
    at<float>(kData_ProjNear) = H;
    f0 = at<float>(kData_ProjCenterX);
    at<float>(kData_ProjFar) = I;
    f0 = f0 + f0;
    f0 = ::ga2::fdivS(f3, f0);
    field<float>(obj, 0xc0) = f0;
    f1 = at<float>(kData_ProjCenterY);
    field<float>(obj, 0xcc) = f6;
    f1 = f1 + f1;
    field<float>(obj, 0xc8) = f8;
    const float f3b = ::ga2::fdivS(f3, f1);
    field<float>(obj, 0xc4) = f3b;
    for (unsigned i = 0; i < 3; ++i)
        ::ga2::abi::setScalarReg(ctx->r[16u + i], ::ga2::load<uint64_t>(frame.addr() + 0x10u + 8u * i));
    ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(frame.addr() + 0x28u));
    for (unsigned i = 0; i < 9; ++i)
        ctx->f[20u + i] = ::ga2::load<float>(frame.addr() + 0x30u + 8u * i);
}

// orig zettai 0x0023c940, mugen-1 0x002563c0, mugen-2 0x0023e3f0, eigou-1 0x002630c0, eigou-2 0x00257430; cluster 4902
// Initialises a record: word +0 = 0, float +4 = 1.0, and four vectors from +0x10 (stride 0x10): (0,0,0,1) at +0x10, +0x20
// and +0x40, the constant vector kData_DefaultVecA at +0x30. The vectors are built in the original's stack frame
// (a zeroed quadword with w = 1.0 at sp+0, a copy of the constant at sp+0x10) and copied with Vu0_CopyVector.
void Axl_InitVecRecord_23c940(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30); // the original's frame size
    const gptr<float> l0 = frame.ptr<float>(0);
    const gptr<float> l1 = frame.ptr<float>(0x10);
    Libc_memset(gptr<void>(l0.addr), 0, 0x10u);
    const float one = ::ga2::floatFromBits(0x3f800000u);
    field<uint32_t>(self, 0) = 0u;
    const uint64_t a2 = at<uint64_t>(kData_DefaultVecA + 8u);
    const uint64_t v1 = at<uint64_t>(kData_DefaultVecA);
    field<float>(self, 4) = one;
    field<uint64_t>(gptr<void>(l1.addr), 0) = v1;
    field<uint64_t>(gptr<void>(l1.addr), 8) = a2;
    l0[3] = one;
    Vu0_CopyVector(gptr<float>(self.addr + 0x10u), l0);
    Vu0_CopyVector(gptr<float>(self.addr + 0x20u), l0);
    Vu0_CopyVector(gptr<float>(self.addr + 0x30u), l1);
    Vu0_CopyVector(gptr<float>(self.addr + 0x40u), l0);
}

// orig zettai 0x0023c9d0, mugen-1 0x00256450, mugen-2 0x0023e480, eigou-1 0x00263150, eigou-2 0x002574c0; cluster 4903
// Copies the constant vector kData_DefaultVecB to self+0 (through a stack copy and Vu0_CopyVector), then clears the words at
// +0x10 and +0x14.
void Axl_InitVecRecord_23c9d0(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20); // the original's frame size
    const gptr<float> l = frame.ptr<float>(0);
    const uint64_t v1 = at<uint64_t>(kData_DefaultVecB + 8u);
    const uint64_t a2 = at<uint64_t>(kData_DefaultVecB);
    field<uint64_t>(gptr<void>(l.addr), 8) = v1;
    field<uint64_t>(gptr<void>(l.addr), 0) = a2;
    Vu0_CopyVector(gptr<float>(self.addr), l);
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
}

// orig zettai 0x0023ca18, mugen-1 0x00256498, mugen-2 0x0023e4c8, eigou-1 0x00263198, eigou-2 0x00257508; cluster 4904
// As Axl_InitVecRecord_23c940 (word +0 = 0; (0,0,0,1) at +0x10 and +0x20; the constant kData_DefaultVecC at +0x30) but no
// float at +4, and the last vector is a whole unit matrix at +0x40 (sceVu0UnitMatrix, 0x40 bytes).
void Axl_InitVecRecord_23ca18(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30); // the original's frame size
    const gptr<float> l0 = frame.ptr<float>(0);
    const gptr<float> l1 = frame.ptr<float>(0x10);
    Libc_memset(gptr<void>(l0.addr), 0, 0x10u);
    field<uint32_t>(self, 0) = 0u;
    const uint64_t a2 = at<uint64_t>(kData_DefaultVecC + 8u);
    const uint64_t v1 = at<uint64_t>(kData_DefaultVecC);
    l0[3] = ::ga2::floatFromBits(0x3f800000u);
    field<uint64_t>(gptr<void>(l1.addr), 0) = v1;
    field<uint64_t>(gptr<void>(l1.addr), 8) = a2;
    Vu0_CopyVector(gptr<float>(self.addr + 0x10u), l0);
    Vu0_CopyVector(gptr<float>(self.addr + 0x20u), l0);
    Vu0_CopyVector(gptr<float>(self.addr + 0x30u), l1);
    sceVu0UnitMatrix(gptr<float>(self.addr + 0x40u));
}
GA2_END_DISC_NS
