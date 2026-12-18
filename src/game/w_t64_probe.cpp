// Wave t64, game: the search of the slot hit by a probe segment (C01652; mugen-1, eigou-1, eigou-2). The probe object runs from the
// point at +0 to the point at +0x10 (+0x2c its radius); the slot list of the slot named by the probe's word +0x24 is walked and the
// first live slot whose sphere the segment touches (or, in mode 2 for the selected slot, whose point projects onto the screen) is
// returned with the probe's hit word set. Names are descriptive (no symbols); every number that differs between the discs is taken
// from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
#include "w_t64_probe_common.h"
namespace
{
    namespace vu0 = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
    using vu0::Vec;
    using vu0::XYZW;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGate = 0x764;        // self word: the probe's word +0x20 is cleared when it is zero
    constexpr uint32_t kMode = 0x4F0;        // holder word: 0, 1 and 3 walk a slot list, 2 the selected slot, else none
    constexpr uint32_t kSelected = 0x5FC;    // holder word: the table index of the selected slot
    constexpr uint32_t kStride = 100;        // bytes of a slot list record of the holder
    constexpr uint32_t kList = 0x904;        // the slot list (signed bytes ending with a negative one) in the record
    constexpr uint32_t kAlive = 0x3EC;       // slot word that must be non-zero
    constexpr uint32_t kState = 0x14;        // slot word +0x16c value that is skipped
    constexpr uint32_t kPlanes = 0x510;      // self: the six planes
    constexpr uint32_t kAxis = 0x560;        // self: the plane vector of the point test
    constexpr uint32_t kHit = 0x40;          // probe word that receives the slot's word +0x168
    constexpr uint32_t kScale = 0x964;       // slot float that scales the state float into a radius
#else
    constexpr uint32_t kGate = 0x6A0;
    constexpr uint32_t kMode = 0x450;
    constexpr uint32_t kSelected = 0x554;
    constexpr uint32_t kStride = 0x50;
    constexpr uint32_t kList = 0x804;
    constexpr uint32_t kAlive = 0x3BC;
    constexpr uint32_t kState = 0xA;
    constexpr uint32_t kPlanes = 0x470;
    constexpr uint32_t kAxis = 0x4C0;
    constexpr uint32_t kHit = 0x3C;
    constexpr uint32_t kScale = 0x85C;
#endif

    inline gptr<void> holder() { return gptr<void>(at<uint32_t>(kData_Holder_t64)); }

    // The radius the listing builds for a slot: its state float times its scale word; on eigou-1 the owner's slot a1 (state word
    // +0x170 equal to 7) adds its own product when the probe's word +0x34 is set.
    float slotRadius(gptr<void> slot, [[maybe_unused]] gptr<void> owner, [[maybe_unused]] gptr<void> probe)
    {
        float radius = Game_GetFloatByState16C(slot) * field<float>(slot, kScale);
#if GA2_DISC_IS(EIGOU_1)
        if (field<uint32_t>(owner, 0x170) == 7u && field<uint32_t>(probe, 0x34) != 0u)
        {
            const float second = Game_GetFloatByState16C(owner);
            radius = radius + second * field<float>(owner, kScale);
        }
#endif
        return radius;
    }
}

