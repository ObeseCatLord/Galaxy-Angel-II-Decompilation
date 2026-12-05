// Two matrix helpers of the game proper on VU0 macro mode (wave t1). Offsets and the second half of the code differ between
// the families (zettai and mugen-2 against mugen-1, eigou-1 and eigou-2), as the instruction listings show.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
using ::ga2::gptr;
using vu0::Vec;
using vu0::XYZW;
using vu0::bc;

namespace
{
    using ::ga2::field;

    // vf = vf0 - vf0 (all lanes), w += vf0.w, then the three vmr32 rotations: vf4..vf7 = the rows (0,0,0,1) (0,0,1,0)
    // (0,1,0,0) (1,0,0,0) of the identity as the original builds them.
    inline void identityRegs(Vec &vf4, Vec &vf5, Vec &vf6, Vec &vf7)
    {
        const Vec vf0 = vu0::reg(0);
        vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
        vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
        vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
        vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
        vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
    }
}

// orig zettai 0x00190480, mugen-1 0x0019db18, mugen-2 0x00191f20, eigou-1 0x001a2fb8, eigou-2 0x0019e6a0; cluster 2346
// out = a point from the object (the vector at +0x40) plus a translation of the record the word at +0x58 names; out.w = 1.0.
// zettai and mugen-2: out.xyz = (+0x40) + (record + 0x180).xyz. Other discs: first out = (+0x40) times the matrix at record + 0x780
// (+0x870 on eigou-1), as vmulax/vmadday/vmaddaz/vmaddw; then out.xyz = (record + 0x190).xyz + out.xyz.
void Game_ComputeWorldPoint(gptr<void> self, gptr<void> out)
{
    const uint32_t a1 = out.addr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t v0 = field<uint32_t>(self, 0x58) + 0x180u;
    const uint32_t a0 = self.addr + 0x40u;
    Vec vf4 = vu0::lqc2(v0);
    const Vec vf5 = vu0::lqc2(a0);
    vf4 = vu0::add<vu0::XYZ>(vf4, vf4, vf5);
    vu0::sqc2(a1, vf4);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMatrix = 0x870;
#else
    constexpr uint32_t kMatrix = 0x780;
#endif
    const uint32_t m = field<uint32_t>(self, 0x58) + kMatrix;
    const uint32_t a2 = self.addr + 0x40u;
    Vec vf4 = vu0::lqc2(m);
    const Vec vf5a = vu0::lqc2(m + 0x10u);
    const Vec vf6 = vu0::lqc2(m + 0x20u);
    const Vec vf7 = vu0::lqc2(m + 0x30u);
    const Vec vf8 = vu0::lqc2(a2);
    Vec acc = vu0::acc();
    acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
    acc = vu0::madda<XYZW>(acc, vf5a, bc<vu0::y>(vf8));
    acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
    const Vec vf9 = vu0::madd<XYZW>(vu0::reg(9), acc, vf7, bc<vu0::w>(vf8));
    vu0::sqc2(a1, vf9);
    const uint32_t t = field<uint32_t>(self, 0x58) + 0x190u;
    vf4 = vu0::lqc2(t);
    const Vec vf5 = vu0::lqc2(a1);
    vf4 = vu0::add<vu0::XYZ>(vf4, vf4, vf5);
    vu0::sqc2(a1, vf4);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
#endif
    ::ga2::store<uint32_t>(a1 + 0xCu, ::ga2::bitsOfFloat(1.0f)); // swc1: not masked, any address
}

