// Wave t103, game: the per-frame update C03866 of an object that follows the position of an RA handle node: it eases (or snaps to)
// the node's position, then offsets it by a vector rotated through three angles (VU0 macro code). Names are descriptive (no
// symbols); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using vu0::Vec;
    using vu0::XYZW;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

    inline float fbits(uint32_t b) { return ::ga2::floatFromBits(b); }
}

// orig zettai 0x001f0388, mugen-1 0x002097b0, mugen-2 0x001f1e40, eigou-1 0x00215dd8, eigou-2 0x0020a510; cluster C03866
// descriptive name: sets the angle words +0x10 / +0x14 / +0x18 to -1.1866 (0xBF97E9D7), 0 and 0 and computes
// dist = 23.0 / Axl_Cos(0x3EC4980C) (DIV.S). The node of the handle word +0x120 of self (RA handle table, created when missing;
// nothing more happens without a node) gives a position (x +0x50, y +0x54, z +0x58 of the node). The follow position at +0x110 /
// +0x114 / +0x118 of self takes x and z directly when Game_GetWord_C03876(self) is 0 or `snap` (the whole register) is not 0,
// else moves a tenth (0x3DCCCCCC) of the way, and when the squared distance of the new x/z to the node is below 1e-4
// (0x38D1B717) it snaps to it and Game_SetWord_C03875(self, 0) is called. y (+0x114) is copied for `snap`, else eased the same way
// and set to the node's y once within 0.01 (0x3C23D70A). Then the matrix at +0xD0 is the identity (VU0: vsub / vadd.w / vmr32)
// multiplied by sceVu0RotMatrixZ / X / Y with the angles +0x18, +0x10, +0x14, the vector (0, 0, -dist, 1) is transformed by it
// (vmulax / vmadday / vmaddaz / vmaddw, through a frame buffer) and its xyz are added to the floats +0x110.. and stored to +0 .. +8
// of self (w from +0x11c). The VU0 registers vf4..vf9 and ACC are left as the listing leaves them.
void Game_FollowRaHandleNode_C03866(gptr<void> self, uint64_t snap)
{
    field<uint32_t>(self, 0x14) = 0u;
    field<float>(self, 0x10) = fbits(0xBF97E9D7u);
    field<uint32_t>(self, 0x18) = 0u;
    const float cosine = Axl_Cos(fbits(0x3EC4980Cu));
    const float dist = ::ga2::fdivS(fbits(0x41B80000u), cosine);

    uint32_t table = at<uint32_t>(kData_Word_2b64c0_t103);
    if (table == 0u)
    {
        const gptr<void> block = C00059(0x144Cu);
        Common_InitRaHandleTables_C00077(block);
        table = block.addr;
        at<uint32_t>(kData_Word_2b64c0_t103) = table;
    }
    const uint32_t node = HandleTable_GetValue(gptr<void>(table), field<uint32_t>(self, 0x120));
    if (node == 0u)
        return;
    const gptr<void> pos(node + 0x50u);
    float f3;
    if (Game_GetWord_C03876(self) == 0 || snap != 0u)
    {
        field<float>(self, 0x110) = field<float>(pos, 0);
        field<float>(self, 0x118) = field<float>(pos, 8);
        f3 = field<float>(pos, 4);
    }
    else
    {
        const float tenth = fbits(0x3DCCCCCCu);
        float f1 = field<float>(self, 0x110);
        float f0 = field<float>(pos, 0) - f1;
        f0 = f0 * tenth;
        f1 = f1 + f0;
        field<float>(self, 0x110) = f1;
        float f2 = field<float>(self, 0x118);
        f0 = field<float>(pos, 8) - f2;
        f0 = f0 * tenth;
        f2 = f2 + f0;
        field<float>(self, 0x118) = f2;
        f3 = field<float>(pos, 0);
        f0 = field<float>(pos, 8);
        f1 = f3 - f1;
        f0 = f0 - f2;
        f1 = f1 * f1;
        f0 = f0 * f0;
        f1 = f1 + f0;
        if (f1 < fbits(0x38D1B717u))
        {
            field<float>(self, 0x110) = f3;
            field<float>(self, 0x118) = field<float>(pos, 8);
            Game_SetWord_C03875(self, 0u);
        }
        f3 = field<float>(pos, 4);
    }
    if (snap != 0u)
    {
        field<float>(self, 0x114) = f3;
    }
    else
    {
        float f1 = field<float>(self, 0x114);
        float f0 = f3 - f1;
        f0 = f0 * fbits(0x3DCCCCCCu);
        f1 = f1 + f0;
        field<float>(self, 0x114) = f1;
        f1 = f1 - f3;
        f1 = std::fabs(f1);
        if (f1 < fbits(0x3C23D70Au))
            field<float>(self, 0x114) = f3;
    }
    const float negDist = -dist;

    ::ga2::GuestFrame frame(0x50); // the original's frame: the vector at sp + 0, its transform at sp + 0x10
    const uint32_t sp = frame.addr();
    field<uint32_t>(gptr<void>(sp), 0) = 0u;
    field<float>(gptr<void>(sp), 0xC) = fbits(0x3F800000u);
    field<uint32_t>(gptr<void>(sp), 4) = 0u;
    field<float>(gptr<void>(sp), 8) = negDist;
    const uint32_t m = self.addr + 0xD0u;
    // identity matrix: vf4 = (0, 0, 0, 1) and its three vmr32 rotations
    Vec vf0 = vu0::reg(0);
    Vec vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    Vec vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
    Vec vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
    Vec vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    sqc2(m + 0x30u, vf4);
    sqc2(m + 0x20u, vf5);
    sqc2(m + 0x10u, vf6);
    sqc2(m, vf7);
    sceVu0RotMatrixZ(gptr<float>(m), gptr<float>(m), field<float>(self, 0x18));
    sceVu0RotMatrixX(gptr<float>(m), gptr<float>(m), field<float>(self, 0x10));
    sceVu0RotMatrixY(gptr<float>(m), gptr<float>(m), field<float>(self, 0x14));
    vf4 = lqc2(m);
    vf5 = lqc2(m + 0x10u);
    vf6 = lqc2(m + 0x20u);
    vf7 = lqc2(m + 0x30u);
    const Vec vf8 = lqc2(sp);
    Vec acc = vu0::mula<XYZW>(vu0::acc(), vf4, bc<vu0::x>(vf8));
    acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
    acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
    const Vec vf9 = vu0::madd<XYZW>(vu0::reg(9), acc, vf7, bc<vu0::w>(vf8));
    sqc2(sp + 0x10u, vf9);
    vf4 = lqc2(self.addr + 0x110u);
    vf5 = lqc2(sp + 0x10u);
    vf4 = vu0::add<vu0::XYZ>(vf4, vf4, vf5);
    sqc2(self.addr, vf4);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
    vu0::set(8, vf8);
    vu0::set(9, vf9);
    vu0::setAcc(acc);
}
GA2_END_DISC_NS
