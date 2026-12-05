// Copies of static quadword blocks into the Axl packet (N6 group P, fast-path natives). C04596 is Axl_AllocPacketQwords
// written inline (cursor, the 0xffff quadword limit, close and flip on overflow) followed by a tail call of the C library's
// memcpy: it declines when the allocation would (ga2/axl_packet.h; the original asserts in the close and spins in the flip).
// The two callers hand it a block of floats (the matrices of the Axl state) and its quadword count.
#include "ga2gen.h"

#include "ga2/axl_packet.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // C04596's shape: the packet allocation of `qwords` quadwords, then memcpy(dst, src, qwords * 16); result the destination.
    uint32_t copyQwordsBody(uint32_t src, int32_t qwords)
    {
        const uint32_t dst = axlpacket::allocBody(qwords);
        return Libc_memcpy(gptr<void>(dst), gptr<const void>(src), static_cast<uint32_t>(qwords) << 4).addr;
    }
} // namespace

// orig zettai 0x002248f0, mugen-1 0x0023e348, mugen-2 0x002263a0, eigou-1 0x0024b048, eigou-2 0x0023f3b8; cluster 4596
// Reserves `qwords` quadwords in the open packet (closing it and flipping the buffer when it would exceed 0xffff quadwords or
// none is open, as Axl_AllocPacketQwords) and copies them from src. Result: the address of the copy (memcpy's result).
gptr<void> Axl_CopyToPacket(gptr<void> src, int32_t qwords)
{
    if (const char *why = axlpacket::allocDeclines(qwords))
        ::ga2::decline(why);
    return gptr<void>(copyQwordsBody(src.addr, qwords));
}

// orig zettai 0x00232f10, mugen-1 0x0024c970, mugen-2 0x002349c0, eigou-1 0x00259670, eigou-2 0x0024d9e0; cluster 4790
// Axl_CopyToPacket of the float block at zettai 0x2cf690 (the 0x60 bytes C04771/C04787 fill), 6 quadwords; tail call.
gptr<void> Axl_CopyFloatBlock6ToPacket()
{
    if (const char *why = axlpacket::allocDeclines(6))
        ::ga2::decline(why);
    return gptr<void>(copyQwordsBody(kData_FloatBlock_2cf690, 6));
}

// orig zettai 0x002334c0, mugen-1 0x0024cf20, mugen-2 0x00234f70, eigou-1 0x00259c20, eigou-2 0x0024df90; cluster 4803
// Axl_CopyToPacket of the float block at zettai 0x2cf4e0, 3 quadwords; tail call.
gptr<void> Axl_CopyFloatBlock3ToPacket()
{
    if (const char *why = axlpacket::allocDeclines(3))
        ::ga2::decline(why);
    return gptr<void>(copyQwordsBody(kData_FloatBlock_2cf4e0, 3));
}

GA2_END_DISC_NS
