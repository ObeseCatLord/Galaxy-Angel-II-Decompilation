// Axl vector and matrix-tree helpers on VU0 macro mode (N5, group D).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
using vu0::Vec;
using vu0::XYZW;
using vu0::bc;
using vu0::lqc2;
using vu0::sqc2;

// orig zettai 0x00234ae0, mugen-1 0x0024e540, mugen-2 0x00236590, eigou-1 0x0025b240, eigou-2 0x0024f5b0; cluster 4812
// Normalises a four-float vector in place by the length of all four lanes: v = v * (1 / sqrt(((x*x + y*y) + z*z) + w*w))
// (the squares by vmul, summed through a stack copy of the product as scalar adds in the order x, y, z, w; the
// root is SQRT.S, the reciprocal vdiv of vf0.w, the product vmulq). The original writes the squares to its own frame
// (sp - 0x10, a 16 byte aligned dead stack slot) and reads the lanes back: the lanes are taken directly here. Leaves vf4,
// vf5 and Q as the original does.
void Axl_NormalizeVec4InPlace(gptr<float> v)
{
    const Vec vf0 = vu0::reg(0);
    Vec vf4 = lqc2(v.addr);
    Vec vf5 = lqc2(v.addr);
    vf4 = vu0::mul<XYZW>(vf4, vf4, vf5);
    float f0 = vu0::lane<vu0::x>(vf4);
    const float f1 = vu0::lane<vu0::y>(vf4);
    const float f3 = vu0::lane<vu0::z>(vf4);
    const float f2 = vu0::lane<vu0::w>(vf4);
    f0 = f0 + f1;
    f0 = f0 + f3;
    f0 = f0 + f2;
    f0 = sqrtf(fabsf(f0)); // sqrt.s ("c1 0x4"), FPU_SQRT_S
    vf4 = lqc2(v.addr);
    vf5 = vu0::qmtc2AfterMfc1(f0, 8);
    const float q = vu0::div(vu0::lane<vu0::w>(vf0), vu0::lane<vu0::x>(vf5));
    vf4 = vu0::mulq<XYZW>(vf4, vf4, q);
    sqc2(v.addr, vf4);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::setQ(q);
}

// orig zettai 0x0023ab30, mugen-1 0x002545b0, mugen-2 0x0023c5e0, eigou-1 0x002612b0, eigou-2 0x00255620; cluster 4882
// Concatenates the matrices of a node tree: for the node and each following sibling (word +0x18), the world matrix
// (4 floats x 4 rows at +0x70) is the node's local matrix (at +0x30) applied row by row to `parent`'s matrix (each row r
// of the result = parent * r with vmulax/vmadday/vmaddaz/vmaddw), and then the node's first child (word +0x20) is handled
// with the node's world matrix as its parent. (The structure is a scene-graph node; the layout is the original's, no names
// are known for the members.) The VU0 registers are written back after each node's four rows and before its child is
// visited, so after the call they are what the last node processed in program order left (the child's, if any).
void Axl_ConcatNodeMatrices(gptr<void> node, gptr<float> parent)
{
    uint32_t s0 = node.addr;
    const uint32_t s1 = parent.addr;
    for (;;)
    {
        const uint32_t out = s0 + 0x70u;
        const uint32_t local = s0 + 0x30u;
        const Vec vf4 = lqc2(s1 + 0x00), vf5 = lqc2(s1 + 0x10), vf6 = lqc2(s1 + 0x20), vf7 = lqc2(s1 + 0x30);
        Vec acc = vu0::acc();
        Vec vf9 = vu0::reg(9);
        Vec vf8 = vu0::reg(8);
        for (uint32_t row = 0; row < 4; ++row)
        {
            vf8 = lqc2(local + 0x10u * row);
            acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
            acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
            acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
            vf9 = vu0::madd<XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
            sqc2(out + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
        const uint32_t child = ::ga2::field<uint32_t>(gptr<void>(s0), 0x20);
        if (child != 0u)
            Axl_ConcatNodeMatrices(gptr<void>(child), gptr<float>(out));
        const uint32_t next = ::ga2::field<uint32_t>(gptr<void>(s0), 0x18);
        s0 = next;
        if (next == 0u)
            break;
    }
}
GA2_END_DISC_NS