// orig zettai 0x0016ef20, mugen-1 0x00179840, mugen-2 0x001709c0, eigou-1 0x0017d508, eigou-2 0x0017a360; cluster 1907
// Does nothing when either of two lock words (+0x234 and +0x238; +0x244 and +0x264 on mugen-1, eigou-1, eigou-2) is non-zero.
// Otherwise copies the 4x4 matrix src into the object (+0x1a0; +0x1b0 on the other discs), stores value at +0x214 (+0x224),
// and keeps the translation row's xyz aside (+0x1e0 .. +0x1e8; +0x1f0 .. on the other discs). With a parent object (word at
// +0x198; +0x19c) it then multiplies the matrix by the parent's matrix (+0x710; +0x780, +0x870 on eigou-1), computed as the
// identity times the parent's rows (vmulax/vmadday/vmaddaz/vmaddw), and puts the saved translation back.
void Game_SetMatrixWithParent(gptr<void> self, gptr<void> src, float value)
{
    const uint32_t a0 = self.addr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLockA = 0x234, kLockB = 0x238, kMat = 0x1A0, kValue = 0x214, kParent = 0x198, kParentMat = 0x710;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLockA = 0x244, kLockB = 0x264, kMat = 0x1B0, kValue = 0x224, kParent = 0x19C, kParentMat = 0x870;
#else
    constexpr uint32_t kLockA = 0x244, kLockB = 0x264, kMat = 0x1B0, kValue = 0x224, kParent = 0x19C, kParentMat = 0x780;
#endif
    if (field<uint32_t>(self, kLockA) != 0)
        return;
    if (field<uint32_t>(self, kLockB) != 0)
        return;
    const uint32_t v1 = a0 + kMat;
    const __m128i t0 = ::ga2::load128(src.addr);
    const __m128i t1 = ::ga2::load128(src.addr + 0x10u);
    const __m128i t2 = ::ga2::load128(src.addr + 0x20u);
    const __m128i t3 = ::ga2::load128(src.addr + 0x30u);
    ::ga2::store128(v1, t0);
    ::ga2::store128(v1 + 0x10u, t1);
    ::ga2::store128(v1 + 0x20u, t2);
    ::ga2::store128(v1 + 0x30u, t3);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t w0 = field<uint32_t>(self, 0x1D0);
    const uint32_t w1 = field<uint32_t>(self, 0x1D4);
    const uint32_t w2 = field<uint32_t>(self, 0x1D8);
    const uint32_t w3 = field<uint32_t>(self, 0x1DC);
    const uint32_t parent = field<uint32_t>(self, kParent);
    field<float>(self, kValue) = value;
    field<uint32_t>(self, 0x1E0) = w0;
    field<uint32_t>(self, 0x1E4) = w1;
    field<uint32_t>(self, 0x1E8) = w2;
    field<uint32_t>(self, 0x1EC) = w3;
    if (parent == 0)
        return;
#else
    field<float>(self, kValue) = value;
    const uint32_t a1 = a0 + 0x1F0u;
    const uint32_t a2 = a0 + 0x1E0u;
    ::ga2::store128(a1, ::ga2::load128(a2));
    if (field<uint32_t>(self, kParent) == 0)
        return;
#endif
    Vec vf4, vf5, vf6, vf7;
    identityRegs(vf4, vf5, vf6, vf7);
    vu0::sqc2(v1 + 0x30u, vf4);
    vu0::sqc2(v1 + 0x20u, vf5);
    vu0::sqc2(v1 + 0x10u, vf6);
    vu0::sqc2(v1, vf7);
    const uint32_t v0 = field<uint32_t>(self, kParent) + kParentMat;
    vf4 = vu0::lqc2(v1);
    vf5 = vu0::lqc2(v1 + 0x10u);
    vf6 = vu0::lqc2(v1 + 0x20u);
    vf7 = vu0::lqc2(v1 + 0x30u);
    Vec vf8 = vu0::reg(8);
    Vec vf9 = vu0::reg(9);
    Vec acc = vu0::acc();
    for (uint32_t row = 0; row < 4u; ++row)
    {
        vf8 = vu0::lqc2(v0 + row * 0x10u);
        acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
        acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
        acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
        vf9 = vu0::madd<XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
        vu0::sqc2(v1 + row * 0x10u, vf9);
    }
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t r0 = field<uint32_t>(self, 0x1E0);
    const uint32_t r1 = field<uint32_t>(self, 0x1E4);
    const uint32_t r2 = field<uint32_t>(self, 0x1E8);
    field<uint32_t>(self, 0x1D0) = r0;
    field<uint32_t>(self, 0x1D8) = r2;
    field<uint32_t>(self, 0x1D4) = r1;
#else
    field<uint32_t>(self, 0x1E0) = field<uint32_t>(self, 0x1F0);
    const uint32_t r1 = field<uint32_t>(self, 0x1F4);
    const uint32_t r2 = field<uint32_t>(self, 0x1F8);
    field<uint32_t>(self, 0x1E4) = r1;
    field<uint32_t>(self, 0x1E8) = r2;
#endif
}
GA2_END_DISC_NS
