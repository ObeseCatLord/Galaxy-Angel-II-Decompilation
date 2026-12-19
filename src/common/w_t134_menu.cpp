// Wave t134, common: C00374, the per-frame step of a selection list object (a list of entry objects at +4 .. +8, the current index at
// +0x10, an active word at +0x14, a close request at +0x1C, parent/child links at +0x34/+0x38 and the input object at +0x3C whose
// state queries are C00346/C00349/C00347). No symbols: the name is descriptive. The entry objects carry a callback at +0x18 that is
// called through its pointer (ga2::call). Every offset is the same on all five discs.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t rd(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void wr(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }
    uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    gptr<void> gp(uint32_t address) { return gptr<void>(address); }
    using Callback = uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t);
}

// orig zettai 0x001152f8, mugen-1 0x001153c0, mugen-2 0x00115378, eigou-1 0x001153c0, eigou-2 0x001153c0; cluster C00374
// Descriptive name: frame 0x20 (s0 +0, s1 +8, s2 +0x10, ra +0x18). The object is followed down its child chain (+0x38) while it is active
// (+0x14 != 0; an inactive object ends the call) and has no close request (+0x1C; a request clears +0x1C/+0x34/+0x14 and the parent's
// +0x38 link, once, and ends the call). Then the input object (+0x3C; none ends the call) is asked: C00346 with 2 or 1 gives the step
// 10 (else 1); C00349 0x1000 steps the index (+0x10) back (wrapping to count - 1), 0x4000 forward (wrapping to 0), with count =
// (+8 - +4) >> 2; C00349 0x2000 / 0x8000 call C00372 / C00373 with the step; C00347 0x20 calls the selected entry's callback (+0x18) with
// (self, entry+4, 1, entry+8, entry+0x1C, entry+0x20) and, for an entry of kind 4 with a sub list (+0x24), makes it the child (+0x38,
// +0x14 = 1, +0x34 = self) and calls each of its entries' callbacks with (child, +4, 2, +8, +0x1C, +0x20); else C00347 0x40 sets the
// close request (+0x1C = 1) when +0x18 is zero.
void Common_UpdateMenuSelection_C00374(uint64_t object)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x00u, gpr(16u));
    ::ga2::store<uint64_t>(sp + 0x08u, gpr(17u));
    ::ga2::store<uint64_t>(sp + 0x10u, gpr(18u));
    ::ga2::store<uint64_t>(sp + 0x18u, gpr(31u));
    uint64_t s1 = object;
    uint32_t self;
    for (;;)
    {
        self = static_cast<uint32_t>(s1);
        if (rd(self, 0x14) == 0u)
            return;
        if (rd(self, 0x1C) != 0u)
        {
            const uint32_t parent = rd(self, 0x34);
            wr(self, 0x1C, 0u);
            wr(self, 0x34, 0u);
            wr(self, 0x14, 0u);
            if (parent != 0u)
                wr(parent, 0x38, 0u);
            return;
        }
        const uint32_t next = rd(self, 0x38);
        if (next == 0u)
            break;
        s1 = sx(next);
    }
    const uint32_t input = rd(self, 0x3C);
    if (input == 0u)
        return;
    int32_t step = 1;
    if (Common_AnyChildSlot8_C00346(gp(input), 2u) != 0u || Common_AnyChildSlot8_C00346(gp(rd(self, 0x3C)), 1u) != 0u)
        step = 10;
    const auto count = [&]() { return static_cast<int32_t>(rd(self, 8) - rd(self, 4)) >> 2; };
    if (Common_AnyChildSlot20_C00349(gp(rd(self, 0x3C)), 0x1000u) != 0u)
    {
        const int32_t total = count();
        if (total != 0)
        {
            const int32_t index = static_cast<int32_t>(rd(self, 0x10) - 1u);
            wr(self, 0x10, static_cast<uint32_t>(index));
            if (index < 0)
                wr(self, 0x10, static_cast<uint32_t>(total - 1));
        }
    }
    else if (Common_AnyChildSlot20_C00349(gp(rd(self, 0x3C)), 0x4000u) != 0u)
    {
        const int32_t total = count();
        if (total != 0)
        {
            const uint32_t index = rd(self, 0x10) + 1u;
            wr(self, 0x10, index);
            if (!(sx(index) < sx(static_cast<uint32_t>(total))))
                wr(self, 0x10, 0u);
        }
    }
    if (Common_AnyChildSlot20_C00349(gp(rd(self, 0x3C)), 0x2000u) != 0u)
        Common_StepEntryAdd_C00372(gp(self), step);
    else if (Common_AnyChildSlot20_C00349(gp(rd(self, 0x3C)), 0x8000u) != 0u)
        Common_StepEntrySub_C00373(gp(self), step);
    if (Common_AnyChildVfn10_C00347(gp(rd(self, 0x3C)), 0x20u) != 0)
    {
        const int32_t index = static_cast<int32_t>(rd(self, 0x10));
        if (index < 0)
            return;
        const uint32_t entry = rd(rd(self, 4) + (static_cast<uint32_t>(index) << 2), 0);
        if (const uint32_t callback = rd(entry, 0x18); callback != 0u)
            ::ga2::call<Callback>(callback, s1, sx(rd(entry, 4)), 1u, sx(rd(entry, 8)), sx(rd(entry, 0x1C)), sx(rd(entry, 0x20)));
        if (rd(entry, 0) != 4u)
            return;
        const uint32_t child = rd(entry, 0x24);
        if (child == 0u)
            return;
        uint32_t cursor = rd(child, 4);
        const uint32_t end = rd(child, 8);
        wr(self, 0x38, child);
        wr(child, 0x14, 1u);
        wr(child, 0x34, static_cast<uint32_t>(s1));
        if (cursor == end)
            return;
        do
        {
            const uint32_t sub = rd(cursor, 0);
            const uint32_t callback = rd(sub, 0x18);
            cursor += 4u;
            if (callback != 0u)
                ::ga2::call<Callback>(callback, sx(child), sx(rd(sub, 4)), 2u, sx(rd(sub, 8)), sx(rd(sub, 0x1C)), sx(rd(sub, 0x20)));
        } while (cursor != rd(child, 8));
        return;
    }
    if (Common_AnyChildVfn10_C00347(gp(rd(self, 0x3C)), 0x40u) != 0 && rd(self, 0x18) == 0u)
        wr(self, 0x1C, 1u);
}
GA2_END_DISC_NS
