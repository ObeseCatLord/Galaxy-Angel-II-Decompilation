// Field initialisers of the 0x10c byte model object (wave t2): the object whose virtual table is CModel's (db/classes.tsv)
// gets its transform members cleared to the unit matrix at +0x90 and its flags and scale words set. Two variants: the
// complete one of zettai and mugen-2 (which also sets the virtual table pointer and clears +0 .. +0x8c) and the
// shorter one of mugen-1, eigou-1 and eigou-2 (the same stores from +0x50 on, one level of the program's pointer
// variable followed to read the word at +0x40 of the object two links away).
#include "ga2gen.h"

#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::sqc2;

    // vsub.xyzw vf4 = vf0 - vf0; vadd.w vf4 += vf0; vmr32 vf5, vf6, vf7 and the four sqc2 that write the unit matrix at
    // +0x90 (rows 3, 2, 1, 0 first to last): the code common to both variants. Leaves vf4..vf7 as the original does.
    void storeUnitMatrix(gptr<void> self)
    {
        const Vec vf0 = vu0::reg(0);
        Vec vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), vf0, vf0);
        vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
        const Vec vf5 = vu0::mr32<vu0::XYZW>(vu0::reg(5), vf4);
        const Vec vf6 = vu0::mr32<vu0::XYZW>(vu0::reg(6), vf5);
        const Vec vf7 = vu0::mr32<vu0::XYZW>(vu0::reg(7), vf6);
        sqc2(self.addr + 0x90u + 0x30u, vf4);
        sqc2(self.addr + 0x90u + 0x20u, vf5);
        sqc2(self.addr + 0x90u + 0x10u, vf6);
        sqc2(self.addr + 0x90u + 0x00u, vf7);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
    }

    // The stores both variants end with (+0xe4 .. +0xfc): flags and scales 1, the zeros, 1.0f, then the word at +0x40 of
    // the object the program's pointer variable (kData_ObjPtr_2b6640) reaches through its +4 link, stored at +0xf8.
    // The complete variant (C06689) stores +0x104 before it loads the link and +0x100 after it; the shorter one (C00395)
    // stores +0x100 first and +0x104 after the link load: `completeOrder` selects the order.
    void storeTail(gptr<void> self, int32_t completeOrder)
    {
        field<uint32_t>(self, 0xe4) = 1;
        field<uint32_t>(self, 0xd0) = 1;
        field<uint32_t>(self, 0xd8) = 1;
        field<uint32_t>(self, 0xe0) = 1;
        field<uint32_t>(self, 0xe8) = 0;
        field<uint32_t>(self, 0xec) = 0;
        field<uint32_t>(self, 0xf4) = 0x3f800000u; // 1.0f
        field<uint32_t>(self, 0xdc) = 0;
        field<uint32_t>(self, 0xd4) = 0x3f800000u; // 1.0f
        const gptr<void> p(at<uint32_t>(kData_ObjPtr_2b6640));
        field<uint32_t>(self, completeOrder != 0 ? 0x104u : 0x100u) = 0;
        const gptr<void> q(field<uint32_t>(p, 4));
        field<uint32_t>(self, completeOrder != 0 ? 0x100u : 0x104u) = 0;
        const uint32_t w = field<uint32_t>(q, 0x40);
        field<uint32_t>(self, 0x108) = 0;
        field<uint32_t>(self, 0xf8) = w;
        field<uint32_t>(self, 0xfc) = 0;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00116718, eigou-1 0x00116718, eigou-2 0x00116718; cluster C00395
// The shorter initialiser: zeroes the words at +0x50, +0x64, +0x68 and +0x70 .. +0x8c, stores the unit matrix at +0x90
// (VU0: vsub/vadd/vmr32 and four sqc2) and the tail stores (storeTail).
void Common_ResetModelFields(gptr<void> self)
{
    field<uint32_t>(self, 0x50) = 0;
    field<uint32_t>(self, 0x64) = 0;
    field<uint32_t>(self, 0x68) = 0;
    field<uint32_t>(self, 0x70) = 0;
    field<uint32_t>(self, 0x74) = 0;
    field<uint32_t>(self, 0x78) = 0;
    field<uint32_t>(self, 0x7c) = 0;
    field<uint32_t>(self, 0x80) = 0;
    field<uint32_t>(self, 0x84) = 0;
    field<uint32_t>(self, 0x88) = 0;
    field<uint32_t>(self, 0x8c) = 0;
    storeUnitMatrix(self);
    storeTail(self, 0);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001165c8, mugen-2 0x00116648; cluster C06689
// The complete initialiser: clears the words +0, +4, +8, +0xc (a 0.0f store), +0x10 .. +0x18, +0x24, +0x28, +0x2c,
// +0x34, +0x38, +0x3c, +0x44, +0x48, +0x4c, +0x50, +0x58, +0x5c, +0x60, +0x64, +0x68 and +0x70 .. +0x8c (0.0f stores) in the
// original's order, stores CModel's virtual table (kData_Vtbl_CModel, db/classes.tsv) at +0x1c, then the unit matrix at
// +0x90 and the tail stores (storeTail; +0x104 before +0x100 here).
void Common_InitModelFields(gptr<void> self)
{
    field<uint32_t>(self, 0x0) = 0;
    field<uint32_t>(self, 0x8) = 0;
    field<uint32_t>(self, 0x4) = 0;
    field<uint32_t>(self, 0x1c) = kData_Vtbl_CModel;
    field<uint32_t>(self, 0x2c) = 0;
    field<uint32_t>(self, 0x3c) = 0;
    field<uint32_t>(self, 0x4c) = 0;
    field<uint32_t>(self, 0x60) = 0;
    field<uint32_t>(self, 0xc) = 0;
    field<uint32_t>(self, 0x10) = 0;
    field<uint32_t>(self, 0x14) = 0;
    field<uint32_t>(self, 0x18) = 0;
    field<uint32_t>(self, 0x24) = 0;
    field<uint32_t>(self, 0x28) = 0;
    field<uint32_t>(self, 0x34) = 0;
    field<uint32_t>(self, 0x38) = 0;
    field<uint32_t>(self, 0x44) = 0;
    field<uint32_t>(self, 0x48) = 0;
    field<uint32_t>(self, 0x58) = 0;
    field<uint32_t>(self, 0x5c) = 0;
    field<uint32_t>(self, 0x50) = 0;
    field<uint32_t>(self, 0x64) = 0;
    field<uint32_t>(self, 0x68) = 0;
    field<uint32_t>(self, 0x70) = 0;
    field<uint32_t>(self, 0x74) = 0;
    field<uint32_t>(self, 0x78) = 0;
    field<uint32_t>(self, 0x7c) = 0;
    field<uint32_t>(self, 0x80) = 0;
    field<uint32_t>(self, 0x84) = 0;
    field<uint32_t>(self, 0x88) = 0;
    field<uint32_t>(self, 0x8c) = 0;
    storeUnitMatrix(self);
    storeTail(self, 1);
}
#endif
GA2_END_DISC_NS
