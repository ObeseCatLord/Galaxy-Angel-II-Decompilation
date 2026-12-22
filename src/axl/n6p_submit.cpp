// Packets the Axl library queues behind a buffer flip (N6 group P; complete since 2026-12-21, no fast path): a packet copied
// into the flipped buffer (C04609 and its callers), a DMA "call" tag with or without data (C04606, C04618), the end-of-frame
// packet that hands the buffer to the DMA (C04575) and the queued word pair (C04732, C04930). The flip waits for a busy
// buffer, and a missing buffer asserts in Axl_SetPacketBase (or in its inlined copy) and goes on. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20;
    constexpr uint32_t kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
} // namespace

// orig zettai 0x002250e0, mugen-1 0x0023eb38, mugen-2 0x00226b90, eigou-1 0x0024b838, eigou-2 0x0023fba8; cluster 4609
// Flips the packet buffer, copies the packet at src (a halfword count n - 1 at +0, read after the flip, then n quadwords
// including that header) to the new buffer and moves the buffer base behind it. Result: n.
int32_t Axl_SubmitPacketCopy(gptr<void> src)
{
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    const uint32_t n = static_cast<uint32_t>(::ga2::load<uint16_t>(src.addr)) + 1u; // lhu s0,0(src)
    const uint32_t bytes = n << 4;
    Libc_memcpy(gptr<void>(buffer), gptr<const void>(src.addr), bytes);
    Axl_SetPacketBase(buffer + bytes);
    return static_cast<int32_t>(n);
}

// orig zettai 0x002225d0, mugen-1 0x0023c028, mugen-2 0x00224080, eigou-1 0x00248d28, eigou-2 0x0023d098; cluster 4547
// Copies 64 bytes from src to +0x10 of the submit block, then submits the block (Axl_SubmitPacketCopy; result its count).
int32_t Axl_SubmitBlockWith64Bytes(gptr<void> src)
{
    Sce_Copy64Bytes(gptr<void>(kData_SubmitBlock_7f8c20 + 0x10u), src);
    return Axl_SubmitPacketCopy(gptr<void>(kData_SubmitBlock_7f8c20));
}

// orig zettai 0x0022f9e8, mugen-1 0x00249440, mugen-2 0x00231498, eigou-1 0x00256140, eigou-2 0x0024a4b0; cluster 4732
// Stores the quadword at src (aligned down) behind the queue header (the word pair of Axl_GetPair is its first two words),
// submits the queue header (Axl_SubmitPacketCopy) and clears the queue flag word.
void Axl_QueueQuadword(gptr<void> src)
{
    ::ga2::store128(kData_QueueHeader_7fbac0 + 0x10u, ::ga2::load128(src.addr));
    Axl_SubmitPacketCopy(gptr<void>(kData_QueueHeader_7fbac0));
    at<uint32_t>(kData_QueueFlag_7fb7c8) = 0u;
}

