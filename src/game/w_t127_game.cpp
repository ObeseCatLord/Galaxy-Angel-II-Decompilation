// Wave t127, game: small wrappers around the table / handle natives: C01730, C03689, C03969, C04067 (CAdvCtrl::vfn_3), C01818 and
// C06828 (the keyed-entry claim of the slot table, eigou-1 only and everywhere but eigou-1). Names are descriptive unless noted.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t127.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x001659b0, mugen-1 0x0016ffb0, mugen-2 0x00167450, eigou-1 0x00173c80, eigou-2 0x00170ad0; cluster C01730
// Descriptive name: releases the first three entries of the table object whose pointer is the global word
// kData_Ptr_C01730_Table_t127 (loaded with lw: sign-extended into a0) with Game_ReleaseFirstThreeEntries_C01823; v0 is the callee's.
// A 0x10 byte frame holds ra at +0.
uint64_t Game_ReleaseFirstThreeEntriesOfGlobal_C01730()
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    return Game_ReleaseFirstThreeEntries_C01823(widen(at<uint32_t>(kData_Ptr_C01730_Table_t127)));
}

// orig zettai 0x001e5ca0, mugen-1 0x001fe380, mugen-2 0x001e7748, eigou-1 0x00208bb8, eigou-2 0x001fef60; cluster C03689
// Descriptive name: Game_RemoveTreeEntryOfModeObject_C03690(self), then, when bit 0 of flags is set, tail-jumps to C00060(self)
// (the frame is popped first). The callee of the first call is void, so v0 is not a result: the function is void. Frame 0x20:
// s0 at +0, s1 at +8, ra at +0x10.
void Game_RemoveTreeEntryAndMaybeFree_C03689(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
        ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31u));
        Game_RemoveTreeEntryOfModeObject_C03690(self);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x001f8880, mugen-1 0x00211e38, mugen-2 0x001fa328, eigou-1 0x0021e4d0, eigou-2 0x00212b98; cluster C03969
// Descriptive name. The lazily created RA handle table (word kData_Word_2b64c0_t127: 0x144c bytes from C00059, initialised with
// Common_InitRaHandleTables_C00077; the same creation as C03966) resolves the handle word +0x24 of self to a node; the tail callee
// Game_FindHitRecordIndex_C03900(word +0x14 of self, the word node +0x60, float node +0x50, float node +0x58) gives the result. The
// original's 0x20 byte frame (s0 +0, s1 +8, s2 +0x10, ra +0x18) is popped before the jump. There is no null check of the node.
int32_t Game_FindHitRecordOfHandle_C03969(gptr<void> self)
{
    uint32_t node;
    {
        ::ga2::GuestFrame frame(0x20u);
        ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18u));
        ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
        ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(31u));
        uint32_t table = at<uint32_t>(kData_Word_2b64c0_t127);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Word_2b64c0_t127) = table;
        }
        node = HandleTable_GetValue(gptr<void>(table), field<uint32_t>(self, 0x24u));
    }
    const uint32_t record = node + 0x50u;
    const float x = std::bit_cast<float>(field<uint32_t>(gptr<void>(record), 0u));
    const float y = std::bit_cast<float>(field<uint32_t>(gptr<void>(record), 8u));
    const int32_t index = static_cast<int32_t>(field<uint32_t>(gptr<void>(record), 0x10u));
    return Game_FindHitRecordIndex_C03900(gptr<void>(field<uint32_t>(self, 0x14u)), index, x, y);
}

// orig zettai 0x001feea8, mugen-1 0x00218548, mugen-2 0x00200950, eigou-1 0x00225148, eigou-2 0x002195b8; cluster C04067
// AdvMode::CAdvCtrl::vfn_3 (name hint of the cluster: vtable slot 3; RTTI). The word +0x9c of self is compared with the global
// word kData_Word_C04067_Handle_t127; when they differ the old word is queued with Common_QueueHandleObjectNode_C00098 on the lazily
// created RA handle table (kData_Word_2b64c0_t127, created as in C03969; the word is reloaded after the creation) and the global's
// value is stored into +0x9c. v0 is the global word (sign-extended) on both exits. Frame 0x30: s0 +0 .. s3 +0x18, ra +0x20.
uint32_t AdvMode_CAdvCtrl_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(19u));
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(31u));
    uint32_t &handle = field<uint32_t>(self, 0x9cu);
    uint32_t &global = at<uint32_t>(kData_Word_C04067_Handle_t127);
    uint32_t value = global;
    uint32_t current = handle;
    if (current != value)
    {
        uint32_t table = at<uint32_t>(kData_Word_2b64c0_t127);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Word_2b64c0_t127) = table;
            current = handle;
        }
        (void)Common_QueueHandleObjectNode_C00098(gptr<void>(table), current);
        value = global;
        handle = value;
    }
    return value;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00178060; cluster C01818 (no code on the other discs)
