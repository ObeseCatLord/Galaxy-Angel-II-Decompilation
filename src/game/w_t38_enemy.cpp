// Reset of a large game object of mugen-1, eigou-1 and eigou-2 (wave t38, cluster C01917): the model list is reset, a few member
// pairs are copied, the quad-word and matrix members are cleared or set to the identity, and the two index tables of the object
// are refilled. Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's
// instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu0 = ::ga2::vu0;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using vu0::Vec;
    using vu0::XYZW;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // The identity matrix as the listing builds it in vf4 .. vf7 (vf4 = vf0 - vf0, w += vf0.w, three vmr32 rotations: rows
    // (0,0,0,1) (0,0,1,0) (0,1,0,0) (1,0,0,0)), stored with the last row at base and the first at base + 0x30; the registers keep
    // the rows.
    void storeIdentityMatrix(uint32_t base)
    {
        const Vec vf0 = vu0::reg(0);
        Vec vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
        vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
        const Vec vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
        const Vec vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
        const Vec vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::sqc2(base + 0x30u, vf4);
        vu0::sqc2(base + 0x20u, vf5);
        vu0::sqc2(base + 0x10u, vf6);
        vu0::sqc2(base, vf7);
    }

    // sqc2 $vf0: the constant vector (0, 0, 0, 1).
    void storeVf0(uint32_t address) { vu0::sqc2(address, vu0::reg(0)); }
