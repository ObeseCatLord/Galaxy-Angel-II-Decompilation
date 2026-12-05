#pragma once
// Helpers shared by the N6 group P fast-path natives that call the Axl packet functions (ga2/axl_packet.h). They are plain
// functions (not registered natives); the definitions are in src/axl/n6p_adlist.cpp. Every predicate is pure (it reads guest
// memory, writes nothing) and is evaluated before the first effect of the function that uses it.
#include "ga2/disc.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace axlpacket_p
{
    // True when the `bytes` bytes at `address` may overlap the packet state: the 0x70 bytes at kData_StateBlock_7f8d20
    // (the double buffer rows, the current row, the flip counter and the packet words at +0x60..+0x6f). Addresses that are
    // scratchpad or hardware are never RAM and never overlap.
    bool touchesPacketState(uint32_t address, uint64_t bytes);

    // True when the `bytes` bytes at `address` may be written by Axl_FlipPacketBuffer / the close inside it: the packet state,
    // the accumulator slots Axl_AdvanceAccumSlot clears and the tag quadword the close stores (when it stores one).
    bool touchesFlipWrites(uint32_t address, uint64_t bytes);

    // The value Axl_FlipPacketBuffer returns and leaves at +0x4 of the packet words, computed without writing: only valid
    // when axlpacket::flipDeclines() is null.
    uint32_t flipResult();

    // Axl_FlipPacketBuffer followed by `bytes` bytes written at its result (a stack of stores or a memcpy) and
    // Axl_SetPacketBase: null when the call sequence cannot decline. Declines when the flip declines, when the result (what
    // the base assert tests) is 0, or when the stores may overlap the packet state (they could change +0x4 before the assert).
    const char *flipFillDeclines(uint64_t bytes);

    // Axl_AllocPacketQwords(n + 1) of the register-list packet (header quadword + n quadwords), C04620's shape.
    const char *adListDeclines(int32_t n);
    // The packet body: the header quadword, then the n quadwords at the guest pointer `src` (lq: the address is aligned down).
    void adListBody(uint32_t src, int32_t n);
    // The same with the quadwords in host memory (pairs[i][0] = low doubleword, pairs[i][1] = high doubleword).
    void adListBodyHost(const uint64_t (*pairs)[2], int32_t n);
} // namespace axlpacket_p
GA2_END_DISC_NS
