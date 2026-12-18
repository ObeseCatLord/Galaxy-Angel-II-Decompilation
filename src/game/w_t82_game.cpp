// Small game-area routines of wave t82 (owners game and unknown; no symbols, so the names are descriptive): the red-black tree
// find C06599, the fills and the placement copy of plain records C06567 / C06603 / C06368 (see the neighbours in
// w_t22_game.cpp), the active slot count C01695, the three tree walks C02348 / C04115 / C04541 and the release of a list of
// heap nodes C06382 (strings of common/repalloc.h). Every number that differs between the discs is taken from that disc's
// instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t76.h"
#include "ga2/data_addr_wave_t82.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // ldl/ldr and sdl/sdr pairs (and the aligned ld/sd): an 8-byte load and store (little endian).
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v)
    {
        std::memcpy(&at<uint8_t>(addr), &v, 8);
    }

    // A 32-bit ADDIU/ADDU result lives sign-extended in the 64-bit register.
    uint64_t stepped(uint64_t reg, uint32_t stride)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(reg) + stride)));
    }

    // One 32-byte piece: four 8-byte loads, then the four stores.
    void copyChunk(uint32_t src, uint32_t dst)
    {
        const uint64_t w0 = load64(src);
        const uint64_t w1 = load64(src + 8u);
        const uint64_t w2 = load64(src + 16u);
        const uint64_t w3 = load64(src + 24u);
        store64(dst, w0);
        store64(dst + 8u, w1);
        store64(dst + 16u, w2);
        store64(dst + 24u, w3);
    }

    // Copies the record of `chunks` 32-byte pieces at src to every slot of [first, last): the source is restarted for every
    // slot; first and last are whole registers (BEQ / BNEL), the cursor is the sign-extended 32-bit sum after a step.
    void fillRecords(uint64_t first, uint64_t last, uint32_t src, uint32_t stride, uint32_t chunks)
    {
        uint64_t cursor = first;
        if (cursor == last)
            return;
        do
        {
            const uint32_t dst = static_cast<uint32_t>(cursor);
            for (uint32_t i = 0; i != chunks; ++i)
                copyChunk(src + 0x20u * i, dst + 0x20u * i);
            cursor = stepped(cursor, stride);
        } while (cursor != last);
    }
}

// orig zettai 0x00294020, mugen-1 0x002b04d0, mugen-2 0x00295b30, eigou-1 0x002be518, eigou-2 0x002b1550; cluster C06567
// descriptive name: copies the 0x100 byte record at src (eight 32-byte pieces, four loads then four stores each) to every
// slot of [first, last), restarting the source for each slot (std::fill of a plain record). Nothing for first == last (whole
// registers); v0 is not set.
void Game_FillRecordRange100_C06567(uint64_t first, uint64_t last, gptr<const void> src)
{
    fillRecords(first, last, src.addr, 0x100u, 8u);
}

