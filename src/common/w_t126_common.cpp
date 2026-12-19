// Wave t126, common: node list and node tree walks that queue every node (C06101, C06102) and a vtable thunk (C05575).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

namespace
{
    uint64_t reg(unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); }
    // lw / addu / addiu results as the registers hold them: the 32-bit value sign-extended.
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // C06102's body with the registers the original would hold in its callee-saved registers and ra: a recursive call is a
    // jal from inside the function, so the child frame holds the parent's s0 .. s3 and the return address after the jal.
    void queueTree(uint64_t a0, uint64_t a1, uint32_t a2, uint64_t s0In, uint64_t s1In, uint64_t s2In, uint64_t s3In, uint64_t raIn)
    {
        ::ga2::GuestFrame frame(0x30u);
        ::ga2::store<uint64_t>(frame.addr() + 8u, s1In);
        ::ga2::store<uint64_t>(frame.addr() + 0x10u, s2In);
        ::ga2::store<uint64_t>(frame.addr() + 0x18u, s3In);
        ::ga2::store<uint64_t>(frame.addr(), s0In);
        ::ga2::store<uint64_t>(frame.addr() + 0x20u, raIn);
        uint32_t child = ::ga2::field<uint32_t>(::ga2::gptr<void>(a2), 0x10u); // s0
        while (child != 0u)
        {
            queueTree(a0, a1, child, widen(child), a1, a0, widen(a2), static_cast<uint64_t>(kAddr_Common_QueueNodeTree_C06102) + 0x3cu);
            child = ::ga2::field<uint32_t>(::ga2::gptr<void>(child), 0u);
        }
        (void)Common_QueueWord30HandleNode_C00089(::ga2::gptr<void>(a2));
    }
}

// orig zettai 0x27e5a8, mugen-1 0x29a108, mugen-2 0x280068, eigou-1 0x2a6e88, eigou-2 0x29b188; cluster C06101
// Descriptive name. Self holds an array of 12 byte entries from +0x30 whose first word is the head of an intrusive list (the
// list link of a node is at node + 0x1c, 0 ends the list; a link word is the node address + 0x1c). For the entries first ..
// last - 1 (whole registers, signed compare; the count is the low word of last - first) every node of the list is passed to
// Common_QueueWord30HandleNode_C00089 in list order; the next link is read after the call. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
void Common_QueueNodeListsInRange_C06101(::ga2::gptr<void> self, uint64_t unk_a1, int64_t first, int64_t last)
{
    (void)unk_a1;
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr() + 8u, reg(17u));
    ::ga2::store<uint64_t>(frame.addr(), reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, reg(31u));
    if (!(first < last))
        return;
    int32_t count = static_cast<int32_t>(static_cast<uint32_t>(last) - static_cast<uint32_t>(first)); // s1
    const uint32_t offset = static_cast<uint32_t>(first) * 3u << 2;                                  // sll / addu / sll
    uint32_t entry = offset + self.addr + 0x30u;                                                       // s2
    do
    {
        uint32_t link = ::ga2::at<uint32_t>(entry);
        uint32_t node = link != 0u ? link - 0x1cu : 0u; // s0
        while (node != 0u)
        {
            (void)Common_QueueWord30HandleNode_C00089(::ga2::gptr<void>(node));
            link = ::ga2::at<uint32_t>(node + 0x1cu);
            node = link != 0u ? link - 0x1cu : 0u;
        }
        --count;
        entry += 0xcu;
    } while (count != 0);
}

// orig zettai 0x27e648, mugen-1 0x29a1a8, mugen-2 0x280108, eigou-1 0x2a6f28, eigou-2 0x29b228; cluster C06102
// Descriptive name. Node a2 has a chain of children: the first at +0x10, each next one at +0. Every child is handled first
// (recursively, the same a0 / a1), then the node itself goes to Common_QueueWord30HandleNode_C00089 (post-order). The next
// sibling is read after the recursive call. Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20 (a child's frame holds the
// parent's s0 .. s3 and the address after the jal).
void Common_QueueNodeTree_C06102(uint64_t unk_a0, uint64_t unk_a1, ::ga2::gptr<void> node)
{
    queueTree(unk_a0, unk_a1, node.addr, reg(16u), reg(17u), reg(18u), reg(19u), reg(31u));
}

// orig zettai 0x262f70, mugen-1 0x27eb78, mugen-2 0x264a20, eigou-1 0x28b8f8, eigou-2 0x27fbe8; cluster C05575
// Descriptive name. Self + 4 holds a table pointer; its entry at +0x10 is {halfword this-adjust, function word}. Calls the
// function (jalr, ga2::call) with (self + adjust, 6, a1, a2, &locals) where locals is the three zeroed words at the frame base
// (t0 = sp). A nonzero result (the whole register) gives 0; otherwise the first local is stored to *out (a3) and the result
// is 1 when the second local is at least 6 (signed). Frame 0x20: locals +0 .. +8, s0 +0x10, ra +0x18.
int32_t Common_CallEntry0x10WithLocals_C05575(::ga2::gptr<void> self, uint64_t a1, uint64_t a2, ::ga2::gptr<void> out)
{
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, reg(31u));
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    ::ga2::store<uint32_t>(frame.addr() + 4u, 0u);
    ::ga2::store<uint32_t>(frame.addr() + 8u, 0u);
    const uint32_t entry = ::ga2::field<uint32_t>(self, 4u) + 0x10u;
    const int32_t adjust = static_cast<int16_t>(::ga2::at<uint16_t>(entry));
    const uint32_t function = ::ga2::at<uint32_t>(entry + 4u);
    const uint64_t result = ::ga2::call<uint64_t(::ga2::gptr<void>, uint64_t, uint64_t, uint64_t, ::ga2::gptr<void>)>(
        function, ::ga2::gptr<void>(self.addr + static_cast<uint32_t>(adjust)), 6u, a1, a2, ::ga2::gptr<void>(frame.addr()));
    if (result != 0u)
        return 0;
    ::ga2::at<uint32_t>(out.addr) = ::ga2::at<uint32_t>(frame.addr());
    return static_cast<int32_t>(::ga2::at<int32_t>(frame.addr() + 4u) >= 6);
}

GA2_END_DISC_NS