// orig mugen-1 0x0016c338, eigou-1 0x0016ee88, eigou-2 0x0016ce58; cluster C01652
// descriptive name. The probe (the segment from the point at +0 to the point at +0x10, radius +0x2c) of self: the probe's word +0x20
// is cleared when the self word +0x6a0 (+0x764 on eigou-1) is zero; the holder (kData_Holder_t64) word +0x450 (+0x4f0) picks the
// mode: 0, 1 and 3 walk the slot list of the record the owner slot (self table word of the probe's word +0x24) names, 2 walks the list
// of the record with the selected slot (holder word +0x554, +0x5fc) in mind, any other mode returns 0. A slot is skipped when it is
// missing, its word +0x3bc (+0x3ec) is zero or its word +0x16c equals 0xa (0x14). A slot is hit when the segment passes within its
// radius (Common_PointNearSegment_C00065); in mode 2 the selected slot is instead tested against the six planes of self (+0x470,
// +0x510) when the probe radius is set, else the plane of self +0x4c0 (+0x560) is crossed by the segment and the crossing point,
// projected by the matrix of Game_FieldAddr4C0 of the holder, must fall on the 640 x 480 screen (the probe then also receives the
// point at +0x50 and 1.0 at +0x5c). A hit stores the slot word +0x168 in the probe word +0x3c (+0x40) and returns the slot; 0 when
// the list ends (a negative byte) without a hit.
uint32_t Game_FindSlotHitByProbe_C01652(gptr<void> self, gptr<void> probe)
{
    ::ga2::GuestFrame frame(0xC0u);
    const gptr<void> sp(frame.addr());
    const int32_t probeIndex = field<int32_t>(probe, 0x24);
    const uint32_t gate = field<uint32_t>(self, kGate);
    const gptr<void> owner(field<uint32_t>(gptr<void>(self.addr + (static_cast<uint32_t>(probeIndex) << 2)), 0x178));
    if (gate == 0u)
        field<uint32_t>(probe, 0x20) = 0u;
    const int32_t mode = field<int32_t>(holder(), kMode);

    auto hit = [&](gptr<void> slot) -> uint32_t {
        field<uint32_t>(probe, kHit) = field<uint32_t>(slot, 0x168);
        return slot.addr;
    };
    // The next list entry is a slot when its table word is set, it is alive and not in the skipped state.
    auto slotOf = [&](uint32_t listAddr, bool &skip) -> gptr<void> {
        const uint32_t index = static_cast<uint32_t>(field<int8_t>(gptr<void>(listAddr), 0)) << 2;
        const gptr<void> slot(field<uint32_t>(gptr<void>(holder().addr + index), 0x178));
        skip = slot.addr == 0u || field<uint32_t>(slot, kAlive) == 0u || field<uint32_t>(slot, 0x16C) == kState;
        return slot;
    };

    if (mode != 2)
    {
        if (mode < 0)
            return 0u;
        if (mode > 3)
            return 0u;
        const uint32_t record = static_cast<uint32_t>(field<int32_t>(owner, 0x174)) * kStride;
        uint32_t list = holder().addr + record + kList;
        while (field<int8_t>(gptr<void>(list), 0) >= 0)
        {
            bool skip = false;
            const gptr<void> slot = slotOf(list, skip);
            if (!skip)
            {
                const float radius = slotRadius(slot, owner, probe);
                if (Common_PointNearSegment_C00065(radius, gptr<const void>(slot.addr + 0x190u), gptr<const void>(probe.addr),
                                                   gptr<const void>(probe.addr + 0x10u)) != 0u)
                    return hit(slot);
            }
            list += 1u;
        }
        return 0u;
    }

    // mode 2
    const uint32_t record = static_cast<uint32_t>(field<int32_t>(owner, 0x174)) * kStride;
    const gptr<void> h0 = holder();
    const uint32_t selectedIndex = field<uint32_t>(h0, kSelected);
    const uint32_t selected = field<uint32_t>(gptr<void>(h0.addr + (selectedIndex << 2)), 0x178);
    field<uint32_t>(sp, 0x40) = selected;
    uint32_t list = h0.addr + record + kList;
    const float zero = floatFromBits(0u);
    const float one = floatFromBits(0x3F800000u);
    auto crossingHit = [&](gptr<void> slot) -> bool {
        return w64::probeCrossingHit(self, probe, sp, holder(), slot, kAxis, kHit, 0x5C, 0x50);
    };
    while (field<int8_t>(gptr<void>(list), 0) >= 0)
    {
        bool skip = false;
        const gptr<void> slot = slotOf(list, skip);
        if (!skip)
        {
            field<uint32_t>(sp, 0) = field<uint32_t>(slot, 0x16C);
            if (field<uint32_t>(sp, 0x40) == slot.addr && field<int32_t>(holder(), kMode) == 2)
            {
                const float probeRadius = field<float>(probe, 0x2C);
                if (probeRadius != zero)
                {
                    const uint32_t cls = Common_ClassifyAgainstSixPlanes_C00074(gptr<const void>(self.addr + kPlanes),
                                                                                gptr<const void>(probe.addr + 0x10u), probeRadius);
                    if (cls - 1u < 2u)
                        return hit(slot);
                }
                else if (crossingHit(slot))
                    return slot.addr;
            }
            else
            {
                const float radius = slotRadius(slot, owner, probe);
                if (Common_PointNearSegment_C00065(radius, gptr<const void>(slot.addr + 0x190u), gptr<const void>(probe.addr),
                                                   gptr<const void>(probe.addr + 0x10u)) != 0u)
                    return hit(slot);
            }
        }
        list += 1u;
    }
    return 0u;
}
GA2_END_DISC_NS
#endif
