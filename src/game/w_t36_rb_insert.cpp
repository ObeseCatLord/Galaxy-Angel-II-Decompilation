// t36: red-black tree node insertion of the RA_* repalloc containers (common/repalloc.h; Ghidra files
// gap/game/scream_to_end_02, _05 and gap/unknown/scream_to_end_12). One body, three container labels.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/w_t36_regs.h"
#include "ga2/w_t36_readable.h"
#include "ga2/w_t36_rb_fixup.h"
#include "../common/heap_words.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    constexpr uint32_t hi16(uint32_t address) { return (address + 0x8000u) >> 16; }

    // Allocates an 0x18 byte node (value copied to +0x10), links it below `parent` (left child when `left` is
    // nonzero, when parent is the leftmost node, or when the new key is smaller), then recolours and rotates up to the
    // root and bumps the node count at +8. Stores the new node at *result and returns `result` (listing: a whole copy
    // of a0, so the result and parent/left arguments keep their full 64 bits).
    uint64_t insertNode(uint32_t entry, uint32_t label, uint32_t file, uint64_t result, gptr<void> tree, uint64_t left,
                        uint64_t parent, gptr<const void> key)
    {
        using namespace ::ga2::t36;
        const uint32_t heap = kData_Heap_Default;
        const uint32_t labelHi = hi16(label), heapHi = hi16(heap), fileHi = hi16(file);
        // Plain C++: red-black node insertion (RA_* container named by the label string, common/repalloc.h): allocate an 0x18 byte node, link it below the parent (left when forced, under the header, or when the signed first word is smaller), rebalance, bump the count at +8.
    if (auto *plain = ::ga2::g_env.ctx; !plain || plain->pc != entry)
    {
        namespace rd = ::ga2::t36::rd;
        const uint64_t header = ::ga2::t36::sx(rd::ld32(tree.addr + 4u));
        const bool isHeader = parent == header;
        const bool insertLeft = isHeader || left != 0u ||
                                static_cast<int32_t>(rd::ld32(key.addr)) < static_cast<int32_t>(rd::ld32(static_cast<uint32_t>(parent) + 0x10u));
        const uint32_t node = rd::rbInsert(tree.addr, parent, isHeader, insertLeft, [&] {
            const uint32_t made = C00022(gptr<void>(kData_Heap_Default), 0x18u, 0x10u,
                                         gptr<const char>(rd::ld32(label)), gptr<const char>(file), 0x7bu).addr;
            if (made + 0x10u)
                ::ga2::storeHeapWord(made + 0x10u, ::ga2::loadHeapWord(key.addr)); // the 8 byte key/value pair
            return made;
        });
        rd::st32(static_cast<uint32_t>(result), node);
        return result;
    }
    // Guest entry: the stock listing instruction by instruction (register mirror), so a recompiled caller sees the exact
    // register, frame and cycle state. Each statement is one listing instruction; delay slots run as on the R5900.
    Regs r(entry);
        r.arg(a0, result);
        r.arg(a1, sx(tree.addr));
        r.arg(a2, left);
        r.arg(a3, parent);
        r.arg(t0, sx(key.addr));
        // the listing's body, instruction by instruction (delay slots as the R5900 runs them)
        const uint32_t frame = r.enter(48u);
        r.save(frame, s0, 0x0u);
        r.put(s0, r.get(a3));
        r.save(frame, s1, 0x8u);
        r.put(s1, r.get(t0));
        r.save(frame, s2, 0x10u);
        r.put(s2, r.get(a1));
        r.save(frame, s3, 0x18u);
        r.save(frame, ra, 0x20u);
        r.put(v0, lw(r.w(s2)+4u));
        { const bool taken = r.get(s0) == r.get(v0); r.put(s3, r.get(a0)); if (taken) { goto L_4c; } }
        { const bool taken = r.get(a2) != 0u; r.put(v0, lui(labelHi)); if (taken) { goto L_50; } }
        r.put(v0, lw(r.w(s1)));
        r.put(v1, lw(r.w(s0)+16u));
        r.put(v0, static_cast<int64_t>(r.get(v0)) < static_cast<int64_t>(r.get(v1)) ? 1u : 0u);
        { const bool taken = r.get(v0) == 0u; r.put(v0, lui(labelHi)); if (taken) { goto L_c8; } }
    L_4c:
        r.put(v0, lui(labelHi));
    L_50:
        r.put(a0, lui(heapHi));
        r.put(a3, lw(label));
        r.put(t0, lui(fileHi));
        r.put(a0, sx(heap));
        r.put(t0, sx(file));
        r.put(a1, 0x18ull);
        r.put(a2, 0x10ull);
        r.put(t1, 0x7bull);
        r.jal(0x6cu, kAddr_C00022);
        { const auto node = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(node.addr)); }
        r.back();
        r.putw(v1, r.w(v0) + 0x10u);
        { const bool taken = r.get(v1) == 0u; r.put(t1, r.get(v0)); if (taken) { goto L_90; } }
        r.put(a0, ::ga2::loadHeapWord(r.w(s1)));
        ::ga2::storeHeapWord(r.w(v1), r.get(a0));
    L_90:
        st(r.w(s0)+8u, r.get(t1));
        r.put(v0, lw(r.w(s2)+4u));
        { const bool taken = r.get(s0) != r.get(v0); r.putw(v1, r.w(v0) + 0x8u); if (taken) { goto L_b0; } }
        st(r.w(s0)+4u, r.get(t1));
        r.put(v0, lw(r.w(s2)+4u));
        st(r.w(v0)+12u, r.get(t1)); goto L_120;
    L_b0:
        r.put(v0, lw(r.w(v1)));
        if (r.get(s0) == r.get(v0)) { st(r.w(v1), r.get(t1)); goto L_120; }
        r.putw(v1, r.w(t1) + 0x4u); goto L_124;
    L_c8:
        r.put(a0, lui(heapHi));
        r.put(a3, lw(label));
        r.put(t0, lui(fileHi));
        r.put(a0, sx(heap));
        r.put(t0, sx(file));
        r.put(a1, 0x18ull);
        r.put(a2, 0x10ull);
        r.put(t1, 0x7bull);
        r.jal(0xe4u, kAddr_C00022);
        { const auto node = C00022(gptr<void>(r.w(a0)), r.get(a1), r.get(a2), gptr<const char>(r.w(a3)), gptr<const char>(r.w(t0)), r.w(t1)); r.put(v0, sx(node.addr)); }
        r.back();
        r.putw(v1, r.w(v0) + 0x10u);
        { const bool taken = r.get(v1) == 0u; r.put(t1, r.get(v0)); if (taken) { goto L_108; } }
        r.put(a0, ::ga2::loadHeapWord(r.w(s1)));
        ::ga2::storeHeapWord(r.w(v1), r.get(a0));
    L_108:
        st(r.w(s0)+12u, r.get(t1));
        r.put(v0, lw(r.w(s2)+4u));
        r.putw(v0, r.w(v0) + 0xcu);
        r.put(v1, lw(r.w(v0)));
        if (r.get(s0) == r.get(v1)) { st(r.w(v0), r.get(t1)); goto L_120; }
    L_120:
        r.putw(v1, r.w(t1) + 0x4u);
    L_124:
        rbFixup<s0, s2, s3>(r, 0x124u);
        r.restore(frame, s0, 0x0u);
        r.restore(frame, s1, 0x8u);
        r.restore(frame, s2, 0x10u);
        r.restore(frame, s3, 0x18u);
        r.restore(frame, ra, 0x20u);
        r.putw(sp, frame + 48u);
        r.ret(0x378u);
        return r.get(v0);
    }
}