// Descriptive name: the slot table at +4 of self holds 0x14 byte records ordered by their first word; the record of `key` is found
// with Game_FindKeyIndexSorted (self, key). When it exists, Game_GetItemOfEntry(record, idx, sub, &local) yields an item and its
// priority word (local, zeroed first); a nonzero item is claimed with Game_ClaimTableEntry_C01810(self, item, key, priority, -1, 0, 0).
// idx and sub are passed on as whole registers. v0: the sorted index when negative (sign-extended), 0 when there is no item,
// otherwise the claim's result. Frame 0x40: local at +0, s0 +0x10 .. s3 +0x28, ra +0x30.
uint64_t Game_ClaimItemOfKeyedRecord_C01818(uint64_t self, uint32_t key, int64_t idx, int64_t sub)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned n = 0; n < 4u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 0x10u + 8u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(31u));
    const int32_t index = Game_FindKeyIndexSorted(gptr<void>(static_cast<uint32_t>(self)), static_cast<int32_t>(key));
    if (index < 0)
        return static_cast<uint64_t>(static_cast<int64_t>(index));
    const uint32_t offset = static_cast<uint32_t>(index) * 5u * 4u;
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    const gptr<void> item = Game_GetItemOfEntry(gptr<void>(field<uint32_t>(gptr<void>(static_cast<uint32_t>(self)), 4u) + offset), idx, sub,
                                                gptr<uint32_t>(frame.addr()));
    if (item.addr == 0u)
        return 0u;
    return Game_ClaimTableEntry_C01810(self, item.addr, key, static_cast<int64_t>(static_cast<int32_t>(::ga2::load<uint32_t>(frame.addr()))),
                                       0xffffffffu, 0u, 0u);
}
#endif

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x001690d8, mugen-1 0x00173ac0, mugen-2 0x0016ab78, eigou-2 0x001745e0; cluster C06828 (no code on eigou-1)
// Descriptive name: as C01818 for a slot picked by two indices. The 0x14 byte record of `key` (Game_FindKeyIndexSorted) holds a vector
// of 0x18 byte elements at +8 / +0xc (element count = the byte span >> 3 times 0xaaaaaaab, the listing's 3 operand mult, low word);
// idx (a whole register, signed) must be inside it, and sub (whole register, signed) inside the element's vector of 0x20 byte items
// (words +0xc / +0x10, span >> 5, compared unsigned with the sign-extended count). The priority word is the element's first word,
// the item the sub-th 0x20 byte item; a nonzero item is claimed with Game_ClaimTableEntry_C01810(self, item, key, priority, -1, 0, 0).
// v0 per exit (all kept, the listing's leftovers): the sorted index << 2 when negative; the 3 operand mult's word when idx is
// negative; 0 when idx is not below the count or the sub test fails; idx * 24 when sub is negative; sub << 5 when the item sum is 0;
// otherwise the claim's result. Frame 0x40: local at +0, s0 +0x10 .. s3 +0x28, ra +0x30.
uint64_t Game_ClaimItemOfKeyedElement_C06828(uint64_t self, uint32_t key, int64_t idx, int64_t sub)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned n = 0; n < 4u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 0x10u + 8u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(31u));
    const gptr<void> table(static_cast<uint32_t>(self));
    const int32_t entry = Game_FindKeyIndexSorted(table, static_cast<int32_t>(key));
    if (entry < 0)
        return widen(static_cast<uint32_t>(entry) << 2);
    const uint32_t record = field<uint32_t>(table, 4u) + static_cast<uint32_t>(entry) * 5u * 4u + 4u;
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    const uint32_t begin = field<uint32_t>(gptr<void>(record), 4u);
    const uint32_t end = field<uint32_t>(gptr<void>(record), 8u);
    const int32_t span = static_cast<int32_t>(end - begin) >> 3;
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(span) * 0xaaaaaaabu);
    uint64_t leftover;
    uint32_t item = 0u;
    if (idx < 0)
        leftover = static_cast<uint64_t>(static_cast<int64_t>(count));
    else if (!(idx < static_cast<int64_t>(count)))
        leftover = 0u;
    else
    {
        const uint32_t offset = static_cast<uint32_t>(idx) * 3u * 8u;
        leftover = widen(offset);
        if (sub >= 0)
        {
            const uint32_t element = begin + offset;
            const uint32_t itemBegin = field<uint32_t>(gptr<void>(element), 0xcu);
            const uint32_t itemEnd = field<uint32_t>(gptr<void>(element), 0x10u);
            const int32_t items = static_cast<int32_t>(itemEnd - itemBegin) >> 5;
            if (static_cast<uint64_t>(sub) < static_cast<uint64_t>(static_cast<int64_t>(items)))
            {
                ::ga2::store<uint32_t>(frame.addr(), field<uint32_t>(gptr<void>(element), 0u));
                const uint32_t shifted = static_cast<uint32_t>(sub) << 5;
                leftover = widen(shifted);
                item = itemBegin + shifted;
            }
            else
                leftover = 0u;
        }
    }
    if (item == 0u)
        return leftover;
    return Game_ClaimTableEntry_C01810(self, item, key, static_cast<int64_t>(static_cast<int32_t>(::ga2::load<uint32_t>(frame.addr()))),
                                       0xffffffffu, 0u, 0u);
}
#endif

GA2_END_DISC_NS
