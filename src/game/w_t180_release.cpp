// t180: release routines of game objects: they return pool nodes (C00195), Cg nodes (C00549) and heap blocks.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t sign180(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // C00195 of the word at `slot` (the whole sign-extended register)
    void releaseNode180(uint32_t slot) { Common_ReleasePoolNode_C00195(sign180(at<uint32_t>(slot))); }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00142480; cluster C01106
// Releases the pool nodes of an omake scene object: the six words at +0x64 and at +0x7c (the non-null ones), the three
// pairs at +0x4c..+0x60 and the two words at +0xb70 and +0xb74 (all of them), then the Cg nodes at +0x14 and +0x18 (owner
// +4, each cleared); destroys the object at +0xb60 through its vtable (+0x24, this-adjustment at +8, function at +0xc,
// a1 = 3) and clears that word; clears +0xb78. Frame 0x30.
void Game_ReleaseOmakeSceneNodes_C01106(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS4);
    for (const uint32_t first : {0x64u, 0x7cu})
        for (uint32_t i = 0; i < 6u; ++i)
        {
            const uint32_t node = at<uint32_t>(self.addr + first + 4u * i);
            if (node != 0u)
                Common_ReleasePoolNode_C00195(sign180(node));
        }
    for (uint32_t i = 0; i < 3u; ++i)
    {
        releaseNode180(self.addr + 0x4cu + 8u * i);
        releaseNode180(self.addr + 0x50u + 8u * i);
    }
    releaseNode180(self.addr + 0xb70u);
    releaseNode180(self.addr + 0xb74u);
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = self.addr + 0x14u + 4u * i;
        const uint32_t node = at<uint32_t>(slot);
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x4)), gptr<void>(node));
        at<uint32_t>(slot) = 0u;
    }
    const uint32_t object = field<uint32_t>(self, 0xb60);
    if (object != 0u)
    {
        const uint32_t table = at<uint32_t>(object + 0x24u) + 8u;
        const int16_t adjust = at<int16_t>(table);
        const uint32_t function = at<uint32_t>(table + 4u);
        ::ga2::call<void(uint64_t, uint64_t)>(function, sign180(object + 0x1cu + static_cast<uint32_t>(static_cast<int32_t>(adjust))),
                                              3u);
        field<uint32_t>(self, 0xb60) = 0u;
    }
    field<uint32_t>(self, 0xb78) = 0u;
}

// orig eigou-1 0x00144a10; cluster C01122
// Releases the blocks and nodes of an omake scene object: the object at +0x11c (its block +0x58 to the heap with C00024,
// line 0x7d3, its word +0x34 with C00062 when set, itself with C00060), the object at +0x120 (the pool nodes of its two
// words at +0x44, then C00060), the Cg nodes at +0x14 and +0x98 (owner +4) and the 26 pool nodes at +0x9c. Frame 0x30.
void Game_ReleaseOmakeSceneBlocks_C01122(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t first = field<uint32_t>(self, 0x11c);
    if (first != 0u)
    {
        (void)C00024(gptr<void>(kData_Heap_Omake_t180), gptr<void>(field<uint32_t>(gptr<void>(first), 0x58)),
                     sign180(kData_Str_OmakeFile_t180), 0x7d3u);
        const uint32_t block = field<uint32_t>(gptr<void>(first), 0x34);
        if (block != 0u)
            (void)C00062(gptr<void>(block));
        (void)C00060(gptr<void>(first));
    }
    const uint32_t second = field<uint32_t>(self, 0x120);
    if (second != 0u)
    {
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t node = at<uint32_t>(second + 0x44u + 4u * i);
            if (node != 0u)
                Common_ReleasePoolNode_C00195(sign180(node));
        }
        (void)C00060(gptr<void>(second));
    }
    {
        const uint32_t owner = field<uint32_t>(self, 0x4);
        const uint32_t node = field<uint32_t>(self, 0x14);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
    }
    {
        const uint32_t owner = field<uint32_t>(self, 0x4);
        const uint32_t node = field<uint32_t>(self, 0x98);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
    }
    for (uint32_t i = 0; i < 26u; ++i)
        releaseNode180(self.addr + 0x9cu + 4u * i);
}
#endif

