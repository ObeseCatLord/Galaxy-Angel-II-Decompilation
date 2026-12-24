// t236: libdma's receive starts and the chain send that keeps the tag interrupt. Names are SDK symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The three functions share their body: the address (scratchpad addresses converted), the wait for the channel, MADR
    // unless it reads all ones, the quadword count, then CHCR rewritten as ((old & keep) | set). Frame 0x40: s0 +0,
    // s1 +0x10, s2 +0x20, ra +0x30.
    void start236(gptr<uint32_t> channel, uint32_t address, uint32_t count, uint32_t keep, uint32_t set)
    {
        ::ga2::GuestFrame frame(0x40u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x20u, w114::kS2);
        w114::save(frame, 0x10u, w114::kS1);
        w114::save(frame, 0x30u, w114::kRa);
        const uint32_t madr = Sce_DmaAddrFromScratchpad(address);
        (void)Sce_WaitDma_C05128(channel);
        const uint32_t ch = channel.addr;
        if (load<uint32_t>(ch + 0x10u) != 0xffffffffu)
            store<uint32_t>(ch + 0x10u, madr);
        const uint32_t chcr = load<uint32_t>(ch);
        store<uint32_t>(ch + 0x20u, count);
        store<uint32_t>(ch, (chcr & keep) | set);
    }
}

// orig zettai 0x00249028, mugen-1 0x00262c28, mugen-2 0x0024aad8, eigou-1 0x0026f9a0, eigou-2 0x00263c98; cluster C05137
// sceDmaSendI: starts a chain DMA from memory with the tag interrupt (CHCR mode, direction and start: 0x109).
void sceDmaSendI(gptr<uint32_t> channel, uint32_t address, uint32_t count)
{
    start236(channel, address, count, ~0xcu, 0x109u);
}

// orig zettai 0x002490e8, mugen-1 0x00262ce8, mugen-2 0x0024ab98, eigou-1 0x0026fa60, eigou-2 0x00263d58; cluster C05139
// sceDmaRecvN: starts a normal DMA to memory (direction bit cleared).
void sceDmaRecvN(gptr<uint32_t> channel, uint32_t address, uint32_t count)
{
    start236(channel, address, count, ~0xdu, 0x100u);
}

// orig zettai 0x00249168, mugen-1 0x00262d68, mugen-2 0x0024ac18, eigou-1 0x0026fae0, eigou-2 0x00263dd8; cluster C05140
// sceDmaRecvI: starts a DMA to memory in mode 2 (CHCR bit 3 set, direction bit cleared).
void sceDmaRecvI(gptr<uint32_t> channel, uint32_t address, uint32_t count)
{
    start236(channel, address, count, ~0xdu, 0x108u);
}
GA2_END_DISC_NS
