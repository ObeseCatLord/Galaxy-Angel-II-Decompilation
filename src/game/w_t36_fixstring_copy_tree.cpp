// t36: red-black tree node insertion of the RA_ReferManager map whose value is a CFixString<64> copied through
// Common_FixString64_Copy (C06180); common/repalloc.h; Ghidra file gap/game/scream_to_end_03.
//
// This function has no guest-entry path: the stock body keeps registers live across the calls to C06180, and that
// native does not model the registers the original leaves (a0-a2, v0/v1, t-registers), so exact guest register state
// cannot be promised. It is the plain C++ version only.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/w_t36_readable.h"
#include "ga2/w_t36_regs.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x0028acc8, mugen-1 0x002a6f58, mugen-2 0x0028c7d8, eigou-1 0x002b4e08, eigou-2 0x002a7fd8; cluster C06376
// Red-black insertion of one node into the CFixString<64> keyed map (label string RA_ReferManager): the node goes left
// when `left` is nonzero, when the parent is the header, or when strcmp(key, parent+0x10) < 0; a 0x5c byte node is
// allocated, its value copy-constructed from the key (C06180, plus the word at +0x48), then the tree is rebalanced and
// the count at tree+8 bumped. The node is stored at *result, which is also returned.
uint64_t Game_FixStringTreeInsert_C06376(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                                         gptr<const void> key)
{
    namespace rd = ::ga2::t36::rd;
    const uint64_t header = ::ga2::t36::sx(rd::ld32(tree.addr + 4u));
    const bool isHeader = parent == header;
    const bool insertLeft =
        isHeader || left != 0u ||
        Libc_strcmp(gptr<const char>(key.addr), gptr<const char>(static_cast<uint32_t>(parent) + 0x10u)) < 0;
    const uint32_t node = rd::rbInsert(tree.addr, parent, isHeader, insertLeft, [&] {
        const uint32_t made = C00022(gptr<void>(kData_Heap_Default), 0x5cu, 0x10u,
                                     gptr<const char>(rd::ld32(kData_Label_ReferManager)),
                                     gptr<const char>(kData_File_Repalloc_2dee68), 0x7bu)
                                  .addr;
        if (const uint32_t value = made + 0x10u)
        {
            Common_FixString64_Copy(gptr<void>(value), gptr<void>(key.addr));
            rd::st32(value + 0x48u, rd::ld32(key.addr + 0x48u));
        }
        return made;
    });
    rd::st32(static_cast<uint32_t>(result), node);
    return result;
}

GA2_END_DISC_NS
