// Packets the Axl library queues behind a buffer flip (N6 group P, fast-path natives): a packet copied into the flipped buffer
// (C04609 and its callers), a DMA "call" tag with or without data (C04606, C04618), the end-of-frame packet that hands the
// buffer to the DMA (C04575) and the queued word pair (C04732, C04930).
// They declare themselves declined when Axl_FlipPacketBuffer or the base assert (Axl_SetPacketBase, C05648 + break when the
// current buffer word is 0) would: the predicate is axlpacket_p::flipFillDeclines (flip declines, flip result is 0, or the
// stores that come between the flip and the base call may overlap the packet state and so change what the assert reads),
// evaluated before the first effect. Names are descriptive.
#include "ga2gen.h"

#include "ga2/axl_packet.h"
#include "ga2/axl_packet_p.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20;
    constexpr uint32_t kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
    // The globals these functions write before their packet calls lie outside the packet state (the 0x70 bytes at kBlk20)
    // and the accumulator slots.
    static_assert(kData_SubmitBlock_7f8c20 + 0x50u <= kBlk20, "the submit block overlaps the packet state");
    static_assert(kData_QueueHeader_7fbac0 >= kBlk80 + 0x10u && kData_QueueFlag_7fb7c8 >= kBlk80 + 0x10u,
                  "the queue words overlap the packet state");
    static_assert(kData_AxlBss - 0x20u == kData_QueueHeader_7fbac0 + 0x10u, "the queue payload is not the pair Axl_GetPair reads");

    // ---- C04609's shape: flip, copy (lhu count + 1) quadwords of the packet at src into the buffer, base after them.
    // The count is read after the flip in the original; the test refuses a source the flip's stores could change.
    const char *copyPacketDeclines(uint32_t src)
    {
        if (axlpacket_p::touchesFlipWrites(src, 2u))
            return "packet source aliases the flip's stores"; // UNVERIFIED: the count could change between the test and the copy
        const uint64_t bytes = (static_cast<uint64_t>(::ga2::load<uint16_t>(src)) + 1u) << 4;
        return axlpacket_p::flipFillDeclines(bytes);
    }

    uint32_t copyPacketBody(uint32_t src)
    {
        const uint32_t buffer = axlpacket::flipBody();
        const uint32_t n = static_cast<uint32_t>(::ga2::load<uint16_t>(src)) + 1u; // lhu s0,0(src)
        const uint32_t bytes = n << 4;
        Libc_memcpy(gptr<void>(buffer), gptr<const void>(src), bytes);
        axlpacket::setBaseBody(buffer + bytes);
        return n;
    }
} // namespace

// orig zettai 0x002250e0, mugen-1 0x0023eb38, mugen-2 0x00226b90, eigou-1 0x0024b838, eigou-2 0x0023fba8; cluster 4609
// Flips the packet buffer, copies the packet at src (a halfword count n - 1 at +0, then n quadwords including that header)
// to the new buffer and moves the buffer base behind it. Result: n. Declines as described above.
int32_t Axl_SubmitPacketCopy(gptr<void> src)
{
    if (const char *why = copyPacketDeclines(src.addr))
        ::ga2::decline(why);
    return static_cast<int32_t>(copyPacketBody(src.addr));
}

// orig zettai 0x002225d0, mugen-1 0x0023c028, mugen-2 0x00224080, eigou-1 0x00248d28, eigou-2 0x0023d098; cluster 4547
// Copies 64 bytes from src to +0x10 of the submit block, then submits the block (Axl_SubmitPacketCopy; result its count).
int32_t Axl_SubmitBlockWith64Bytes(gptr<void> src)
{
    // Sce_Copy64Bytes writes 0x40 bytes after the header word read by the submit: the test needs no knowledge of them
    if (const char *why = copyPacketDeclines(kData_SubmitBlock_7f8c20))
        ::ga2::decline(why);
    Sce_Copy64Bytes(gptr<void>(kData_SubmitBlock_7f8c20 + 0x10u), src);
    return static_cast<int32_t>(copyPacketBody(kData_SubmitBlock_7f8c20));
}

