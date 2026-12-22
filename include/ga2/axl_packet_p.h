#pragma once
// The GS register list packet (header quadword, then the register writes) as the natives that write one share it: plain
// functions (not registered natives); the definitions are in src/axl/n6p_adlist.cpp.
#include "ga2/disc.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace axlpacket_p
{
    // The packet body: the header quadword, then the n quadwords at the guest pointer `src` (lq: the address is aligned down).
    void adListBody(uint32_t src, int32_t n);
    // The same with the quadwords in host memory (pairs[i][0] = low doubleword, pairs[i][1] = high doubleword).
    void adListBodyHost(const uint64_t (*pairs)[2], int32_t n);
} // namespace axlpacket_p
GA2_END_DISC_NS
