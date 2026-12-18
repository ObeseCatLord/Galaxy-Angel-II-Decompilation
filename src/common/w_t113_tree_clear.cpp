// Wave t113, common: C06148 and C06322, two copies of the clear routine of an ordered tree container (a std::map / set of the
// program's STL, nodes: parent +4, left +8, right +0xC, the mapped object pointer at +0x58; container: header node pointer at
// +4 of the member at +4, element count at +8 of it). They differ in the offset of the vtable pointer inside the mapped object
// (+4 / +0x10) and in the node release function they call (C06159 / C06333). The walk is the SGI _Rb_tree_increment step
// (right subtree's leftmost node, else climb while the node is a right child); every virtual call is a jalr (ga2::call).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    uint64_t widen(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The shared body. vtableOffset: where the mapped object keeps its vtable pointer; release: the callee of the tail.
    // The frame (0x90 bytes) holds the iterator temporaries (words at 0, 0x10, 0x20, 0x30, 0x40, 0x50: dead stack, not
    // written here) and the saved s0 +0x60, s1 +0x68, s2 +0x70, s3 +0x78 and ra +0x80.
    template <uint32_t vtableOffset, void (*release)(uint64_t, uint64_t)>
    void clearTree(gptr<void> self)
    {
        ::ga2::GuestFrame frame(0x90u);
        ::ga2::store<uint64_t>(frame.addr() + 0x60u, gpr(16));
        ::ga2::store<uint64_t>(frame.addr() + 0x68u, gpr(17));
        ::ga2::store<uint64_t>(frame.addr() + 0x70u, gpr(18));
        ::ga2::store<uint64_t>(frame.addr() + 0x78u, gpr(19));
        ::ga2::store<uint64_t>(frame.addr() + 0x80u, gpr(31));
        const uint32_t tree = self.addr + 4u;
        const uint32_t header = word(tree, 4);
        uint32_t node = word(header, 8); // the leftmost node
        if (node != header)
        {
            do
            {
                const uint32_t object = word(node, 0x58);
                if (object != 0u)
                {
                    const uint32_t entry = word(object, vtableOffset) + 8u;
                    const int32_t adjust = static_cast<int32_t>(field<int16_t>(gptr<void>(entry), 0));
                    const uint32_t function = word(entry, 4);
                    // a0 = object + the entry's halfword, a1 = 3, a2 = the object (the register the original loaded the pointer into)
                    ::ga2::call<void(gptr<void>, uint32_t, gptr<void>)>(function, gptr<void>(object + static_cast<uint32_t>(adjust)), 3u,
                                                                        gptr<void>(object));
                }
                const uint32_t right = word(node, 0xC);
                if (right != 0u)
                {
                    node = right;
                    for (uint32_t left = word(node, 8); left != 0u; left = word(node, 8))
                        node = left;
                }
                else
                {
                    uint32_t parent = word(node, 4);
                    while (node == word(parent, 0xC))
                    {
                        node = parent;
                        parent = word(parent, 4);
                    }
                    if (word(node, 0xC) != parent)
                        node = parent;
                }
            } while (node != word(tree, 4));
        }
        if (word(tree, 8) == 0u)
            return;
        release(widen(tree), widen(word(word(tree, 4), 4)));
        field<uint32_t>(gptr<void>(tree), 8) = 0u;
        field<uint32_t>(gptr<void>(word(tree, 4)), 8) = word(tree, 4);
        field<uint32_t>(gptr<void>(word(tree, 4)), 4) = 0u;
        field<uint32_t>(gptr<void>(word(tree, 4)), 0xC) = word(tree, 4);
    }
}

// orig zettai 0x00281678, mugen-1 0x0029d1d8, mugen-2 0x00283138, eigou-1 0x002a9f58, eigou-2 0x0029e258; cluster C06148
// Clears the tree container at self + 4 (see the file header): the mapped object of every node (in order) is released through
// its virtual function at the vtable (+4 of the object) entry +8 with the flag 3, then, when the count (+8) is not zero, the
// nodes are released (C06159 on the container and the root) and the header is reset (count 0, left and right to itself, root 0).
void Common_ClearTreeOfObjects_C06148(gptr<void> self)
{
    clearTree<4u, &Common_ReleaseTreeNodes_C06159>(self);
}

// orig zettai 0x002874b0, mugen-1 0x002a36c0, mugen-2 0x00288fc0, eigou-1 0x002b0630, eigou-2 0x002a4740; cluster C06322
// The same with the vtable pointer at +0x10 of the mapped object and the node release C06333.
void Common_ClearTreeOfObjects_C06322(gptr<void> self)
{
    clearTree<0x10u, &Common_ReleaseTreeNodes_C06333>(self);
}

GA2_END_DISC_NS