// orig zettai 0x0022f9e8, mugen-1 0x00249440, mugen-2 0x00231498, eigou-1 0x00256140, eigou-2 0x0024a4b0; cluster 4732
// Stores the quadword at src (aligned down) behind the queue header (the word pair of Axl_GetPair is its first two words),
// submits the queue header (Axl_SubmitPacketCopy) and clears the queue flag word.
void Axl_QueueQuadword(gptr<void> src)
{
    if (const char *why = copyPacketDeclines(kData_QueueHeader_7fbac0))
        ::ga2::decline(why);
    ::ga2::store128(kData_QueueHeader_7fbac0 + 0x10u, ::ga2::load128(src.addr));
    copyPacketBody(kData_QueueHeader_7fbac0);
    at<uint32_t>(kData_QueueFlag_7fb7c8) = 0u;
}

// orig zettai 0x0023e950, mugen-1 0x00258568, mugen-2 0x00240400, eigou-1 0x00265268, eigou-2 0x002595d8; cluster 4930
// Looks up a value in a 4 column table of the selected row (word +8 of the input pair block; 0 or a column >= 3 gives -1) and
// queues the pair (value, flags) with Axl_QueueQuadword unless the queue's pair already holds it. Result 1 (queued or not).
// The original builds the 15 row table on its stack and reads rows up to 15: the rows from 14 on are not initialised there.
// The two error reports (C05648) for a table value of -1 are unreachable: the rows 2..14 hold no -1.
int32_t Axl_QueueInputPair()
{
    const int32_t row = at<int32_t>(kData_InputWord_2cf7c8);
    if (row == 0)
        return -1;
    const uint32_t column = at<uint32_t>(kData_InputWord_2cf7d0);
    if (column >= 4u)
        return -1;
    if (static_cast<uint32_t>(row) > 13u)
        ::ga2::decline("reads uninitialised stack: table row beyond the local table"); // UNVERIFIED: the original reads stale stack
    // rows 1..13 of the table (the original's rows 2..14 at sp + 0x20..), four values each
    static const int32_t kTable[14][4] = {
        {0, 0, 0, 0},         {10, 250, 550, 550},  {10, 250, 550, 550},   {10, 250, 550, 550},   {10, 10, 300, 300},
        {10, 10, 300, 300},   {10, 500, 1000, 1000}, {10, 500, 1000, 1000}, {10, 500, 1000, 1000}, {10, 500, 1000, 1000},
        {10, 250, 550, 550},  {10, 250, 550, 550},  {10, 250, 550, 550},   {10, 250, 550, 550},
    };
    const int32_t value = kTable[row][column];
    uint32_t flags = (column == 1u || column == 3u) ? 0x21u : 1u;
    if (column - 2u < 2u)
        flags |= 4u;
    const uint32_t first = at<uint32_t>(kData_AxlBss - 0x20u), second = at<uint32_t>(kData_AxlBss - 0x1cu); // Axl_GetPair
    if (static_cast<uint32_t>(value) == first && flags == second)
        return 1;
    if (const char *why = copyPacketDeclines(kData_QueueHeader_7fbac0))
        ::ga2::decline(why);
    ::ga2::store128(kData_QueueHeader_7fbac0 + 0x10u,
                    _mm_set_epi32(0, 0, static_cast<int32_t>(flags), value));
    copyPacketBody(kData_QueueHeader_7fbac0);
    at<uint32_t>(kData_QueueFlag_7fb7c8) = 0u;
    return 1;
}

// orig zettai 0x00224f98, mugen-1 0x0023e9f0, mugen-2 0x00226a48, eigou-1 0x0024b6f0, eigou-2 0x0023fa60; cluster 4606
// Flips the packet buffer, writes a DMA call tag (id 5, no data) with the address `address` in its second word as the first
// quadword of the new buffer and sets the buffer base behind it (the inlined Axl_SetPacketBase assert, C05648 + break, is the
// declining test: the current buffer word is the flip's result).
void Axl_AddCallTag(uint32_t address)
{
    if (const char *why = axlpacket_p::flipFillDeclines(0x10u))
        ::ga2::decline(why);
    const uint32_t buffer = axlpacket::flipBody();
    ::ga2::store128(buffer, _mm_set_epi64x(0, static_cast<int64_t>((static_cast<uint64_t>(address) << 32) | 0x50000000u)));
    axlpacket::setBaseBody(buffer + 0x10u);
}

