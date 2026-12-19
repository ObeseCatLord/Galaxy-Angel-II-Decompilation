// t129, sce: C06021 (seconds and microseconds to ticks of the 147456000 Hz bus clock).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x27a808, mugen-1 0x296408, mugen-2 0x27c2c8, eigou-1 0x2a3188, eigou-2 0x297488; cluster C06021
// Descriptive name (the inverse of Sce_SplitBusClockTicks_C06020): seconds * 0x8ca0000 (the unsigned 64 bit product of the low
// word, multu1) plus microseconds * 0x8ca0000 (multu) divided by 1000000 with Libgcc_udivdi3. Only the low words of both
// arguments are multiplied. Frame 0x20: s0 at 0, ra at 0x10.
uint64_t Sce_SecUsecToBusClockTicks_C06021(uint64_t seconds, uint64_t microseconds)
{
    constexpr uint64_t kBusClock = 0x08CA0000u;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint64_t wholeSeconds = static_cast<uint64_t>(static_cast<uint32_t>(seconds)) * kBusClock;
    const uint64_t scaled = static_cast<uint64_t>(static_cast<uint32_t>(microseconds)) * kBusClock;
    return wholeSeconds + Libgcc_udivdi3(scaled, 1000000u);
}
GA2_END_DISC_NS