// orig zettai 0x001bcc80, mugen-1 0x001c0038, mugen-2 0x001be720, eigou-1 0x001c7290, eigou-2 0x001c0bd0; cluster C02831
// Deleting destructor of an object with 24 Cg node slots at +0x10: releases each non-null node (owner: C06823 of the game
// holder on zettai and mugen-2, the holder's word +0x460 on mugen-1 and eigou-2, +0x500 on eigou-1) and clears the slot,
// runs CAsmSeqManager_vfn_1(self, 2), and with bit 0 of flags tail-calls C00060(self); else 0. Frame 0x30.
uint64_t Game_ReleaseCgSlots_C02831(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        for (uint32_t i = 0; i < 24u; ++i)
        {
            const uint32_t slot = self.addr + 0x10u + 4u * i;
            const uint32_t held = at<uint32_t>(slot);
            if (held == 0u)
                continue;
#if GA2_FAMILY_IS(A)
            const uint32_t owner = Game_GetWord458(gptr<void>(at<uint32_t>(kData_Ptr_GameHolder_t180)));
            const uint32_t node = at<uint32_t>(slot);
#else
            const uint32_t node = held;
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kOwner = 0x500u;
#else
            constexpr uint32_t kOwner = 0x460u;
#endif
            const uint32_t owner = field<uint32_t>(gptr<void>(at<uint32_t>(kData_Ptr_GameHolder_t180)), kOwner);
#endif
            Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
            at<uint32_t>(slot) = 0u;
        }
        (void)CAsmSeqManager_vfn_1(self, 2u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001e1950, mugen-1 0x001f9f30, mugen-2 0x001e33f8, eigou-1 0x002046d8, eigou-2 0x001fab10; cluster C03640
// Returns the pool nodes of the three groups of four words from +0x64 (groups 0x10 apart) and of the two words at +0x94,
// clearing each; releases the Cg node at +0x54 when set, then makes three calls of C00549 with the word at +0x58 (cleared
// after each), owner +0x50, and clears +0x50. Frame 0x40.
void Game_ReleaseEventSlots_C03640(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t group = 0; group < 3u; ++group)
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t slot = self.addr + 0x64u + 0x10u * group + 4u * i;
            releaseNode180(slot);
            at<uint32_t>(slot) = 0u;
        }
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = self.addr + 0x94u + 4u * i;
        releaseNode180(slot);
        at<uint32_t>(slot) = 0u;
    }
    const uint32_t held = field<uint32_t>(self, 0x54);
    if (held != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x50)), gptr<void>(held));
        field<uint32_t>(self, 0x54) = 0u;
    }
    for (uint32_t i = 0; i < 3u; ++i)
    {
        const uint32_t owner = field<uint32_t>(self, 0x50);
        const uint32_t node = field<uint32_t>(self, 0x58);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
        field<uint32_t>(self, 0x58) = 0u;
    }
    field<uint32_t>(self, 0x50) = 0u;
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x00143040, mugen-1 0x00145410, mugen-2 0x00143958, eigou-2 0x00145f58; cluster C06740
// Releases the Cg nodes at +0x14, +0x18 and +0x1c (owner +4, not cleared), the pool nodes of the four groups of four words
// (+0x3c, on mugen-2 +0x38; groups 0x10 apart; the non-null ones) and the block at +0x9c (mugen-1 and eigou-2 +0xa0,
// mugen-2 +0x98) with C00062, clearing that word. Frame 0x30.
void Game_ReleaseSceneNodes_C06740(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kGroups = 0x3cu, kBlock = 0x9cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kGroups = 0x38u, kBlock = 0x98u;
#else
    constexpr uint32_t kGroups = 0x3cu, kBlock = 0xa0u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 3u; ++i)
    {
        const uint32_t node = at<uint32_t>(self.addr + 0x14u + 4u * i);
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x4)), gptr<void>(node));
    }
    for (uint32_t group = 0; group < 4u; ++group)
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const uint32_t node = at<uint32_t>(self.addr + kGroups + 0x10u * group + 4u * i);
            if (node != 0u)
                Common_ReleasePoolNode_C00195(sign180(node));
        }
    const uint32_t block = field<uint32_t>(self, kBlock);
    if (block != 0u)
    {
        (void)C00062(gptr<void>(block));
        field<uint32_t>(self, kBlock) = 0u;
    }
}
#endif