// orig zettai 0x002255b0, mugen-1 0x0023f008, mugen-2 0x00227060, eigou-1 0x0024bd08, eigou-2 0x00240078; cluster 4618
// Flips the packet buffer; writes a DMA call tag (id 5, qwc = qwords, address = `address`) with two VIF FLUSH codes as its
// first quadword, copies `qwords` quadwords from src behind it and sets the buffer base after them. Result: qwords + 1.
int32_t Axl_SubmitCallPacket(gptr<void> src, int32_t qwords, uint32_t address)
{
    const uint32_t bytes = qwords != 0 ? static_cast<uint32_t>(qwords) << 4 : 0u;
    if (const char *why = axlpacket_p::flipFillDeclines(0x10u + static_cast<uint64_t>(bytes)))
        ::ga2::decline(why);
    const uint32_t buffer = axlpacket::flipBody();
    const uint64_t lo = (static_cast<uint64_t>(address) << 32) | static_cast<uint32_t>(static_cast<uint32_t>(qwords) | 0x50000000u);
    ::ga2::store128(buffer, _mm_set_epi64x(0x1100000011000000ll, static_cast<int64_t>(lo)));
    if (qwords != 0)
        Libc_memcpy(gptr<void>(buffer + 0x10u), gptr<const void>(src.addr), bytes);
    axlpacket::setBaseBody(buffer + bytes + 0x10u);
    return static_cast<int32_t>(static_cast<uint32_t>(qwords) + 1u);
}

// orig zettai 0x00224008, mugen-1 0x0023da60, mugen-2 0x00225ab8, eigou-1 0x0024a760, eigou-2 0x0023ead0; cluster 4575
// Closes the frame's packet buffer: unless state bit 0 is set or the double buffering is off (the row word +0x30 negative), flips
// the buffer, writes a DMA end tag (qwc 2) with a GIF A+D packet of one write of the FINISH register (0x61), sets the buffer
// base behind it, clears the chain words, marks the row as sent (its busy word := 2, with interrupts disabled around the
// state words) and counts it in +0x38/+0x3c.
void Axl_FinishPacketBuffer()
{
    if (Axl_TestStateBit0() != 0u)
        return;
    if (at<int32_t>(kBlk20 + 0x30u) < 0)
        return;
    if (const char *why = axlpacket_p::flipFillDeclines(0x30u))
        ::ga2::decline(why);
    const uint32_t buffer = axlpacket::flipBody();
    ::ga2::store128(buffer, _mm_set_epi64x(0x5000000211000000ll, 0x70000002ll));
    ::ga2::store128(buffer + 0x10u, _mm_set_epi64x(0xe, 0x1000000000008001ll));
    ::ga2::store128(buffer + 0x20u, _mm_set_epi64x(0x61, 0));
    axlpacket::setBaseBody(buffer + 0x30u);
    const int32_t row = at<int32_t>(kBlk20 + 0x30u); // unchanged by the flip: it only switches rows when +0x30 is negative
    at<int32_t>(kBlk80 + 0x0u) = 0;
    at<int32_t>(kBlk20 + 0x30u) = -1;
    at<int32_t>(kBlk80 + 0x4u) = 0;
    const int32_t was = DIntr();
    at<int32_t>(kBlk20 + 0xcu + (static_cast<uint32_t>(row) << 4)) = 2;
    if (at<int32_t>(kBlk20 + 0x3cu) == 0)
        at<int32_t>(kBlk20 + 0x38u) = row;
    at<int32_t>(kBlk20 + 0x3cu) = at<int32_t>(kBlk20 + 0x3cu) + 1;
    if (was != 0)
        EIntr();
}

GA2_END_DISC_NS
