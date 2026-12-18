// Wave t112, common: the clear of the node tree whose release walk is C06157 (Common_ReleaseTreeNodes_C06157, w_t84_repalloc_trees.cpp):
// C06147 first destroys the payload object of every node in a walk that starts at the header's word +8, then releases the nodes.
// The payload destructors are an indirect call (ga2::call<Signature>), so the native builds the original's 0x90 byte frame. The
// original keeps its iterators in locals of that frame (sp + 0x0..0x50: the walk position, copies of it and the end marker); no
// callee can see them, so the native keeps them in variables and stores only the saved registers. Every disc has the same
// listing apart from the address of C06157.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
    using ::ga2::store;

    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }

    uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x002814e0, mugen-1 0x0029d040, mugen-2 0x00282fa0, eigou-1 0x002a9dc0, eigou-2 0x0029e0c0; cluster C06147
// Descriptive name: `self` + 4 is a tree object: its word +4 is the header node (the node's words: +4 parent, +8 and +0xc the
// two child links, the payload pointer at +0x58) and the word at self + 0xc a node count. The walk starts at the node in the header's
// word +8 and visits until it is back at the header (read again after each step): a node's payload object, when not 0, is destroyed
// through its table (word at payload + 8, + 8: halfword adjustment, function at +4) called with (payload + adjustment, 3). The next
// node is the deepest node at the end of the +8 links below the child at +0xc, or, without that child, the first ancestor reached from
// the other side (the usual tree step, first iteration separate). When the count is not 0 the nodes are released by C06157(self + 4,
// the header's word +4) and the tree is reset: count 0, the header's words +8 and +0xc point at the header, its word +4 is 0.
// Frame 0x90: s0 +0x60, s1 +0x68, s2 +0x70, s3 +0x78, ra +0x80. Returns nothing.
void Common_DestroyTreePayloads_C06147(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x90u);
    store<uint64_t>(frame.addr() + 0x60u, reg(16u));
    store<uint64_t>(frame.addr() + 0x68u, reg(17u));
    store<uint64_t>(frame.addr() + 0x70u, reg(18u));
    store<uint64_t>(frame.addr() + 0x78u, reg(19u));
    store<uint64_t>(frame.addr() + 0x80u, reg(31u));
    const uint32_t tree = self.addr + 4u; // s0
    const uint32_t header = at<uint32_t>(tree + 4u);
    (void)at<uint32_t>(header + 8u); // the first of the two reads of the header's +8 word (stored to a local, then read again)
    uint32_t node = at<uint32_t>(header + 8u);
    if (node != header)
    {
        for (;;)
        {
            const uint32_t payload = at<uint32_t>(node + 0x58u);
            if (payload != 0u)
            {
                const uint32_t table = at<uint32_t>(payload + 8u) + 8u;
                const uint32_t adjusted = payload + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
                ::ga2::call<void(gptr<void>, int32_t)>(at<uint32_t>(table + 4u), gptr<void>(adjusted), 3);
            }
            const uint32_t child = at<uint32_t>(node + 0xcu);
            if (child != 0u)
            {
                node = child;
                while (at<uint32_t>(node + 8u) != 0u)
                    node = at<uint32_t>(node + 8u);
            }
            else
            {
                uint32_t parent = at<uint32_t>(node + 4u);
                if (node == at<uint32_t>(parent + 0xcu))
                {
                    node = parent;
                    uint32_t below = parent;
                    parent = at<uint32_t>(parent + 4u);
                    while (below == at<uint32_t>(parent + 0xcu))
                    {
                        node = parent;
                        below = parent;
                        parent = at<uint32_t>(parent + 4u);
                    }
                    if (at<uint32_t>(below + 0xcu) != parent)
                        node = parent;
                }
                else if (at<uint32_t>(node + 0xcu) != parent)
                {
                    node = parent;
                }
            }
            if (node == at<uint32_t>(tree + 4u))
                break;
        }
    }
    if (at<uint32_t>(tree + 8u) != 0u)
    {
        const uint32_t root = at<uint32_t>(at<uint32_t>(tree + 4u) + 4u);
        Common_ReleaseTreeNodes_C06157(sx(tree), sx(root));
        at<uint32_t>(tree + 8u) = 0u;
        const uint32_t first = at<uint32_t>(tree + 4u);
        at<uint32_t>(first + 8u) = first;
        const uint32_t second = at<uint32_t>(tree + 4u);
        at<uint32_t>(second + 4u) = 0u;
        const uint32_t third = at<uint32_t>(tree + 4u);
        at<uint32_t>(third + 0xcu) = third;
    }
}

GA2_END_DISC_NS
