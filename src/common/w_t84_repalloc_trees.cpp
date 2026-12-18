// Container teardown routines of wave t84 (source-file string common/repalloc.h): a ring of nodes released one by one
// (C06155) and three binary-tree walks that release every node through C00024 after a per-node cleanup (C06157 and C06159
// run C06179 on the object at node + 0x10; C06333 clears the bytes at node + 0x10 and node + 0x51). The nodes are
// whole-register values (beqz on the argument); their words are read as sign-extended words. Per-disc data addresses
// come from data_addr_wave_t84.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t84.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t lo(uint64_t value) { return static_cast<uint32_t>(value); }
}

// orig zettai 0x002819c0, mugen-1 0x0029d520, mugen-2 0x00283480, eigou-1 0x002aa2a0, eigou-2 0x0029e5a0; cluster C06155
// Descriptive name: releases every node of the ring whose sentinel is the word at +4 of `self` (the sentinel's word +0 is
// the first node, each node's word +0 the next): C00024(default heap, node, "common/repalloc.h", 0x86) for each node, the
// next pointer read before the release and the sentinel reloaded after it; then the sentinel's words +0 and +4 point at
// the sentinel itself.
void Common_ReleaseRingNodes_C06155(gptr<void> self)
{
    uint64_t sentinel = sx(load<uint32_t>(self.addr + 4u));
    uint64_t node = sx(load<uint32_t>(lo(sentinel)));
    if (node != sentinel)
    {
        do
        {
            const uint64_t current = node;
            node = sx(load<uint32_t>(lo(node)));
            (void)C00024(gptr<void>(kData_RepallocHeap_2b6420), gptr<void>(lo(current)), kData_RepallocFile_2d9ed0, 0x86u);
            sentinel = sx(load<uint32_t>(self.addr + 4u));
        } while (node != sentinel);
    }
    store<uint32_t>(lo(sentinel) + 4u, lo(sentinel));
    store<uint32_t>(lo(sentinel), lo(sentinel));
}

// orig zettai 0x00281a48, mugen-1 0x0029d5a8, mugen-2 0x00283508, eigou-1 0x002aa328, eigou-2 0x0029e628; cluster C06157
// Descriptive name: walks a binary tree (left child at +0xc, right at +8) in order, recursing into the left child first:
// per node C06179(node + 0x10, 2) and C00024(default heap, node, "common/repalloc.h", 0x86); the right pointer is read
// before the cleanup. `owner` is only passed down to the recursion.
void Common_ReleaseTreeNodes_C06157(uint64_t owner, uint64_t node)
{
    if (node == 0u)
        return;
    uint64_t left = sx(load<uint32_t>(lo(node) + 0xcu));
    for (;;)
    {
        Common_ReleaseTreeNodes_C06157(owner, left);
        const uint64_t right = sx(load<uint32_t>(lo(node) + 0x8u));
        C06179(gptr<void>(lo(node) + 0x10u), 2u);
        (void)C00024(gptr<void>(kData_RepallocHeap_2b6420), gptr<void>(lo(node)), kData_RepallocFile_2d9ed0, 0x86u);
        node = right;
        if (node == 0u)
            break;
        left = sx(load<uint32_t>(lo(node) + 0xcu));
    }
}

// orig zettai 0x00281ae0, mugen-1 0x0029d640, mugen-2 0x002835a0, eigou-1 0x002aa3c0, eigou-2 0x0029e6c0; cluster C06159
// Descriptive name: the same walk as C06157 (a second copy of the code that recurses into itself).
void Common_ReleaseTreeNodes_C06159(uint64_t owner, uint64_t node)
{
    if (node == 0u)
        return;
    uint64_t left = sx(load<uint32_t>(lo(node) + 0xcu));
    for (;;)
    {
        Common_ReleaseTreeNodes_C06159(owner, left);
        const uint64_t right = sx(load<uint32_t>(lo(node) + 0x8u));
        C06179(gptr<void>(lo(node) + 0x10u), 2u);
        (void)C00024(gptr<void>(kData_RepallocHeap_2b6420), gptr<void>(lo(node)), kData_RepallocFile_2d9ed0, 0x86u);
        node = right;
        if (node == 0u)
            break;
        left = sx(load<uint32_t>(lo(node) + 0xcu));
    }
}

// orig zettai 0x00288a88, mugen-1 0x002a4b70, mugen-2 0x0028a598, eigou-1 0x002b22d8, eigou-2 0x002a5bf0; cluster C06333
// Descriptive name: the same in-order walk with the per-node cleanup done inline: the bytes at node + 0x51 and node + 0x10
// are cleared (in that order), then C00024(default heap, node, "common/repalloc.h" (second copy), 0x86).
void Common_ReleaseTreeNodes_C06333(uint64_t owner, uint64_t node)
{
    if (node == 0u)
        return;
    uint64_t left = sx(load<uint32_t>(lo(node) + 0xcu));
    for (;;)
    {
        Common_ReleaseTreeNodes_C06333(owner, left);
        const uint64_t right = sx(load<uint32_t>(lo(node) + 0x8u));
        store<uint8_t>(lo(node) + 0x10u + 0x41u, 0u);
        store<uint8_t>(lo(node) + 0x10u, 0u);
        (void)C00024(gptr<void>(kData_RepallocHeap_2b6420), gptr<void>(lo(node)), kData_RepallocFile_2dee68, 0x86u);
        node = right;
        if (node == 0u)
            break;
        left = sx(load<uint32_t>(lo(node) + 0xcu));
    }
}

GA2_END_DISC_NS
