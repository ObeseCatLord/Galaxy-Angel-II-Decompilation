// The Axl library's double-buffered DMA packet (N6, fast-path natives). The packet state is the block at +0x60 of the
// Axl state block (kData_StateBlock_7f8d20; "Blk80" below): +0x0 the chain start handed to the DMA, +0x4 the current
// buffer, +0x8 the open DMA tag, +0xc the write cursor (0: no packet open). The double buffer is described at +0xc of
// the state block (two 16-byte rows: +0x0 busy word, cleared when the DMA of that buffer has finished; +0x4 buffer
// address; +0xc an end word), +0x2c the row in use, +0x30 the previous row (negative: double buffering off), +0x40 a
// flip counter, +0x44 the end word for the next row. A closed packet is a DMA cnt tag (id 1) with the VIF codes FLUSH
// (0x11000000) and DIRECT (0x50000000 | qwc), so the packet is a GIF image for path 2. Names are descriptive (no symbol).
//
// The originals assert (printf, then `break`: include/ga2/assert_trap.h) on a missing buffer and go on, and C04577 waits
// until the DMA of the buffer it switches to has finished. Complete since 2026-12-21: no fast path, no predicates.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_n4_a.h"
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

    // the inlined setter of the current buffer word: asserts that a buffer was set, then stores
    void setBuffer(uint32_t base, uint32_t breakPc)
    {
        if (at<uint32_t>(kBlk80 + 0x4u) == 0u)
            trap::assertionFailed({kData_Str_PacketAssertFormat_fp, kData_Str_PacketAssertFile_fp, 0x470u,
                                   kData_Str_PacketAssertFunction_fp, kData_Str_PacketAssertExpression_fp}, breakPc);
        at<uint32_t>(kBlk80 + 0x4u) = base;
    }
} // namespace

// orig zettai 0x00224990, mugen-1 0x0023e3e8, mugen-2 0x00226440, eigou-1 0x0024b0e8, eigou-2 0x0023f458; cluster C04597
// Closes the open packet: writes its tag (qwc = quadwords after the tag) unless it is empty, makes it the current buffer
// (+0x4 = cursor; asserts that there was one) and clears the tag and cursor words.
void Axl_ClosePacket()
{
    const uint32_t cursor = at<uint32_t>(kBlk80 + 0xcu);
    if (cursor == 0u)
        return;
    const uint32_t tag = at<uint32_t>(kBlk80 + 0x8u);
    const int32_t qwc = (static_cast<int32_t>(cursor - tag) >> 4) - 1;
    if (qwc != 0)
    {
        // pcpyld: high 64 = (DIRECT | qwc) << 32 | FLUSH, low 64 = the cnt tag (qwc | id 1 << 28), zero-extended
        const uint64_t lo = static_cast<uint32_t>(qwc | 0x10000000);
        const uint64_t hi = (static_cast<uint64_t>(static_cast<uint32_t>(qwc | 0x50000000)) << 32) | 0x11000000u;
        ::ga2::store128(tag, _mm_set_epi64x(static_cast<int64_t>(hi), static_cast<int64_t>(lo)));
        setBuffer(cursor, kAddr_Axl_ClosePacket + 0x94u);
    }
    at<uint32_t>(kBlk80 + 0xcu) = 0;
    at<uint32_t>(kBlk80 + 0x8u) = 0;
}

// orig zettai 0x00224258, mugen-1 0x0023dcb0, mugen-2 0x00225d08, eigou-1 0x0024a9b0, eigou-2 0x0023ed20; cluster C04577
// Switches to the other half of the double buffer (unless state bit 0 is set or double buffering is off): waits for its
// DMA (the busy word is cleared by the DMA handler), marks it busy, hands the finished half to the DMA chain (+0x0 and
// +0x4), advances the accumulator slot; then closes the packet. Result: the current buffer (+0x4).
gptr<void> Axl_FlipPacketBuffer()
{
    if (Axl_TestStateBit0() == 0u && at<int32_t>(kBlk80 - 0x30u) < 0)
    {
        const uint32_t row = at<uint32_t>(kBlk20 + 0x2cu);
        const uint32_t r = kBlk20 + 0xcu + (row << 4);
        while (at<uint32_t>(r) != 0u)
            ::ga2::abi::spin();
        const uint32_t endWord = at<uint32_t>(kBlk20 + 0x44u);
        at<uint32_t>(kBlk20 + 0x2cu) = row < 1u ? 1u : 0u;
        at<uint32_t>(kBlk20 + 0x30u) = row;
        at<uint32_t>(r + 0xcu) = endWord;
        const uint32_t buffer = at<uint32_t>(r + 0x4u);
        const uint32_t flips = at<uint32_t>(kBlk20 + 0x40u);
        at<uint32_t>(kBlk80 + 0x0u) = buffer;
        at<uint32_t>(r + 0x0u) = 1u;
        at<uint32_t>(kBlk20 + 0x40u) = flips + 1u;
        at<uint32_t>(kBlk80 + 0x4u) = buffer;
        Axl_AdvanceAccumSlot();
    }
    Axl_ClosePacket();
    return gptr<void>(at<uint32_t>(kBlk80 + 0x4u));
}

// orig zettai 0x002247f0, mugen-1 0x0023e248, mugen-2 0x002262a0, eigou-1 0x0024af48, eigou-2 0x0023f2b8; cluster C04594
// Sets the current buffer word (+0x4); asserts that it was set before.
void Axl_SetPacketBase(uint32_t base)
{
    setBuffer(base, kAddr_Axl_SetPacketBase + 0x50u);
}

// orig zettai 0x00224860, mugen-1 0x0023e2b8, mugen-2 0x00226310, eigou-1 0x0024afb8, eigou-2 0x0023f328; cluster C04595
// Reserves `qwords` quadwords in the open packet and returns their address; when no packet is open, or the packet would
// exceed 0xffff quadwords, closes it (if open), flips the buffer and opens a new packet after a tag quadword.
gptr<void> Axl_AllocPacketQwords(int32_t qwords)
{
    const uint32_t cursor = at<uint32_t>(kBlk80 + 0xcu);
    const uint32_t bytes = static_cast<uint32_t>(qwords) << 4;
    if (cursor != 0u)
    {
        const uint32_t end = cursor + bytes;
        const int32_t span = static_cast<int32_t>(end - at<uint32_t>(kBlk80 + 0x8u)) >> 4;
        if (span <= 0xffff)
        {
            at<uint32_t>(kBlk80 + 0xcu) = end;
            return gptr<void>(cursor);
        }
        Axl_ClosePacket();
    }
    const uint32_t buffer = Axl_FlipPacketBuffer().addr;
    at<uint32_t>(kBlk80 + 0x8u) = buffer;
    at<uint32_t>(kBlk80 + 0xcu) = buffer + bytes + 0x10u;
    return gptr<void>(buffer + 0x10u);
}

GA2_END_DISC_NS
