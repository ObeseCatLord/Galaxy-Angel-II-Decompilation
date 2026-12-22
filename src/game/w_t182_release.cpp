// t182: small releases of CG nodes (C00549) held by game objects, and the replacement of a sorted node.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x001551f8, mugen-1 0x00159110, mugen-2 0x00155af0, eigou-1 0x0015b0d8, eigou-2 0x00159f80; cluster C01408
// Releases the node at self +4 (manager self +0) and clears it, sets +0x18 = 0, +0x14 = -1, +0x1c = 0 and releases the
// reader embedded at +8 (C00273). Descriptive name. Frame 0x10: s0 +0, ra +8.
void Game_ReleaseNodeAndReader_C01408(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t node = field<uint32_t>(self, 0x4);
    if (node != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x0)), gptr<void>(node));
        field<uint32_t>(self, 0x4) = 0u;
    }
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x14) = 0xffffffffu;
    field<uint32_t>(self, 0x1c) = 0u;
    Common_StrReadRelease_C00273(gptr<void>(self.addr + 0x8u));
}

// orig zettai 0x001591f8, mugen-1 0x0015f680, mugen-2 0x0015ac90, eigou-1 0x00161700, eigou-2 0x001600b0; cluster C01535
// Sets the word at +0x1ec (mugen-1, eigou-2: +0x1f0, eigou-1: +0x250) to -1, then releases and clears the non-zero words
// of the node table at +0x124 (+0x128, +0x158) of 48 entries (eigou-1: 60); the manager is read from self +0x48 before
// each release. Descriptive name. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
void Game_ReleaseNodeTable_C01535(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kTable = 0x124u, kMark = 0x1ecu, kCount = 0x30u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTable = 0x158u, kMark = 0x250u, kCount = 0x3cu;
#else
    constexpr uint32_t kTable = 0x128u, kMark = 0x1f0u, kCount = 0x30u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    at<uint32_t>(self.addr + kMark) = 0xffffffffu;
    uint32_t slot = self.addr + kTable;
    for (uint32_t i = 0; i < kCount; ++i, slot += 4u)
    {
        const uint32_t node = at<uint32_t>(slot);
        if (node != 0u)
        {
            Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(node));
            at<uint32_t>(slot) = 0u;
        }
    }
}

// orig zettai 0x001d5d18, mugen-1 0x001edf58, mugen-2 0x001d77c0, eigou-1 0x001f8008, eigou-2 0x001eeb38; cluster C03396
// When self +0x90 holds a node: releases it (manager self +0x4c), clears it and sets +0xa8 to -1. Descriptive name.
void Game_ReleaseEffectNode_C03396(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t node = field<uint32_t>(self, 0x90);
    if (node == 0u)
        return;
    Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x4c)), gptr<void>(node));
    field<uint32_t>(self, 0x90) = 0u;
    field<uint32_t>(self, 0xa8) = 0xffffffffu;
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001f63c0, eigou-1 0x00200810, eigou-2 0x001f6fa0; cluster C03582
// Releases the node at self +0x4c (manager self +0x48), with no zero test, then clears +0x4c and +0x50. Descriptive name.
void Game_ReleaseNodePair_C03582(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4c)));
    field<uint32_t>(self, 0x4c) = 0u;
    field<uint32_t>(self, 0x50) = 0u;
}
#endif

// orig zettai 0x001ff148, mugen-1 0x002187e8, mugen-2 0x00200bf0, eigou-1 0x002253e8, eigou-2 0x00219858; cluster C04073
// Releases and clears the node at self +0x4c (manager self +0x48) when it is set. Descriptive name.
void Game_ReleaseNode4C_C04073(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t node = field<uint32_t>(self, 0x4c);
    if (node == 0u)
        return;
    Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(node));
    field<uint32_t>(self, 0x4c) = 0u;
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x0013ee38, mugen-2 0x0013f9e8; cluster C06732
// Releases and clears the node at self +0x24 (manager self +0x20) when it is set. Descriptive name.
void Game_ReleaseNode24_C06732(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t node = field<uint32_t>(self, 0x24);
    if (node == 0u)
        return;
    Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(node));
    field<uint32_t>(self, 0x24) = 0u;
}
#endif

// orig zettai 0x00202dc8, mugen-1 0x0021c4b8, mugen-2 0x00204870, eigou-1 0x00229170, eigou-2 0x0021d528; cluster C04142
// Walks eight 0x10 byte slots from self +0x40: the word at +0xc of a slot is its flags, +0x10 its key and +0x18 its node.
// A slot with a key that is not negative and flag bit 2 has its node released (manager self +0x48) and is cleared (flags
// 0, key -1, node 0). The original also tests the index against 8 there (beql), which the loop bound makes always true.
// Descriptive name. Frame 0x50: s0 .. s7, fp at +0 .. +0x40, ra +0x48.
void Game_ReleaseFlaggedSlots_C04142(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    uint32_t offset = 0x40u;
    for (int32_t i = 0; i < 8; ++i, offset += 0x10u)
    {
        const uint32_t key = self.addr + 0x10u + offset;
        const int32_t value = at<int32_t>(key);
        const uint32_t flags = self.addr + 0xcu + offset;
        if (value < 0 || (at<uint32_t>(flags) & 4u) == 0u)
            continue;
        const uint32_t node = self.addr + 0x18u + offset;
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(at<uint32_t>(node)));
        at<uint32_t>(flags) = 0u;
        at<uint32_t>(key) = 0xffffffffu;
        at<uint32_t>(node) = 0u;
    }
}

// orig zettai 0x001d3fe8, mugen-1 0x001ec218, mugen-2 0x001d5a88, eigou-1 0x001f6208, eigou-2 0x001ecdf8; cluster C03360
// Replaces the sorted node self holds: releases the node at +0x68 (manager +0x64) if there is one, stores the new list head
// at +0x64 and keeps in +0x68 the node Common_AllocSortedNode makes on it with this disc's tag, self, flag 1 and `key`.
// The node is also left in v0. Descriptive name. The tag is the lui / addiu pair of each listing.
gptr<void> Game_ReplaceSortedNode_C03360(gptr<void> self, gptr<void> head, uint32_t key)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTag = 0x290000u + 0x37d0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTag = 0x2b0000u - 0x380u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTag = 0x290000u + 0x52e0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTag = 0x2c0000u - 0x2338u;
#else // EIGOU_2
    constexpr uint32_t kTag = 0x2b0000u + 0xd00u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t node = field<uint32_t>(self, 0x68);
    if (node != 0u)
        Common_ReleaseCgNode_C00549(gptr<void>(field<uint32_t>(self, 0x64)), gptr<void>(node));
    field<uint32_t>(self, 0x64) = head.addr;
    const gptr<void> made = Common_AllocSortedNode(head, kTag, self.addr, 1u, key);
    field<uint32_t>(self, 0x68) = made.addr;
    return made;
}
GA2_END_DISC_NS
