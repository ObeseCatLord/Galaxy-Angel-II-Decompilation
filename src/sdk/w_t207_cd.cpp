// t207: two helpers of the CD stream.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    constexpr uint32_t kCdStBytes207 = 0x28010u;
}

// orig zettai 0x247088, mugen-1 0x260c88, mugen-2 0x248b38, eigou-1 0x26d9c8, eigou-2 0x261cf8; cluster C05107
// descriptive name: the stream status of sceCdStStat while the word at +0 is zero (a tail call), else 0.
int32_t Sce_CdStreamStatIfOwned_C05107(gptr<void> self)
{
    if (load<uint32_t>(self.addr) != 0u)
        return 0;
    return sceCdStStat();
}

// orig zettai 0x247340, mugen-1 0x260f40, mugen-2 0x248df0, eigou-1 0x26dc98, eigou-2 0x261fb0; cluster C05110
// descriptive name: starts the CD stream at sector `lbn` into an IOP buffer of 0x50 sectors: clears the record's first
// word, returns 0 when the drive status is 1, else records the buffer (+0x2C), the sector (+8) and the second value
// (+4, +0xC), calls sceCdStInit and sceCdStStart (mode bytes 0, 0, 0 from the frame) and returns 1.
// The bank count given to sceCdStInit is 5 (set after the allocation on every disc). eigou-1 alone reuses the IOP buffer
// named by its global word when that is non-zero, and allocates 0x28100 bytes otherwise.
int32_t Sce_CdStreamStart_C05110(gptr<void> self, uint32_t lbn, uint32_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    store<uint32_t>(kData_Word_CdStReady_t207, 0u);
    store<uint32_t>(self.addr, 0u);
    if (sceCdStatus() == 1)
        return 0;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t kept = load<uint32_t>(kData_Word_CdStBuffer_t207);
    if (kept != 0u)
        store<uint32_t>(self.addr + 0x2cu, kept);
    else
        store<uint32_t>(self.addr + 0x2cu, sceSifAllocIopHeap_C05928(0x28100u));
    const uint32_t buffer = load<uint32_t>(self.addr + 0x2cu);
#else
    const uint32_t buffer = sceSifAllocIopHeap_C05928(kCdStBytes207);
    store<uint32_t>(self.addr + 0x2cu, buffer);
#endif
    (void)sceCdStInit(0x50u, 5u, ((buffer + 0xfu) >> 4) << 4);
    store<uint32_t>(self.addr + 8u, lbn);
    store<uint32_t>(self.addr + 4u, value);
    store<uint32_t>(self.addr + 0xcu, value);
    store<uint8_t>(sp, 0u);
    store<uint8_t>(sp + 1u, 0u);
    store<uint8_t>(sp + 2u, 0u);
    (void)sceCdStStart(lbn, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sp))));
    return 1;
}
GA2_END_DISC_NS