// orig zettai 0x001ffb68, mugen-1 0x00219208, mugen-2 0x00201610, eigou-1 0x00225e08, eigou-2 0x0021a278; cluster C04087
// For each 0x20 byte record of the vector at +0x54 (begin +4, end +8 of it, i.e. +0x58 / +0x5c of self): releases the
// block at record +0 with C00060 and destroys the entry vector at record +0x1c (C04082, flags 3), the non-null ones; the
// count is recomputed and compared unsigned after each record. Then releases the Cg node at +0x68 (owner +0x64).
// Frame 0x30.
void Game_ReleaseRecordList_C04087(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t vector = self.addr + 0x54u;
    const auto count = [vector] {
        return static_cast<uint32_t>(static_cast<int32_t>(at<uint32_t>(vector + 8u) - at<uint32_t>(vector + 4u)) >> 5);
    };
    if (count() != 0u)
    {
        uint32_t index = 0u;
        do
        {
            const uint32_t offset = index << 5;
            ++index;
            const uint32_t block = at<uint32_t>(at<uint32_t>(vector + 4u) + offset);
            if (block != 0u)
                (void)C00060(gptr<void>(block));
            const uint32_t entries = at<uint32_t>(at<uint32_t>(vector + 4u) + offset + 0x1cu);
            if (entries != 0u)
                (void)Game_DestroyEntryVector_C04082(gptr<void>(entries), 3u);
        } while (index < count());
    }
    const uint32_t node = field<uint32_t>(self, 0x68);
    Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x64)), gptr<void>(node));
}

// orig zettai 0x00202cc8, mugen-1 0x0021c3b8, mugen-2 0x00204770, eigou-1 0x00229070, eigou-2 0x0021d428; cluster C04140
// Releases entry `index` (the whole register, unsigned below 8) of the table of 0x10 byte entries from +0x4c: when the id
// (+0x50) is not negative, releases the Cg node (+0x58, owner +0x48), clears the word +0x4c, sets the id to -1 and clears
// the node. Frame 0x30.
void Game_ReleaseThumbnailEntry_C04140(gptr<void> self, uint64_t index)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t offset = (static_cast<uint32_t>(index) << 4) + 0x40u;
    const uint32_t id = self.addr + 0x10u + offset;
    if (index >= 8u || at<int32_t>(id) < 0)
        return;
    const uint32_t node = self.addr + 0x18u + offset;
    const uint32_t owner = field<uint32_t>(self, 0x48);
    Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(at<uint32_t>(node)));
    at<uint32_t>(self.addr + offset + 0xcu) = 0u;
    at<int32_t>(id) = -1;
    at<uint32_t>(node) = 0u;
}

// orig zettai 0x00202d48, mugen-1 0x0021c438, mugen-2 0x002047f0, eigou-1 0x002290f0, eigou-2 0x0021d4a8; cluster C04141
// The same for all eight entries. Frame 0x30.
void Game_ReleaseThumbnailEntries_C04141(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 8u; ++i)
    {
        const uint32_t node = self.addr + 0x58u + 0x10u * i;
        if (at<int32_t>(node - 8u) < 0)
            continue;
        const uint32_t held = at<uint32_t>(node);
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(held));
        at<uint32_t>(node - 0xcu) = 0u;
        at<int32_t>(node - 8u) = -1;
        at<uint32_t>(node) = 0u;
    }
}
GA2_END_DISC_NS
