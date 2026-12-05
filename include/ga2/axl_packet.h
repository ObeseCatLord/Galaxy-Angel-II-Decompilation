#pragma once
// The Axl library's double-buffered DMA packet (N6, src/axl/n6p_packet.cpp): the fast-path natives that build it, as
// non-declining bodies and side-effect-free predicates for other fast-path natives.
//
// The registered functions (Axl_ClosePacket, Axl_FlipPacketBuffer, Axl_SetPacketBase, Axl_AllocPacketQwords) are
// fast-path natives: they decline (ga2::decline) when the original would reach its assert handler (C05648 and a
// `break`: a guest breakpoint exception) or spin on a DMA-busy word. Another native may not call them by name (thunkgen
// refuses it: a decline after its own side effects could not fall back); it calls the bodies below after testing the
// matching predicate (nullptr: no decline; else the reason) *at a point where nothing has been written yet* (a caller that writes first must show that its
// writes cannot change what the predicate reads, or decline on any overlap). A body assumes its predicate was false.
#include "ga2/disc.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace axlpacket
{
    // C04597: would Axl_ClosePacket decline now?
    const char *closeDeclines();
    void closeBody();
    // C04577
    const char *flipDeclines();
    uint32_t flipBody();
    // C04594
    const char *setBaseDeclines();
    void setBaseBody(uint32_t base);
    // C04595: room for `qwords` quadwords; returns their address
    const char *allocDeclines(int32_t qwords);
    uint32_t allocBody(int32_t qwords);
    // Does a 16-byte store at `address` (sq: address & ~15) touch any byte of [lo, hi)? RAM views alias; a special
    // address (scratchpad, hardware) never touches RAM. Fast-path predicates decline on any overlap they cannot model.
    bool quadTouches(uint32_t address, uint32_t lo, uint32_t hi);
} // namespace axlpacket
GA2_END_DISC_NS
