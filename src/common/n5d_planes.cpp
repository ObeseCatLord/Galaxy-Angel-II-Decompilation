// Common functions using VU0 macro mode (N5, group D): a six-plane test and the sound-source velocity update, and the
// view-parameter setup pair (C00445 builds a unit matrix with the VU0 registers, C00449 is its scalar helper).
#include "ga2gen.h"

#include "ga2/data_addr_n5_d.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"

#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
using vu0::Vec;
using vu0::X;
using vu0::XYZW;
using vu0::bc;
using vu0::lqc2;
using vu0::sqc2;

namespace
{
    inline float fbits(uint32_t b) { return ::ga2::floatFromBits(b); }

    // The original's unsigned 32-bit word to float: a word with the top bit set is halved (the low bit kept: (v >> 1) | (v & 1)),
    // converted as a signed integer and doubled (add.s f, f, f); other words convert directly.
    inline float u32ToFloat(uint32_t v)
    {
        if (static_cast<int32_t>(v) < 0)
        {
            const uint32_t h = (v & 1u) | (v >> 1);
            const float f = static_cast<float>(static_cast<int32_t>(h));
            return f + f;
        }
        return static_cast<float>(static_cast<int32_t>(v));
    }
} // namespace

// orig zettai 0x00104728, mugen-1 0x00104788, mugen-2 0x001047b0, eigou-1 0x00104788, eigou-2 0x00104788; cluster 72
// Tests six four-float vectors (planes: p0 at `planes`, stride 0x10) against `vec`: returns 0 as soon as the dot product of
// all four lanes of vec with a plane (x, then + y, + z, + w in VU0 order) is greater than `limit` (f12, ordered compare), 1 when
// none of the six is. The original stops at the first plane that fails, so vf4/vf5 hold that plane's values afterwards.
int32_t Common_TestSixPlanes(gptr<float> planes, gptr<float> vec, float limit)
{
    uint32_t a0 = planes.addr;
    Vec vf4, vf5;
    int32_t v0 = 0;
    int32_t a2 = 0;
    for (;;)
    {
        vf4 = lqc2(vec.addr);
        vf5 = lqc2(a0);
        vf4 = vu0::mul<XYZW>(vf4, vf4, vf5);
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::y>(vf4));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::z>(vf4));
        vf4 = vu0::add<X>(vf4, vf4, bc<vu0::w>(vf4));
        const float f0 = vu0::lane<vu0::x>(vf4);
        v0 = 0;
        a2 = a2 + 1;
        a0 += 0x10u;
        if (limit < f0)
            break;
        v0 = 1;
        if (!(a2 < 6))
            break;
    }
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    return v0;
}

// orig zettai 0x0012fb78, mugen-1 0x001303f0, mugen-2 0x00130238, eigou-1 0x00130550, eigou-2 0x001303f0; cluster 846
// vtable slot 4 of CSpaceSoundSourceControlKeepBase (RTTI, db/vtables.tsv). When the word +0x24 is zero: the quadword the
// pointer at +0x10 points to is copied to +0x40, minus the quadword at +0x30 (vsub on all lanes); the four lanes of the
// result are multiplied by 1/dt (the float argument, the reciprocal by div.s) and stored back (the original reads and writes
// them as scalars: x, w, y, z), and the +0x10 pointer's quadword is copied to +0x30. So +0x40 = (current - previous) / dt
// and +0x30 = current (inferred; the offsets are the original's, the member names are not known). Leaves vf4/vf5; with a
// non-zero +0x24 it does nothing.
void CSpaceSoundSourceControlKeepBase_vfn_4(gptr<void> self, float dt)
{
    if (field<int32_t>(self, 0x24) != 0)
        return;
    const uint32_t a1 = self.addr + 0x40u;
    const uint32_t v1 = self.addr + 0x30u;
    ::ga2::store128(a1, ::ga2::load128(field<uint32_t>(self, 0x10)));
    Vec vf4 = lqc2(a1);
    const Vec vf5 = lqc2(v1);
    vf4 = vu0::sub<XYZW>(vf4, vf4, vf5);
    sqc2(a1, vf4);
    const float one = fbits(0x3f800000u);
    float f4 = field<float>(gptr<void>(a1), 0);
    const float f1 = ::ga2::fdivS(one, dt);
    float f2 = field<float>(gptr<void>(a1), 4);
    float f3 = field<float>(gptr<void>(a1), 8);
    float f0 = field<float>(gptr<void>(a1), 0xc);
    f4 = f4 * f1;
    f0 = f0 * f1;
    f2 = f2 * f1;
    f3 = f3 * f1;
    field<float>(gptr<void>(a1), 0) = f4;
    field<float>(gptr<void>(a1), 0xc) = f0;
    field<float>(gptr<void>(a1), 4) = f2;
    field<float>(gptr<void>(a1), 8) = f3;
    ::ga2::store128(v1, ::ga2::load128(field<uint32_t>(self, 0x10)));
    vu0::set(4, vf4);
    vu0::set(5, vf5);
}

