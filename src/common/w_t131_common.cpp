// Wave t131, common: node queue wrappers of the handle table block (C00100, C00102, C00090).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x106160, mugen-1 0x1061c0, mugen-2 0x1061e8, eigou-1 0x1061c0, eigou-2 0x1061c0; cluster C00100
// Descriptive name: Common_QueueNodeListsInRange_C06101(self, sp, first, last) with the caller's a1 / a2 as the range (whole registers
// moved up by one argument slot) and the frame's own address as the second argument. The callee is void. Frame 0x20: ra at +0x10.
void Common_QueueNodeListsInRangeWrapper_C00100(gptr<void> self, int64_t first, int64_t last)
{
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31u));
    Common_QueueNodeListsInRange_C06101(self, frame.addr(), first, last);
}

// orig zettai 0x1061a8, mugen-1 0x106208, mugen-2 0x106230, eigou-1 0x106208, eigou-2 0x106208; cluster C00102
// Descriptive name: the handle (low word of a1, also stored twice at +0 / +4 of the frame) is looked up with HandleTable_Get(self, handle)
// in the table object a0 (whole register); when a slot comes back and its word is non-zero, that word (lw, sign-extended) is the node
// of Common_QueueNodeTree_C06102(a0, frame + 8, node). Void. Frame 0x20: handle words +0 / +4, s0 +0x10, ra +0x18.
void Common_QueueTreeOfHandle_C00102(uint64_t self, uint32_t handle)
{
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint32_t>(frame.addr(), handle);
    ::ga2::store<uint32_t>(frame.addr() + 4u, handle);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(31u));
    const gptr<void> slot = HandleTable_Get(gptr<void>(static_cast<uint32_t>(self)), handle);
    const uint32_t node = slot.addr != 0u ? at<uint32_t>(slot.addr) : 0u;
    if (node != 0u)
        Common_QueueNodeTree_C06102(self, frame.addr() + 8u, gptr<void>(node));
}

// orig zettai 0x105ad8, mugen-1 0x105b38, mugen-2 0x105b60, eigou-1 0x105b38, eigou-2 0x105b38; cluster C00090
// Descriptive name: as C00102 on the lazily created handle table object (kData_Word_C00090_HandleTable_t131, 0x144C bytes from C00059,
// Common_InitRaHandleTables_C00077, stored back) with the handle word +0x30 of self; the table object takes the place of a0 in the
// HandleTable_Get and Common_QueueNodeTree_C06102 calls. Void. Frame 0x30: handle words +0 / +4, s0 +0x10, s1 +0x18, s2 +0x20, ra +0x28.
void Common_QueueTreeOfWord30_C00090(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x28u, gpr(31u));
    uint32_t table = at<uint32_t>(kData_Word_C00090_HandleTable_t131);
    if (table == 0u)
    {
        table = C00059(0x144Cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        at<uint32_t>(kData_Word_C00090_HandleTable_t131) = table;
    }
    const uint32_t handle = at<uint32_t>(self.addr + 0x30u);
    ::ga2::store<uint32_t>(frame.addr(), handle);
    ::ga2::store<uint32_t>(frame.addr() + 4u, handle);
    const gptr<void> slot = HandleTable_Get(gptr<void>(table), handle);
    const uint32_t node = slot.addr != 0u ? at<uint32_t>(slot.addr) : 0u;
    if (node != 0u)
        Common_QueueNodeTree_C06102(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(table))), frame.addr() + 8u, gptr<void>(node));
}

// orig zettai 0x1138c8, mugen-1 0x113978, mugen-2 0x113948, eigou-1 0x113978, eigou-2 0x113978; cluster C00314
// CGameFrame::vfn_1 (vtable slot 1, the deleting destructor; name from db/vtables.tsv). Sets the vtable word +0x14 to the CGameFrame
// vtable (kData_Ptr_Vtbl_CGameFrame_t131); Common_DeleteSubObjectsAndMaybeFree_C00461(word +0xc, 3) when the word is set; the word +8
// is an array whose elements are 0x90 bytes: the listing walks s0 from s1 + 0x90 - 0x90 = s1, so its element destructor (vtable word
// +0x80 of the element, entry +8 { halfword adjust, function }, called with element + adjust and 2) runs once and the walk ends at
// s1; then C00060(s1). Objects +4 (vtable word +0x44) and +0 (vtable word +0x34) get the same style of call with 3 when set;
// C00060(word +0x10); the global word kData_Word_C00314_Clear_t131 = 0; when bit 0 of flags is set C00060(self) is the tail call
// (frame popped first). Void: v0 is a leftover. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
void CGameFrame_vfn_1(gptr<void> self, uint32_t flags)
{
    const auto widen = [](uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); };
    // the virtual call of the listing: v0 = vtable word + 8; a0 = object + lh(v0); jalr lw(v0 + 4) with (a0, count)
    const auto callEntry = [&widen](uint64_t object, uint32_t vtableWord, uint64_t count) {
        const uint32_t entry = vtableWord + 8u;
        const uint64_t adjust = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int16_t>(at<uint16_t>(entry))));
        const uint32_t function = at<uint32_t>(entry + 4u);
        (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(function, widen(static_cast<uint32_t>(object + adjust)), count);
    };
    {
        ::ga2::GuestFrame frame(0x30u);
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18u));
        ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(19u));
        ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
        ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
        ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(31u));
        at<uint32_t>(self.addr + 0x14u) = kData_Ptr_Vtbl_CGameFrame_t131;
        const uint32_t sub = at<uint32_t>(self.addr + 0xCu);
        if (sub != 0u)
            (void)Common_DeleteSubObjectsAndMaybeFree_C00461(gptr<void>(sub), 3u);
        const uint64_t s1 = widen(at<uint32_t>(self.addr + 8u));
        if (s1 != 0u)
        {
            uint64_t s0 = widen(static_cast<uint32_t>(s1) + 0x90u);
            if (s1 != s0)
            {
                s0 = widen(static_cast<uint32_t>(s0) - 0x90u);
                for (;;)
                {
                    callEntry(s0, at<uint32_t>(static_cast<uint32_t>(s0) + 0x80u), 2u);
                    if (s1 == s0)
                        break;
                    s0 = widen(static_cast<uint32_t>(s0) - 0x90u);
                }
            }
            (void)C00060(gptr<void>(static_cast<uint32_t>(s1)));
        }
        const uint32_t second = at<uint32_t>(self.addr + 4u);
        if (second != 0u)
            callEntry(widen(second), at<uint32_t>(second + 0x44u), 3u);
        const uint32_t first = at<uint32_t>(self.addr);
        if (first != 0u)
            callEntry(widen(first), at<uint32_t>(first + 0x34u), 3u);
        (void)C00060(gptr<void>(at<uint32_t>(self.addr + 0x10u)));
        at<uint32_t>(kData_Word_C00314_Clear_t131) = 0u;
        if ((flags & 1u) == 0u)
            return;
    }
    (void)C00060(self);
}

GA2_END_DISC_NS
