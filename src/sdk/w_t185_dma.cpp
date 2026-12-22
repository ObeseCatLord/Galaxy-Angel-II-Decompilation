// sceDmaSend (t185). Name from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x248f48, mugen-1 0x262b48, mugen-2 0x24a9f8, eigou-1 0x26f8c0, eigou-2 0x263bb8; cluster C05135
// Starts a chain-mode transfer on a DMA channel: converts the address, waits for the channel, sets TADR (+0x30) unless it
// reads all ones, clears QWC (+0x20) and writes CHCR with DIR = 1, MOD = chain and STR. Returns the CHCR value written.
uint32_t sceDmaSend(gptr<void> channel, uint32_t address)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t c = channel.addr;
    const uint32_t tag = Sce_DmaAddrFromScratchpad(address);
    (void)Sce_WaitDma_C05128(gptr<uint32_t>(c));
    if (::ga2::load<uint32_t>(c + 0x30u) != 0xffffffffu)
        ::ga2::store<uint32_t>(c + 0x30u, tag);
    const uint32_t control = ::ga2::load<uint32_t>(c);
    ::ga2::store<uint32_t>(c + 0x20u, 0u);
    const uint32_t value = (control & 0xfffffff3u) | 0x105u;
    ::ga2::store<uint32_t>(c, value);
    return value;
}
GA2_END_DISC_NS