// orig zettai 0x00118b58, mugen-1 0x00118cb0, mugen-2 0x00118bd8, eigou-1 0x00118cb0, eigou-2 0x00118cb0; cluster 445
// Initialises a view-parameter object: constants into +4 (-2.0), +8 (-20.0), +0xa0 (1.0472, 60 degrees in radians), +0xa4 and
// +0xac (1.0), +0xa8 (16777214.0), +0xb0 (100000.0), +0xb4 and +0xb8 (2048.0), the address kData_Block_2d3f98 at +0xc8 and zero
// words at +0, +0xc, +0x10, +0x14, +0x18, +0x1c; then from the state block member (Axl_GetStateMember): +0xc0 =
// (1 / float[+0x30]) * (u32[+8] / u32[+0x18]) and +0xc4 = 1.0 * (u32[+0xc] / u32[+0x1c]) (unsigned words converted to float
// by the original's open-coded rule), calls Common_UpdateFocalScale on the object and sets the four rows at +0x20 to the
// unit matrix with the VU0 registers (vf4..vf7, stored row 3 first as sceVu0UnitMatrix does).
void Common_InitViewParams(gptr<void> self)
{
    const float f5 = fbits(0x45000000u);
    const float f20 = fbits(0x3f800000u);
    field<float>(self, 0x08) = fbits(0xc1a00000u);
    field<uint32_t>(self, 0xc8) = kData_Block_2d3f98;
    field<float>(self, 0x04) = fbits(0xc0000000u);
    field<float>(self, 0xa0) = fbits(0x3f860a91u);
    field<float>(self, 0xa8) = fbits(0x4b7ffffeu);
    field<float>(self, 0xb0) = fbits(0x47c35000u);
    field<float>(self, 0xb8) = f5;
    field<uint32_t>(self, 0x00) = 0u;
    field<uint32_t>(self, 0x0c) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x1c) = 0u;
    field<float>(self, 0xa4) = f20;
    field<float>(self, 0xac) = f20;
    field<float>(self, 0xb4) = f5;
    const gptr<void> st = Axl_GetStateMember();
    float f0 = field<float>(st, 0x30);
    const uint32_t w8 = field<uint32_t>(st, 0x08);
    f0 = ::ga2::fdivS(f20, f0);
    field<float>(self, 0xc4) = f20;
    field<float>(self, 0xc0) = f0;
    f0 = u32ToFloat(w8);
    const uint32_t w18 = field<uint32_t>(st, 0x18);
    float f1 = u32ToFloat(w18);
    f1 = ::ga2::fdivS(f0, f1);
    f0 = field<float>(self, 0xc0);
    const uint32_t wc = field<uint32_t>(st, 0x0c);
    f0 = f0 * f1;
    field<float>(self, 0xc0) = f0;
    f0 = u32ToFloat(wc);
    const uint32_t w1c = field<uint32_t>(st, 0x1c);
    f1 = u32ToFloat(w1c);
    f1 = ::ga2::fdivS(f0, f1);
    f0 = field<float>(self, 0xc4);
    f0 = f0 * f1;
    field<float>(self, 0xc4) = f0;
    Common_UpdateFocalScale(self);
    const uint32_t v1 = self.addr + 0x20u;
    const Vec vf0 = vu0::reg(0);
    Vec vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    const Vec vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
    const Vec vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
    const Vec vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
    sqc2(v1 + 0x30u, vf4);
    sqc2(v1 + 0x20u, vf5);
    sqc2(v1 + 0x10u, vf6);
    sqc2(v1 + 0x00u, vf7);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
}

// orig zettai 0x00118de0, mugen-1 0x00118f38, mugen-2 0x00118e60, eigou-1 0x00118f38, eigou-2 0x00118f38; cluster 449
// +0xbc = (u32[state member +0x1c] * 0.5) / tanf(float[+0xa0] * 0.5): a focal length in pixels from the field of view at
// +0xa0 (60 degrees by default) and the state block's word at +0x1c (the unsigned word converted by the original's
// open-coded rule).
void Common_UpdateFocalScale(gptr<void> self)
{
    const gptr<void> st = Axl_GetStateMember();
    float f0 = field<float>(self, 0xa0);
    const float half = fbits(0x3f000000u);
    const float f2 = Libc_tanf(f0 * half);
    const uint32_t v1 = field<uint32_t>(st, 0x1c);
    const float f1 = u32ToFloat(v1);
    f0 = f1 * half;
    f0 = ::ga2::fdivS(f0, f2);
    field<float>(self, 0xbc) = f0;
}
GA2_END_DISC_NS
