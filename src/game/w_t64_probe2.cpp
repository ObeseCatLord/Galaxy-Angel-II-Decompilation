// Wave t64, game: the search of the slot hit by a probe segment on zettai and mugen-2 (C06806), the sibling of C01652 (w_t64_probe.cpp)
// for the discs whose holder keeps its slots in a table of 0x50 words instead of byte lists. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
#include "w_t64_probe_common.h"
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    inline gptr<void> holder() { return gptr<void>(at<uint32_t>(kData_Holder_t64)); }

    // The sphere test of a slot: its range float times the word +0x7ec is the radius of the point at +0x180.
    uint32_t sphereHit(gptr<void> slot, gptr<void> probe)
    {
        const float radius = Game_GetFloatByRange168(slot) * field<float>(slot, 0x7EC);
        return Common_PointNearSegment_C00065(radius, gptr<const void>(slot.addr + 0x180u), gptr<const void>(probe.addr),
                                              gptr<const void>(probe.addr + 0x10u));
    }
}

// orig zettai 0x00162398, mugen-2 0x00163e38; cluster C06806
// descriptive name. The probe (the segment from the point at +0 to the point at +0x10, radius +0x2c) of self: the probe's word +0x20
// is cleared when the self word +0x5f0 is zero; the holder (kData_Holder_t64) mode Game_GetWord448 picks the walk of the holder's
// slot table (words at holder + 0x174, 0x50 of them): the modes 0, 1 and 3 test each slot whose word +0x364 is non-zero and that
// Game_CheckRange168Transition (the slot of self's table word 0x174 + 4 * the probe's word +0x24, the table index) accepts; mode 2
// skips the slots whose Game_RangeBaseOfWord168 is 10 and tests the selected slot (holder table word of the holder word +0x544)
// against the six planes of self +0x460 when the probe radius is set, else by the plane crossing of the vector at self +0x4b0 and the
// screen test of the matrix of Game_FieldAddr4C0 (the probe then also receives the point at +0x40 and 1.0 at +0x4c); the other
// slots get the sphere test (Common_PointNearSegment_C00065, radius = Game_GetFloatByRange168 * the word +0x7ec). Any other mode
// returns 0. A hit stores the slot word +0x168 in the probe word +0x38 and returns the slot; 0 when no slot is hit.
uint32_t Game_FindSlotHitByProbe_C06806(gptr<void> self, gptr<void> probe)
{
    ::ga2::GuestFrame frame(0xC0u);
    const gptr<void> sp(frame.addr());
    if (field<uint32_t>(self, 0x5F0) == 0u)
        field<uint32_t>(probe, 0x20) = 0u;
    const int32_t mode = static_cast<int32_t>(Game_GetWord448(holder()));
    auto hit = [&](gptr<void> slot) -> uint32_t {
        field<uint32_t>(probe, 0x38) = field<uint32_t>(slot, 0x168);
        return slot.addr;
    };

    if (mode != 2)
    {
        if (mode < 0)
            return 0u;
        if (mode > 3)
            return 0u;
        const uint32_t selfBase = self.addr + 4u;
        for (int32_t i = 0; i < 0x50; ++i)
        {
            const gptr<void> slot(field<uint32_t>(gptr<void>(holder().addr + 0x170u + 4u * static_cast<uint32_t>(i)), 4));
            if (slot.addr == 0u || field<uint32_t>(slot, 0x364) == 0u)
                continue;
            const uint32_t owner = field<uint32_t>(
                gptr<void>(selfBase + (static_cast<uint32_t>(field<int32_t>(probe, 0x24)) << 2)), 0x170);
            if (Game_CheckRange168Transition(gptr<void>(owner), i) == 0)
                continue;
            if (sphereHit(slot, probe) != 0u)
                return hit(slot);
        }
        return 0u;
    }

    // mode 2
    const gptr<void> h0 = holder();
    const uint32_t selected = field<uint32_t>(gptr<void>(h0.addr + (field<uint32_t>(h0, 0x544) << 2)), 0x174);
    field<uint32_t>(sp, 0x40) = selected;
    const float zero = floatFromBits(0u);
    for (int32_t i = 0; i < 0x50; ++i)
    {
        const gptr<void> slot(field<uint32_t>(gptr<void>(holder().addr + 0x170u + 4u * static_cast<uint32_t>(i)), 4));
        if (slot.addr == 0u || field<uint32_t>(slot, 0x364) == 0u)
            continue;
        const int32_t base = Game_RangeBaseOfWord168(slot);
        field<int32_t>(sp, 0) = base;
        if (base == 10)
            continue;
        if (field<uint32_t>(sp, 0x40) == slot.addr && Game_GetWord448(holder()) == 2u)
        {
            const float probeRadius = field<float>(probe, 0x2C);
            if (probeRadius != zero)
            {
                const uint32_t cls = Common_ClassifyAgainstSixPlanes_C00074(gptr<const void>(self.addr + 0x460u),
                                                                            gptr<const void>(probe.addr + 0x10u), probeRadius);
                if (cls - 1u < 2u)
                    return hit(slot);
            }
            else if (w64::probeCrossingHit(self, probe, sp, holder(), slot, 0x4B0, 0x38, 0x4C, 0x40))
                return slot.addr;
        }
        else if (sphereHit(slot, probe) != 0u)
            return hit(slot);
    }
    return 0u;
}
GA2_END_DISC_NS
#endif