// orig zettai 0x0023e950, mugen-1 0x00258568, mugen-2 0x00240400, eigou-1 0x00265268, eigou-2 0x002595d8; cluster 4930
// Looks up a value in a 4 column table of the selected row (word +8 of the input pair block; 0 gives -1, and so does a column
// word above 3) and queues the pair (value, flags) with Axl_QueueQuadword unless the queue's pair already holds it (result 1).
// The table is built on the stack frame (0x110 bytes, at sp+0x10; rows 0..13, row 0 all -1) and the row is not bounded:
// rows from 14 on read what lies behind the table (stale stack words, the saved ra, the caller's frame), as does a row whose
// offset wraps. A value of -1 is reported through C05648 (two calls) and gives -1.
int32_t Axl_QueueInputPair()
{
    ::ga2::GuestFrame frame(0x110u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x100u, w114::kRa);
    const uint32_t row = at<uint32_t>(kData_InputWord_2cf7c8);
    if (row == 0u)
        return -1;
    const uint32_t column = at<uint32_t>(kData_InputWord_2cf7d0);
    if (column >= 4u)
        return -1;
    const uint32_t offset = (row * 4u + column) << 2;
    static const int32_t kRows[14][4] = {
        {-1, -1, -1, -1},     {10, 250, 550, 550},   {10, 250, 550, 550},   {10, 250, 550, 550},   {10, 10, 300, 300},
        {10, 10, 300, 300},   {10, 500, 1000, 1000}, {10, 500, 1000, 1000}, {10, 500, 1000, 1000}, {10, 500, 1000, 1000},
        {10, 250, 550, 550},  {10, 250, 550, 550},   {10, 250, 550, 550},   {10, 250, 550, 550},
    };
    // the original's 56 stores, all before the load (their order has no effect: distinct words)
    for (uint32_t r = 0; r < 14u; ++r)
        for (uint32_t c = 0; c < 4u; ++c)
            ::ga2::store<int32_t>(sp + 0x10u + r * 16u + c * 4u, kRows[r][c]);
    const int32_t value = ::ga2::load<int32_t>(sp + 0x10u + offset);
    if (value == -1)
    {
        // the argument registers as the table left them (the format has no conversion)
        const auto word = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
        (void)Libc_printf(gptr<const char>(kData_Str_InputPairErrorPrefix_fp), 1000u, 250u, 300u, 500u, word(0xffffffffu),
                          word(sp + offset), column, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        (void)Libc_printf(gptr<const char>(kData_Str_InputPairNoMode_fp), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        return -1;
    }
    ::ga2::store<int32_t>(sp + 0x0u, value);
    uint32_t flags = (column == 1u || column == 3u) ? 0x21u : 1u;
    if (column - 2u < 2u)
        flags |= 4u;
    ::ga2::store<uint32_t>(sp + 0x4u, flags);
    ::ga2::store<uint32_t>(sp + 0x8u, 0u);
    ::ga2::store<uint32_t>(sp + 0xcu, 0u);
    Axl_GetPair(gptr<uint32_t>(sp + 0xf0u), gptr<uint32_t>(sp + 0xf4u));
    if (::ga2::load<uint32_t>(sp) == ::ga2::load<uint32_t>(sp + 0xf0u) &&
        ::ga2::load<uint32_t>(sp + 0x4u) == ::ga2::load<uint32_t>(sp + 0xf4u))
        return 1;
    Axl_QueueQuadword(gptr<void>(sp));
    return 1;
}

// orig zettai 0x00224f98, mugen-1 0x0023e9f0, mugen-2 0x00226a48, eigou-1 0x0024b6f0, eigou-2 0x0023fa60; cluster 4606
// Flips the packet buffer, writes a DMA call tag (id 5, no data) with the address `address` in its second word as the first
// quadword of the new buffer and sets the buffer base behind it (Axl_SetPacketBase written inline: its assertion has this
// function's break).
void Axl_AddCallTag(uint32_t address)
{
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    ::ga2::store128(buffer, _mm_set_epi64x(0, static_cast<int64_t>((static_cast<uint64_t>(address) << 32) | 0x50000000u)));
    if (at<uint32_t>(kBlk80 + 0x4u) == 0u)
        trap::assertionFailed({kData_Str_PacketAssertFormat_fp, kData_Str_PacketAssertFile_fp, 0x470u,
                               kData_Str_PacketAssertFunction_fp, kData_Str_PacketAssertExpression_fp},
                              kAddr_Axl_AddCallTag + 0x74u);
    at<uint32_t>(kBlk80 + 0x4u) = buffer + 0x10u;
}

// orig zettai 0x002255b0, mugen-1 0x0023f008, mugen-2 0x00227060, eigou-1 0x0024bd08, eigou-2 0x00240078; cluster 4618
// Flips the packet buffer; writes a DMA call tag (id 5, qwc = qwords, address = `address`) with two VIF FLUSH codes as its
// first quadword, copies `qwords` quadwords from src behind it and sets the buffer base after them. Result: qwords + 1.
int32_t Axl_SubmitCallPacket(gptr<void> src, int32_t qwords, uint32_t address)
{
    const uint32_t bytes = qwords != 0 ? static_cast<uint32_t>(qwords) << 4 : 0u;
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    const uint64_t lo = (static_cast<uint64_t>(address) << 32) | static_cast<uint32_t>(static_cast<uint32_t>(qwords) | 0x50000000u);
    ::ga2::store128(buffer, _mm_set_epi64x(0x1100000011000000ll, static_cast<int64_t>(lo)));
    if (qwords != 0)
        Libc_memcpy(gptr<void>(buffer + 0x10u), gptr<const void>(src.addr), bytes);
    Axl_SetPacketBase(buffer + bytes + 0x10u);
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
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    ::ga2::store128(buffer, _mm_set_epi64x(0x5000000211000000ll, 0x70000002ll));
    ::ga2::store128(buffer + 0x10u, _mm_set_epi64x(0xe, 0x1000000000008001ll));
    ::ga2::store128(buffer + 0x20u, _mm_set_epi64x(0x61, 0));
    Axl_SetPacketBase(buffer + 0x30u);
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