#endif
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x0017a070, eigou-1 0x0017ddc8, eigou-2 0x0017ab90; cluster C01917
// descriptive name: resets the object. Game_ResetLodModelList_C02330 on the list at +0x6b0 (+0x790 eigou-1); copies member
// words (+0x200 to +0x204, +0x20c to +0x210, +0x218 to +0x21c, floats +0x240, +0x24c, +0x254 to +0x244, +0x250, +0x258 on
// mugen-1; +0x200 to +0x208, +0x218 to +0x21c, floats +0x24c, +0x258, +0x260 to +0x250, +0x25c, +0x264 on eigou-1) and the quad
// word at +0x190 to +0x360 (+0x380); sets +0x160 to 1, stores vf0 at the vector members, clears the word runs, sets the floats
// +0x1c0 and +0x1c4 to 1.0, stores three identity matrices (+0x780, +0x7c0, +0x800; +0x870, +0x8b0, +0x8f0 on eigou-1), sets the
// two flag words (+0x848, +0x84c; +0x938 cleared and +0x93c set on eigou-1), refills the index tables 0 and 1 with count 0x64
// (Game_FillIndexTable) and clears bit 0 of the word +0x3c.
void Game_ResetLargeObject_C01917(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    Game_ResetLodModelList_C02330(gptr<void>(self.addr + 0x790u));
    const uint32_t word200 = field<uint32_t>(self, 0x200);
    const uint32_t word218 = field<uint32_t>(self, 0x218);
    const uint32_t float24C = field<uint32_t>(self, 0x24C);
    const uint32_t float258 = field<uint32_t>(self, 0x258);
    const uint32_t float260 = field<uint32_t>(self, 0x260);
    field<uint32_t>(self, 0x208) = word200;
    field<uint32_t>(self, 0x21C) = word218;
    field<uint32_t>(self, 0x250) = float24C;
    field<uint32_t>(self, 0x25C) = float258;
    field<uint32_t>(self, 0x264) = float260;
    field<uint32_t>(self, 0x228) = 0u;
    vu0::sqc2(self.addr + 0x380u, vu0::lqc2(self.addr + 0x190u));
    field<uint32_t>(self, 0x160) = 1u;
    storeVf0(self.addr + 0x1F0u);
    storeVf0(self.addr + 0x1E0u);
    field<uint32_t>(self, 0x240) = 0u;
    field<uint32_t>(self, 0x290) = 0u;
    field<uint32_t>(self, 0x294) = 0u;
    storeVf0(self.addr + 0x2A0u);
    field<uint32_t>(self, 0x2B4) = 0u;
    field<uint32_t>(self, 0x2B8) = 0u;
    field<uint32_t>(self, 0x2BC) = 0u;
    field<uint32_t>(self, 0x2C0) = 0u;
    field<uint32_t>(self, 0x2C4) = 0u;
    field<uint32_t>(self, 0x2C8) = 0u;
    field<uint32_t>(self, 0x320) = 0u;
    field<uint32_t>(self, 0x324) = 0u;
    field<uint32_t>(self, 0x328) = 0u;
    field<uint32_t>(self, 0x32C) = 0u;
    field<uint32_t>(self, 0x330) = 0u;
    storeVf0(self.addr + 0x340u);
    field<uint32_t>(self, 0x350) = 0u;
    field<uint32_t>(self, 0x354) = 0u;
    field<uint32_t>(self, 0x358) = 1u;
    field<uint32_t>(self, 0x36C) = 0u;
    storeVf0(self.addr + 0x370u);
    field<uint32_t>(self, 0x3AC) = 1u;
    field<uint32_t>(self, 0x390) = 0u;
    field<uint32_t>(self, 0x398) = 0u;
    field<uint32_t>(self, 0x39C) = 1u;
    field<uint32_t>(self, 0x3A0) = 0u;
    field<uint32_t>(self, 0x3B0) = 0u;
    field<uint32_t>(self, 0x3F4) = 0u;
    field<uint32_t>(self, 0x3F8) = 0u;
    field<uint32_t>(self, 0x3FC) = 0u;
    // 0x65 words from +0x400 and 0x65 words from +0x590
    for (uint32_t k = 0; k < 0x65u; ++k)
    {
        field<uint32_t>(self, 0x400u + 4u * k) = 0u;
        field<uint32_t>(self, 0x590u + 4u * k) = 0u;
    }
    field<uint32_t>(self, 0x720) = 0u;
    storeVf0(self.addr + 0x730u);
    field<uint32_t>(self, 0x748) = 0u;
    field<float>(self, 0x1C4) = floatFromBits(0x3F800000u);
    field<float>(self, 0x1C0) = floatFromBits(0x3F800000u);
    field<uint32_t>(self, 0x74C) = 0u;
    field<uint32_t>(self, 0x750) = 0u;
    field<uint32_t>(self, 0x254) = 0u;
    field<uint32_t>(self, 0x1B0) = 0u;
    field<uint32_t>(self, 0x1B4) = 0u;
    field<uint32_t>(self, 0x1B8) = 0u;
    field<uint32_t>(self, 0x1BC) = 0u;
    field<uint32_t>(self, 0x1C8) = 0u;
    field<uint32_t>(self, 0x1CC) = 0u;
    field<uint32_t>(self, 0x1D0) = 0u;
    field<uint32_t>(self, 0x1D4) = 0u;
    field<uint32_t>(self, 0x740) = 0u;
    field<uint32_t>(self, 0x744) = 0u;
    storeIdentityMatrix(self.addr + 0x870u);
    storeIdentityMatrix(self.addr + 0x8B0u);
    storeIdentityMatrix(self.addr + 0x8F0u);
    field<uint32_t>(self, 0x938) = 0u;
    field<uint32_t>(self, 0x93C) = 1u;
#else
    Game_ResetLodModelList_C02330(gptr<void>(self.addr + 0x6B0u));
    const uint32_t word200 = field<uint32_t>(self, 0x200);
    const uint32_t word20C = field<uint32_t>(self, 0x20C);
    const uint32_t word218 = field<uint32_t>(self, 0x218);
    const uint32_t float240 = field<uint32_t>(self, 0x240);
    const uint32_t float24C = field<uint32_t>(self, 0x24C);
    const uint32_t float254 = field<uint32_t>(self, 0x254);
    field<uint32_t>(self, 0x204) = word200;
    field<uint32_t>(self, 0x210) = word20C;
    field<uint32_t>(self, 0x21C) = word218;
    field<uint32_t>(self, 0x244) = float240;
    field<uint32_t>(self, 0x250) = float24C;
    field<uint32_t>(self, 0x258) = float254;
    vu0::sqc2(self.addr + 0x360u, vu0::lqc2(self.addr + 0x190u));
    field<uint32_t>(self, 0x160) = 1u;
    storeVf0(self.addr + 0x1F0u);
    storeVf0(self.addr + 0x1E0u);
    field<uint32_t>(self, 0x234) = 0u;
    field<uint32_t>(self, 0x284) = 0u;
    field<uint32_t>(self, 0x288) = 0u;
    storeVf0(self.addr + 0x290u);
    field<uint32_t>(self, 0x2A4) = 0u;
    field<uint32_t>(self, 0x2A8) = 0u;
    field<uint32_t>(self, 0x2AC) = 0u;
    field<uint32_t>(self, 0x2B0) = 0u;
    field<uint32_t>(self, 0x2B4) = 0u;
    field<uint32_t>(self, 0x2B8) = 0u;
    field<uint32_t>(self, 0x30C) = 0u;
    field<uint32_t>(self, 0x310) = 0u;
    field<uint32_t>(self, 0x314) = 0u;
    field<uint32_t>(self, 0x318) = 0u;
    field<uint32_t>(self, 0x31C) = 0u;
    storeVf0(self.addr + 0x320u);
    field<uint32_t>(self, 0x330) = 0u;
    field<uint32_t>(self, 0x334) = 0u;
    field<uint32_t>(self, 0x338) = 1u;
    field<uint32_t>(self, 0x348) = 0u;
    storeVf0(self.addr + 0x350u);
    field<uint32_t>(self, 0x370) = 0u;
    field<uint32_t>(self, 0x378) = 0u;
    field<uint32_t>(self, 0x380) = 0u;
    field<uint32_t>(self, 0x38C) = 0u;
    field<uint32_t>(self, 0x3C4) = 0u;
    field<uint32_t>(self, 0x3C8) = 0u;
    field<uint32_t>(self, 0x3CC) = 0u;
    field<uint32_t>(self, 0x37C) = 1u;
    // 0x50 words from +0x3d0 and 0x50 words from +0x50c
    for (uint32_t k = 0; k < 0x50u; ++k)
    {
        field<uint32_t>(self, 0x3D0u + 4u * k) = 0u;
        field<uint32_t>(self, 0x50Cu + 4u * k) = 0u;
    }
    field<uint32_t>(self, 0x648) = 0u;
    storeVf0(self.addr + 0x650u);
    field<uint32_t>(self, 0x668) = 0u;
    field<float>(self, 0x1C4) = floatFromBits(0x3F800000u);
    field<float>(self, 0x1C0) = floatFromBits(0x3F800000u);
    field<uint32_t>(self, 0x66C) = 0u;
    field<uint32_t>(self, 0x670) = 0u;
    field<uint32_t>(self, 0x248) = 0u;
    field<uint32_t>(self, 0x1B0) = 0u;
    field<uint32_t>(self, 0x1B4) = 0u;
    field<uint32_t>(self, 0x1B8) = 0u;
    field<uint32_t>(self, 0x1BC) = 0u;
    field<uint32_t>(self, 0x1C8) = 0u;
    field<uint32_t>(self, 0x1CC) = 0u;
    field<uint32_t>(self, 0x1D0) = 0u;
    field<uint32_t>(self, 0x1D4) = 0u;
    field<uint32_t>(self, 0x660) = 0u;
    field<uint32_t>(self, 0x664) = 0u;
    storeIdentityMatrix(self.addr + 0x780u);
    storeIdentityMatrix(self.addr + 0x7C0u);
    storeIdentityMatrix(self.addr + 0x800u);
    field<uint32_t>(self, 0x84C) = 1u;
    field<uint32_t>(self, 0x848) = 1u;
#endif
    Game_FillIndexTable(self, 0, 0x64, 0u);
    Game_FillIndexTable(self, 1, 0x64, 0u);
    field<uint32_t>(self, 0x3C) = field<uint32_t>(self, 0x3C) & 0xFFFFFFFEu;
}
#endif
GA2_END_DISC_NS
