// Small routines of the SDK library code (N4, group C): the packet buffer (a write pointer, a base, a tag pointer and a
// scratch word at +0 .. +0xc, with DMA tags written to the buffer), an address conversion, a 64-byte copy and the RPC
// status check. Names are descriptive except sceSifCheckStatRpc (SDK name).
#include "ga2gen.h"

#include "ga2/data_addr_n4_c.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x00248bb8, mugen-1 0x002627b8, mugen-2 0x0024a668, eigou-1 0x0026f530, eigou-2 0x00263828; cluster 5130
// An address whose top nibble is 7 (scratchpad, 0x7xxxxxxx) becomes 0x80000000 | (addr & 0x0fffffff), the form a DMA tag
// uses for the scratchpad; any other value is returned as it is.
uint32_t Sce_DmaAddrFromScratchpad(uint32_t addr)
{
    if ((addr >> 28) == 7u)
        return (addr & 0x0fffffffu) | 0x80000000u;
    return addr;
}

// orig zettai 0x00248c18, mugen-1 0x00262818, mugen-2 0x0024a6c8, eigou-1 0x0026f590, eigou-2 0x00263888; cluster 5132
// Word idx of a table of ten words; 0 for idx 10 and above (unsigned).
uint32_t Sce_GetTable10Word(uint32_t idx)
{
    if (!(idx < 10u))
        return 0u;
    return ::ga2::load<uint32_t>(kData_SceTable10 + idx * 4u);
}

// orig zettai 0x002495c8, mugen-1 0x002631c8, mugen-2 0x0024b078, eigou-1 0x0026ff40, eigou-2 0x00264238; cluster 5156
// Copies 64 bytes as four quadwords (lq / sq: the low four bits of the addresses are ignored; all four are read before
// any is written).
void Sce_Copy64Bytes(gptr<void> dstp, gptr<void> srcp)
{
    const uint32_t dst = dstp.addr;
    const uint32_t src = srcp.addr;
    uint64_t q[8];
    for (int i = 0; i < 4; ++i)
    {
        const uint32_t a = (src + 0x10u * i) & ~0xfu;
        q[2 * i] = ::ga2::load<uint64_t>(a);
        q[2 * i + 1] = ::ga2::load<uint64_t>(a + 8);
    }
    for (int i = 0; i < 4; ++i)
    {
        const uint32_t a = (dst + 0x10u * i) & ~0xfu;
        ::ga2::store<uint64_t>(a, q[2 * i]);
        ::ga2::store<uint64_t>(a + 8, q[2 * i + 1]);
    }
}

// orig zettai 0x0024b780, mugen-1 0x00265380, mugen-2 0x0024d230, eigou-1 0x002720f8, eigou-2 0x002663f0; cluster 5193
// Packet init: write pointer and base are both base, the tag pointer is cleared.
void Sce_Packet_Init(gptr<void> pk, uint32_t base)
{
    field<uint32_t>(pk, 0) = base;
    field<uint32_t>(pk, 8) = 0;
    field<uint32_t>(pk, 4) = base;
}

// orig zettai 0x0024b790, mugen-1 0x00265390, mugen-2 0x0024d240, eigou-1 0x00272108, eigou-2 0x00266400; cluster 5194
// Packet reset: the write pointer goes back to the base and the tag pointer is cleared. Returns the base (v0 as the
// original leaves it).
uint32_t Sce_Packet_Reset(gptr<void> pk)
{
    const uint32_t base = field<uint32_t>(pk, 4);
    field<uint32_t>(pk, 8) = 0;
    field<uint32_t>(pk, 0) = base;
    return base;
}

// orig zettai 0x0024b7a0, mugen-1 0x002653a0, mugen-2 0x0024d250, eigou-1 0x00272118, eigou-2 0x00266410; cluster 5195
// Pads the write pointer up to a quadword boundary with zero words (the loop tests bits 2 and 3 only). When a tag is
// open (pointer at +8) its first word is increased by the quadword count from the tag to the write pointer minus one.
// Clears the tag pointer, stores the write pointer and returns it.
uint32_t Sce_Packet_AlignQw(gptr<void> pk)
{
    uint32_t wp = field<uint32_t>(pk, 0);
    const uint32_t tag = field<uint32_t>(pk, 8);
    while ((wp & 0xcu) != 0u)
    {
        ::ga2::store<uint32_t>(wp, 0u);
        wp += 4u;
    }
    if (tag != 0u)
    {
        const uint32_t w = ::ga2::load<uint32_t>(tag);
        const int32_t qw = (static_cast<int32_t>(wp - tag)) >> 4;
        ::ga2::store<uint32_t>(tag, w + static_cast<uint32_t>(qw - 1));
    }
    field<uint32_t>(pk, 8) = 0;
    field<uint32_t>(pk, 0) = wp;
    return wp;
}

// orig zettai 0x0024b7f8, mugen-1 0x002653f8, mugen-2 0x0024d2a8, eigou-1 0x00272170, eigou-2 0x00266468; cluster 5196
// Opens a tag: aligns the packet (Sce_Packet_AlignQw), makes the aligned position the tag pointer at +8, writes the tag's
// two words there (first word: tagBits | 0x10000000, second: 0), advances the write pointer by 8, clears +0xc and
// returns the new write pointer.
uint32_t Sce_Packet_OpenTag(gptr<void> pk, uint32_t tagBits)
{
    const uint32_t aligned = Sce_Packet_AlignQw(pk);
    uint32_t p = field<uint32_t>(pk, 0);
    const uint32_t s0 = tagBits | 0x10000000u;
    field<uint32_t>(pk, 8) = aligned;
    ::ga2::store<uint32_t>(p, s0);
    p += 4u;
    field<uint32_t>(pk, 0xc) = 0;
    const uint32_t v0 = p + 4u;
    field<uint32_t>(pk, 0) = v0;
    ::ga2::store<uint32_t>(p, 0u);
    return v0;
}

// orig zettai 0x00273630, mugen-1 0x0028f230, mugen-2 0x002750f0, eigou-1 0x0029bfb0, eigou-2 0x002902b0; cluster 5876
// sceSifCheckStatRpc: 1 when the client data has a server (pointer at +0), the word at +4 equals the word at +0x18 of the
// server and bit 0 of the word at +0x10 of the server is set; else 0.
int32_t sceSifCheckStatRpc(gptr<void> cd)
{
    // the port serves this SDK entry itself: a direct call from another native must not go around that
    if (::ga2::native::replaced(kAddr_sceSifCheckStatRpc))
        return ::ga2::abi::callout<int32_t>(kAddr_sceSifCheckStatRpc, cd);
    const uint32_t serve = field<uint32_t>(cd, 0);
    if (serve == 0u)
        return 0;
    if (field<uint32_t>(cd, 4) != field<uint32_t>(gptr<void>(serve), 0x18))
        return 0;
    if ((field<uint32_t>(gptr<void>(serve), 0x10) & 1u) != 0u)
        return 1;
    return 0;
}
GA2_END_DISC_NS
