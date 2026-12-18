// Game-area routines of wave t85, part 2 (no symbols, so the names are descriptive): the walk over the typed members of an object
// C04110 and the clearing of an ordered map of owned objects C06321.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW lives sign-extended in a 64-bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // One section of the listing: the member pointer at `offset` (when set and its type word -2 is 0 or 1 as an unsigned value, i.e.
    // the type is 2 or 3) has its words +4 and +8 visited with Game_VisitTypedTree_C04115 when they are not zero; the word +8 is
    // read again after the first visit.
    void visitMember(gptr<void> self, uint32_t offset)
    {
        const uint32_t member = field<uint32_t>(self, offset);
        if (member == 0u)
            return;
        const gptr<void> object(member);
        if (field<uint32_t>(object, 0) - 2u >= 2u)
            return;
        const uint32_t child = field<uint32_t>(object, 4);
        if (child != 0u)
            Game_VisitTypedTree_C04115(gptr<void>(child));
        const uint32_t next = field<uint32_t>(object, 8);
        if (next != 0u)
            Game_VisitTypedTree_C04115(gptr<void>(next));
    }
}

// orig zettai 0x00201788, mugen-1 0x0021aea8, mugen-2 0x00203230, eigou-1 0x00227b10, eigou-2 0x0021bf18; cluster C04110
// descriptive name: visits the typed members of self (no effect of its own; Game_VisitTypedTree_C04115 has no stores). The first
// member pointer is always looked at; each following member only when the halfword in front of it in the listing (a count or flag at
// +0x74 / +0xCC on zettai and mugen-2, +0x80 / +0xD8 on mugen-1 and eigou-2, three of them on eigou-1) is not zero, read when its
// turn comes. The last visit is a tail call (j) in the listing.
void Game_VisitTypedMembers_C04110(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFirstMember = 0x50u;
        constexpr uint32_t kSecondFlag = 0x74u, kSecondMember = 0x80u;
        constexpr uint32_t kThirdFlag = 0xCCu, kThirdMember = 0xD8u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kFirstMember = 0x5Cu;
        constexpr uint32_t kSecondFlag = 0x80u, kSecondMember = 0x8Cu;
        constexpr uint32_t kThirdFlag = 0xD8u, kThirdMember = 0xE4u;
#else // EIGOU_1: one more flag / member pair (the listing has four sections)
        constexpr uint32_t kFirstMember = 0x5Cu;
        constexpr uint32_t kSecondFlag = 0x80u, kSecondMember = 0x8Cu;
        constexpr uint32_t kThirdFlag = 0xB0u, kThirdMember = 0xB8u;
        constexpr uint32_t kFourthFlag = 0xDCu, kFourthMember = 0xE8u;
#endif
    visitMember(self, kFirstMember);
    if (field<uint16_t>(self, kSecondFlag) != 0u)
        visitMember(self, kSecondMember);
    if (field<uint16_t>(self, kThirdFlag) != 0u)
        visitMember(self, kThirdMember);
#if GA2_DISC_IS(EIGOU_1)
    if (field<uint16_t>(self, kFourthFlag) != 0u)
        visitMember(self, kFourthMember);
#endif
}

// orig zettai 0x00287328, mugen-1 0x002a3538, mugen-2 0x00288e38, eigou-1 0x002b04a8, eigou-2 0x002a45b8; cluster C06321
// descriptive name: clears an ordered map (a red-black tree: node words parent +4, left +8, right +0xc; the header node H is the
// word +8 of self + 4, whose left link +8 is the first node; self + 0xc is the element count). Every node, in key order (the
// libstdc++ increment of the tree iterator), whose word +0x58 is not zero has that object released with C01793(object, 3); the walk
// stops when the cursor is the header again (the header word is read again after every step). Then, when the count is not zero
// (also when the tree turns out empty), the nodes are released with Common_ReleaseTreeNodes_C06334(self + 4, root) and the map is
// reset: count 0, H.left = H, H.parent = 0, H.right = H. All links are 32 bit words.
void Game_ClearOwnedObjectMap_C06321(gptr<void> self)
{
    const uint32_t tree = self.addr + 4u;
    const uint32_t header = field<uint32_t>(gptr<void>(tree), 4);
    uint32_t cursor = field<uint32_t>(gptr<void>(header), 8);
    if (cursor != header)
    {
        for (;;)
        {
            const uint32_t owned = field<uint32_t>(gptr<void>(cursor), 0x58);
            if (owned != 0u)
                C01793(gptr<void>(owned), 3u);
            const uint32_t right = field<uint32_t>(gptr<void>(cursor), 0xC);
            if (right != 0u)
            {
                // the next node is the leftmost of the right subtree
                cursor = right;
                for (uint32_t left = field<uint32_t>(gptr<void>(cursor), 8); left != 0u; left = field<uint32_t>(gptr<void>(cursor), 8))
                    cursor = left;
            }
            else
            {
                // up while this node is its parent's right child; then the parent unless that is the rightmost step's own header
                uint32_t parent = field<uint32_t>(gptr<void>(cursor), 4);
                if (cursor == field<uint32_t>(gptr<void>(parent), 0xC))
                {
                    do
                    {
                        cursor = parent;
                        parent = field<uint32_t>(gptr<void>(cursor), 4);
                    } while (cursor == field<uint32_t>(gptr<void>(parent), 0xC));
                }
                if (field<uint32_t>(gptr<void>(cursor), 0xC) != parent)
                    cursor = parent;
            }
            if (cursor == field<uint32_t>(gptr<void>(tree), 4))
                break;
        }
    }
    if (field<uint32_t>(gptr<void>(tree), 8) != 0u)
    {
        const uint32_t treeHeader = field<uint32_t>(gptr<void>(tree), 4);
        Common_ReleaseTreeNodes_C06334(widen(tree), widen(field<uint32_t>(gptr<void>(treeHeader), 4)));
        const uint32_t again = field<uint32_t>(gptr<void>(tree), 4);
        field<uint32_t>(gptr<void>(tree), 8) = 0u;
        field<uint32_t>(gptr<void>(again), 8) = again;
        const uint32_t third = field<uint32_t>(gptr<void>(tree), 4);
        field<uint32_t>(gptr<void>(third), 4) = 0u;
        const uint32_t last = field<uint32_t>(gptr<void>(tree), 4);
        field<uint32_t>(gptr<void>(last), 0xC) = last;
    }
}
GA2_END_DISC_NS
