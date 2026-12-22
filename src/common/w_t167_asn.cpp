// Wave t167, common (asn/asn_vm.c): releases every node of a circular list and the block each node owns.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t load167(uint32_t address) { return ::ga2::load<uint32_t>(address); }

    // The loop both functions share. The list head is at self + 0x34; a node is {next, previous, block}. Each turn unlinks
    // the head's successor, frees its block and then the node, and reads the successor again.
    void releaseNodes(uint32_t self)
    {
        const uint32_t head = self + 0x34u;
        for (uint32_t node = load167(head); node != head; node = load167(head))
        {
            const uint32_t next = load167(node);
            ::ga2::store<uint32_t>(load167(node + 4u), next);
            const uint32_t after = load167(node);
            ::ga2::store<uint32_t>(after + 4u, load167(node + 4u));
            (void)Asn_FreeBlock_C04487(::ga2::gptr<void>(load167(node + 8u)));
            (void)Asn_FreeBlock_C04487(::ga2::gptr<void>(node));
        }
    }
}

// orig mugen-1 0x23a9f0, eigou-1 0x2476f0, eigou-2 0x23ba60; cluster C04520
// descriptive name (string asn/asn_vm.c): releases all nodes of the list at self+0x34. The calls also load a file string
// and a line (0x2a6, 0x2a7) into a1/a2, which C04487 does not read.
void Asn_ReleaseAllNodes_C04520(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
    releaseNodes(self.addr);
}

// orig zettai 0x220fb8, mugen-2 0x222a68; cluster C07249
// descriptive name (asn/asn_vm.c, link order): the form of C04520 on the discs whose calls pass no file and line.
void Asn_ReleaseAllNodes_C07249(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x18, w114::kRa);
    releaseNodes(self.addr);
}
GA2_END_DISC_NS
