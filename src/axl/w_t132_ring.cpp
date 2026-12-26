// Wave t132, axl: a ring-block registration wrapper (C04528).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00221720, mugen-1 0x0023b178, mugen-2 0x002231d0, eigou-1 0x00247e78, eigou-2 0x0023c1e8; cluster C04528
// Descriptive name: allocates a ring node with Axl_AddRingNode_C04524(self, kind, size + 0x20) and, when a node came back, turns its
// payload (node + 0x10) into a one-element list head: head +0 and +4 (node +0x10, +0x14) point at the head, the count (node +0x18)
// is 0; the node (node +0x1c) is chained in front of the list at self + 0x20 (its old first node), self + 0x20 becomes the node,
// the node's halfword +8 gets bits 0 and 1 set, and self + 0x24 (the last node) is set to the node when it was empty. Frame 0x10:
// s0 +0 (self), ra +8; v0 retains the allocated node or null.
void Axl_AddListedRingNode_C04528(::ga2::gptr<void> self, uint32_t kind, uint32_t size)
{
    using ::ga2::field;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    const ::ga2::gptr<void> node = Axl_AddRingNode_C04524(self, kind, size + 0x20u);
    if (node.addr != 0u)
    {
        const uint32_t head = node.addr + 0x10u;
        field<uint32_t>(node, 0x10u) = head;
        field<uint32_t>(node, 0x14u) = head;
        field<uint32_t>(node, 0x18u) = 0u;
        const uint16_t flags = field<uint16_t>(node, 0x08u);
        field<uint32_t>(node, 0x1cu) = field<uint32_t>(self, 0x20u);
        field<uint32_t>(self, 0x20u) = node.addr;
        const uint32_t last = field<uint32_t>(self, 0x24u);
        field<uint16_t>(node, 0x08u) = static_cast<uint16_t>(flags | 3u);
        if (last == 0u)
            field<uint32_t>(self, 0x24u) = node.addr;
    }
    // Both record writers consume v0 immediately after this call.
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node.addr))));
}

GA2_END_DISC_NS