// orig zettai 0x00295600, mugen-1 0x002b1ab0, mugen-2 0x00297110, eigou-1 0x002bfaf8, eigou-2 0x002b2b30; cluster C06603
// The same as Game_FillRecordRange100_C06567 for records of 0x60 bytes (three pieces).
void Game_FillRecordRange60_C06603(uint64_t first, uint64_t last, gptr<const void> src)
{
    fillRecords(first, last, src.addr, 0x60u, 3u);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x002b4500; cluster C06368 (eigou-1 only)
// descriptive name: uninitialized_copy of records of 0x28 bytes [first, last) to dest: per record four unaligned 8-byte
// loads then four stores, then one more 8-byte piece at +0x20, unless the destination register is 0 (placement new of a null
// pointer); both cursors advance by 0x28 either way. first, last and dest are whole registers; returns the destination
// cursor (v0: the raw dest when nothing is copied, else the sign-extended 32-bit sum).
uint64_t Game_UninitCopy28_C06368(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t src = first;
    uint64_t dst = dest;
    while (src != last)
    {
        if (dst != 0u)
        {
            const uint32_t s = static_cast<uint32_t>(src);
            const uint32_t d = static_cast<uint32_t>(dst);
            copyChunk(s, d);
            store64(d + 0x20u, load64(s + 0x20u));
        }
        src = stepped(src, 0x28u);
        dst = stepped(dst, 0x28u);
    }
    return dst;
}
#endif

// orig zettai 0x00294bc0, mugen-1 0x002b1070, mugen-2 0x002966d0, eigou-1 0x002bf0b8, eigou-2 0x002b20f0; cluster C06599
// descriptive name: find in a red-black tree keyed by signed ints (std::map::find; the header node is the word +4 of tree, its
// word +4 the root; a node has the left child at +8, the right at +0xc and the key at +0x10): the lower bound of *key (left
// on equal), or the header when there is none or *key is less than its key. The key is read once for the descent (only when
// the tree is not empty) and again for the final test. The original also stores the candidate in its own frame (dead stack).
gptr<void> Game_IntMapFindNode_C06599(gptr<void> tree, gptr<const int32_t> key)
{
    const uint32_t header = field<uint32_t>(tree, 4);
    uint32_t candidate = header;
    uint32_t node = field<uint32_t>(gptr<void>(header), 4);
    if (node != 0u)
    {
        const int32_t wanted = field<int32_t>(key, 0);
        while (node != 0u)
        {
            if (field<int32_t>(gptr<void>(node), 0x10) < wanted)
            {
                node = field<uint32_t>(gptr<void>(node), 0xC);
            }
            else
            {
                candidate = node;
                node = field<uint32_t>(gptr<void>(node), 8);
            }
        }
    }
    if (candidate == header)
        return gptr<void>(header);
    if (field<int32_t>(key, 0) < field<int32_t>(gptr<void>(candidate), 0x10))
        return gptr<void>(header);
    return gptr<void>(candidate);
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x0016f550, eigou-1 0x00173218, eigou-2 0x00170070; cluster C01695 (not on zettai and mugen-2)
// descriptive name: counts the slots of the pointer table at +0x178 of the global game object (the Holder of t76; 80 entries,
// 100 on eigou-1) that are in use: a non-null entry whose word +0x3bc is not zero (+0x3ec on eigou-1), whose word +0x204
// (+0x208 on eigou-1) is greater than zero (signed) and whose word +0x174 is zero.
int32_t Game_CountActiveSlots_C01695(void)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLast = 0x63u, kUsed = 0x3ECu, kCount = 0x208u; // the countdown starts at 0x63 and ends below 0
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kLast = 0x4Fu, kUsed = 0x3BCu, kCount = 0x204u;
#endif
    constexpr uint32_t kEntries = kLast + 1u;
    const uint32_t base = at<uint32_t>(kData_Holder_t76) + 0x178u;
    int32_t active = 0;
    for (uint32_t i = 0; i != kEntries; ++i)
    {
        const gptr<void> slot(field<uint32_t>(gptr<void>(base), 4u * i));
        if (slot.addr == 0u)
            continue;
        if (field<uint32_t>(slot, kUsed) == 0u)
            continue;
        if (field<int32_t>(slot, kCount) <= 0)
            continue;
        if (field<uint32_t>(slot, 0x174) == 0u)
            ++active;
    }
    return active;
}
#endif

// orig zettai 0x00190548, mugen-1 0x0019dc10, mugen-2 0x00191fe8, eigou-1 0x001a30b0, eigou-2 0x0019e798; cluster C02348
// descriptive name: walks the tree below node (first child at +0x28, next sibling at +0x2c; the children first, depth first)
// and clears the word +0x8c of every node, node itself last. context (a0) is only handed on to the recursion.
void Game_ClearWord8CTree_C02348(uint64_t context, gptr<void> node)
{
    for (uint32_t child = field<uint32_t>(node, 0x28); child != 0u; child = field<uint32_t>(gptr<void>(child), 0x2C))
        Game_ClearWord8CTree_C02348(context, gptr<void>(child));
    field<uint32_t>(node, 0x8C) = 0u;
}

// orig zettai 0x00201a58, mugen-1 0x0021b140, mugen-2 0x00203500, eigou-1 0x00227df8, eigou-2 0x0021c1b0; cluster C04115
// descriptive name: a tree walk with no effect (the original has no stores): a node is visited only while its type word +0 is 2
// or 3; its first child (+4) is walked by a call and its next sibling (+8) by the tail jump, until a node of another type or
// the end of the chain.
void Game_VisitTypedTree_C04115(gptr<void> node)
{
    for (;;)
    {
        if (field<uint32_t>(node, 0) - 2u >= 2u)
            return;
        const uint32_t child = field<uint32_t>(node, 4);
        if (child != 0u)
            Game_VisitTypedTree_C04115(gptr<void>(child));
        const uint32_t next = field<uint32_t>(node, 8);
        if (next == 0u)
            return;
        node = gptr<void>(next);
    }
}

// orig zettai 0x00221a20, mugen-1 0x0023b478, mugen-2 0x002234d0, eigou-1 0x00248178, eigou-2 0x0023c4e8; cluster C04541
// descriptive name: a walk with no effect over the circular child list (sentinel at +0x10, links in the first word) of every
// node whose halfword +8 has bit 1, passing sext32(depth + 1). depth is a whole signed register. Before the walk a depth > 0
// runs a register delay loop: v = low32(depth) - 1; the BNEZ tests v, its delay slot subtracts 1, and every taken turn
// subtracts 1 more, so the tested values step by two: it ends after v / 2 turns when v is even and never when v is odd.
// UNVERIFIED: the never-ending case (depth even) is only spun, as the original does with its scheduler checkpoints.
void Game_WalkChildList_C04541(gptr<void> node, int64_t depth)
{
    if (depth > 0)
    {
        if (((static_cast<uint32_t>(depth) - 1u) & 1u) != 0u)
        {
            for (;;)
                ::ga2::abi::spin(32u);
        }
    }
    if ((field<uint16_t>(node, 8) & 2u) == 0u)
        return;
    const uint32_t sentinel = node.addr + 0x10u;
    const int64_t next = static_cast<int32_t>(static_cast<uint32_t>(depth) + 1u);
    for (uint32_t child = field<uint32_t>(node, 0x10); child != sentinel; child = field<uint32_t>(gptr<void>(child), 0))
        Game_WalkChildList_C04541(gptr<void>(child), next);
}

// orig zettai 0x0028b370, mugen-1 0x002a7600, mugen-2 0x0028ce80, eigou-1 0x002b54b0, eigou-2 0x002a8680; cluster C06382
// descriptive name (strings of common/repalloc.h): the circular list of heap nodes whose header node is the word +4 of self
// (header +0 the first node, +4 the last): every node after the header is released to the default heap through C00024
// (file string of common/repalloc.h, line 0x86), the next link being read before the release and the header word of self
// read again after it; then both words of the header point at the header.
void Game_ReleaseListNodes_C06382(gptr<void> self)
{
    uint32_t header = field<uint32_t>(self, 4);
    uint32_t node = field<uint32_t>(gptr<void>(header), 0);
    while (node != header)
    {
        const uint32_t next = field<uint32_t>(gptr<void>(node), 0);
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(node), kData_File_C06382_t82, 0x86u);
        header = field<uint32_t>(self, 4);
        node = next;
    }
    field<uint32_t>(gptr<void>(header), 4) = header;
    field<uint32_t>(gptr<void>(header), 0) = header;
}
GA2_END_DISC_NS
