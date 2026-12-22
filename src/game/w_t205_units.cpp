// t205: the old unit crest and the trick flyer constructors.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00181990, eigou-1 0x001858a0, eigou-2 0x001824b0; cluster C02006
// CUnitOldCrest constructor: the base constructor, then the three class tables and the object's limit word.
// Frame 0x10: s0 +0, ra +8.
void CUnitOldCrest_CUnitOldCrest(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffset = 0xb80u, kValue = 0x41u;
#else
    constexpr uint32_t kOffset = 0xa80u, kValue = 0x37u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    CUnitCrest_CUnitCrest(self);
    store<uint32_t>(self.addr + 0x24u, kData_Vtbl_OldCrestB_t205);
    store<uint32_t>(self.addr + 0x8u, kData_Vtbl_OldCrest_t205);
    store<uint32_t>(self.addr + kOffset, kValue);
    store<uint32_t>(self.addr + 0x2cu, kData_Vtbl_OldCrestC_t205);
}
#endif

// orig zettai 0x00176e00, mugen-1 0x001819e0, mugen-2 0x001788a0, eigou-1 0x001858f0, eigou-2 0x00182500; cluster C02007
// CUnitOldCrest destructor slot: restores the class tables, runs the base slot with flags 0 and releases the object
// when bit 0 of `flags` is set (tail call). Frame 0x20: s0 +0, s1 +8, ra +0x10.
void CUnitOldCrest_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        store<uint32_t>(self.addr + 0x8u, kData_Vtbl_OldCrest_t205);
        store<uint32_t>(self.addr + 0x24u, kData_Vtbl_OldCrestB_t205);
        store<uint32_t>(self.addr + 0x2cu, kData_Vtbl_OldCrestC_t205);
        CUnitCrest_vfn_1(self, 0u);
        if ((flags & 1u) == 0u)
            return;
    }
    (void)C00060(self);
}

// orig zettai 0x00177530, mugen-1 0x001821d8, mugen-2 0x00178fd0, eigou-1 0x001860f8, eigou-2 0x00182cf8; cluster C02013
// COCTrickFlyer constructor: a task of group 0x81 that follows `target` with the holder's record of the current index,
// an identity matrix at +0x70, the vector (0, 0, 0, 1) at +0xD0 and the low bit of `reverse` (as 0/1) at +0x48.
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, s4 +0x20, ra +0x28.
void COCTrickFlyer_COCTrickFlyer(gptr<void> self, uint32_t second, gptr<void> target, uint32_t first, uint64_t reverse)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    (void)Common_ConstructTaskBase_C00086(self, 0x81u, 0u);
    const uint32_t object = self.addr, other = target.addr;
    store<uint32_t>(object + 0x60u, 0u);
    store<uint32_t>(object + 0x4cu, first);
    store<uint32_t>(object + 0x8u, kData_Vtbl_Flyer_t205);
    store<uint32_t>(other + 0xd0u, 0u);
    store<uint32_t>(object + 0x24u, kData_Vtbl_FlyerB_t205);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_FlyerC_t205);
    store<uint32_t>(object + 0x54u, second);
    store<uint32_t>(object + 0x58u, other);
    store<uint32_t>(object + 0x5cu, 0u);
    store<uint32_t>(object + 0x64u, 0u);
    store<uint32_t>(other + 0xdcu, 1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t index = load<uint32_t>(kData_Word_FlyerIndex_t205);
    const uint32_t holder = load<uint32_t>(kData_Ptr_Holder_t205);
    store<uint32_t>(object + 0xf4u, 0x3f800000u);
    const uint32_t base = load<uint32_t>(holder + 0x800u);
    const uint32_t record = base + index * 0x7cu;
    store<uint32_t>(object + 0x50u, 0u);
    store<uint32_t>(object + 0xfcu, 0u);
    store<uint32_t>(object + 0x60u, record);
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTable = 0xea4u;
#else
    constexpr uint32_t kTable = 0xcb8u;
#endif
    const uint32_t holder = load<uint32_t>(kData_Ptr_Holder_t205);
    const uint32_t index = load<uint32_t>(kData_Word_FlyerIndex_t205);
    const uint32_t base = load<uint32_t>(holder + kTable);
    store<uint32_t>(object + 0xf4u, 0x3f800000u);
    store<uint32_t>(object + 0x50u, 0u);
    store<uint32_t>(object + 0x60u, base + (index << 7));
    store<uint32_t>(object + 0xfcu, 0u);
#endif
    store<uint32_t>(object + 0xf8u, 0u);
    store<uint32_t>(object + 0x100u, 0u);
    store<uint32_t>(object + 0xf0u, 0u);
    store<uint32_t>(object + 0x104u, 0u);
    if (reverse != 0u)
        store<uint32_t>(object + 0x50u, 1u);
    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::sqc2(object + 0xa0u, vf4);
    vu::sqc2(object + 0x90u, vf5);
    vu::sqc2(object + 0x80u, vf6);
    vu::sqc2(object + 0x70u, vf7);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::sqc2(object + 0xd0u, vf0);
    store<uint32_t>(object + 0x48u, load<uint32_t>(object + 0x50u) & 1u);
}
GA2_END_DISC_NS