// orig zettai 0x00288dd0, mugen-1 0x002a4eb8, mugen-2 0x0028a8e0, eigou-1 0x002b2620, eigou-2 0x002a5f38; cluster C06337
// Node insertion of the RA_UnitSectionName container (8-byte value, signed first-word key compare).
uint64_t Game_UnitSectionNameTreeInsert_C06337(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent, gptr<const void> key)
{
    return insertNode(kAddr_Game_UnitSectionNameTreeInsert_C06337, kData_Label_UnitSectionName,
                      kData_File_Repalloc_2dee68, result, tree, left, parent, key);
}

// orig zettai 0x0028cbb8, mugen-1 0x002a8e48, mugen-2 0x0028e6c8, eigou-1 0x002b6dd0, eigou-2 0x002a9ec8; cluster C06413
// Node insertion of the RA_TexPair container (same body as C06337, other label and file string).
uint64_t Game_TexPairTreeInsert_C06413(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                                       gptr<const void> key)
{
    return insertNode(kAddr_Game_TexPairTreeInsert_C06413, kData_Label_TexPair, kData_File_Repalloc_2e0278, result, tree,
                      left, parent, key);
}

// orig zettai 0x00291568, mugen-1 0x002ada18, mugen-2 0x00293078, eigou-1 0x002bba60, eigou-2 0x002aea98; cluster C06526
// Node insertion of the RA_CharResPair container (same body as C06337, other label and file string).
uint64_t Game_CharResPairTreeInsert_C06526(uint64_t result, gptr<void> tree, uint64_t left, uint64_t parent,
                                           gptr<const void> key)
{
    return insertNode(kAddr_Game_CharResPairTreeInsert_C06526, kData_Label_CharResPair, kData_File_Repalloc_2e43d0,
                      result, tree, left, parent, key);
}

GA2_END_DISC_NS
