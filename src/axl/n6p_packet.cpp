// The Axl library's double-buffered DMA packet (N6, fast-path natives). The packet state is the block at +0x60 of the
// Axl state block (kData_StateBlock_7f8d20; "Blk80" below): +0x0 the chain start handed to the DMA, +0x4 the current
// buffer, +0x8 the open DMA tag, +0xc the write cursor (0: no packet open). The double buffer is described at +0xc of
// the state block (two 16-byte rows: +0x0 busy word, cleared when the DMA of that buffer has finished; +0x4 buffer
// address; +0xc an end word), +0x2c the row in use, +0x30 the previous row (negative: double buffering off), +0x40 a
// flip counter, +0x44 the end word for the next row. A closed packet is a DMA cnt tag (id 1) with the VIF codes FLUSH
// (0x11000000) and DIRECT (0x50000000 | qwc), so the packet is a GIF image for path 2. Names are descriptive (no symbol).
//
// The originals reach the assert handler (C05648, then `break`: a guest breakpoint exception that fails the thread) on a
// broken invariant, and C04577 spins until the DMA of the buffer it switches to has finished. Those cases are declined:
// the recompiled original runs the call (ga2/axl_packet.h has the predicates other fast-path natives test first).
#include "ga2gen.h"

#include "ga2/axl_packet.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20;
    constexpr uint32_t kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
    // The accumulator Axl_AdvanceAccumSlot writes lies outside the packet state on every disc: the predicates may ignore it.
    constexpr uint32_t kAccumLo = kData_AccumTable_2cf940, kAccumHi = kData_AccumCounter_2cf958 + 4u;
    static_assert(kAccumLo < kAccumHi && !(kAccumLo < kBlk80 + 0x10u && kBlk20 < kAccumHi), "the accumulator overlaps the packet state");

    // The close test with the buffer word (+0x4) taken as `w4` (the caller may have just written it).
    const char *closeDeclinesWith(int32_t w4)
    {
        const int32_t wc = at<int32_t>(kBlk80 + 0xcu);
        if (wc == 0)
            return nullptr;
        const int32_t w8 = at<int32_t>(kBlk80 + 0x8u);
        const int32_t qwc = (static_cast<int32_t>(static_cast<uint32_t>(wc) - static_cast<uint32_t>(w8)) >> 4) - 1;
        if (qwc == 0)
            return nullptr;
        // the tag store comes before the original reads +0x4: if it lands there the predicate cannot know the value
        if (axlpacket::quadTouches(static_cast<uint32_t>(w8), kBlk80 + 0x4u, kBlk80 + 0x8u))
            return "packet tag store aliases the buffer word"; // UNVERIFIED
        return w4 == 0 ? "assert C05648 (packet close: no buffer)" : nullptr; // UNVERIFIED: the assert
    }

    // The flip test; `afterClose`: the packet was just closed (the cursor is 0, so the close inside cannot fail).
    const char *flipDeclinesImpl(bool afterClose)
    {
        if (Axl_TestStateBit0() != 0u || at<int32_t>(kBlk20 + 0x30u) >= 0)
            return afterClose ? nullptr : closeDeclinesWith(at<int32_t>(kBlk80 + 0x4u));
        const int32_t row = at<int32_t>(kBlk20 + 0x2cu);
        if (row != 0 && row != 1)
            return "packet buffer row not 0/1"; // UNVERIFIED: another row would overlap the words written before it is read
        const uint32_t r = kBlk20 + 0xcu + (static_cast<uint32_t>(row) << 4);
        if (at<int32_t>(r) != 0)
            return "DMA busy: spin-wait on the buffer's busy word"; // the original spins (with checkpoints) until it clears
        return afterClose ? nullptr : closeDeclinesWith(at<int32_t>(r + 0x4u));
    }
} // namespace

namespace axlpacket
{
    bool quadTouches(uint32_t address, uint32_t lo, uint32_t hi)
    {
        if (Ps2IsSpecialAddress(address))
            return false; // scratchpad or hardware: not RAM
        const uint32_t q = ::ga2::ramOffset(address & ~15u);
        return q < ::ga2::ramOffset(hi) && ::ga2::ramOffset(lo) < q + 16u;
    }

    const char *closeDeclines() { return closeDeclinesWith(at<int32_t>(kBlk80 + 0x4u)); }

    void closeBody()
    {
        const int32_t cursor = at<int32_t>(kBlk80 + 0xcu);
        if (cursor == 0)
            return;
        const int32_t tag = at<int32_t>(kBlk80 + 0x8u);
        const int32_t qwc = (static_cast<int32_t>(static_cast<uint32_t>(cursor) - static_cast<uint32_t>(tag)) >> 4) - 1;
        if (qwc != 0)
        {
            // pcpyld: high 64 = (DIRECT | qwc) << 32 | FLUSH, low 64 = the cnt tag (qwc | id 1 << 28), zero-extended
            const uint64_t lo = static_cast<uint32_t>(qwc | 0x10000000);
            const uint64_t hi = (static_cast<uint64_t>(static_cast<uint32_t>(qwc | 0x50000000)) << 32) | 0x11000000u;
            ::ga2::store128(static_cast<uint32_t>(tag), _mm_set_epi64x(static_cast<int64_t>(hi), static_cast<int64_t>(lo)));
            // (the original asserts +0x4 != 0 here: excluded by closeDeclines)
            at<int32_t>(kBlk80 + 0x4u) = cursor;
        }
        at<int32_t>(kBlk80 + 0xcu) = 0;
        at<int32_t>(kBlk80 + 0x8u) = 0;
    }

    const char *flipDeclines() { return flipDeclinesImpl(false); }

    uint32_t flipBody()
    {
        if (Axl_TestStateBit0() == 0u && at<int32_t>(kBlk20 + 0x30u) < 0)
        {
            const int32_t row = at<int32_t>(kBlk20 + 0x2cu);
            const uint32_t r = kBlk20 + 0xcu + (static_cast<uint32_t>(row) << 4);
            // (the original waits here while the row's busy word is nonzero: excluded by flipDeclines)
            const int32_t endWord = at<int32_t>(kBlk20 + 0x44u);
            at<int32_t>(kBlk20 + 0x2cu) = static_cast<uint32_t>(row) < 1u ? 1 : 0;
            at<int32_t>(kBlk20 + 0x30u) = row;
            at<int32_t>(r + 0xcu) = endWord;
            const int32_t buffer = at<int32_t>(r + 0x4u);
            const int32_t flips = at<int32_t>(kBlk20 + 0x40u);
            at<int32_t>(kBlk80 + 0x0u) = buffer;
            at<int32_t>(r + 0x0u) = 1;
            at<int32_t>(kBlk20 + 0x40u) = flips + 1;
            at<int32_t>(kBlk80 + 0x4u) = buffer;
            Axl_AdvanceAccumSlot();
        }
        closeBody();
        return at<uint32_t>(kBlk80 + 0x4u);
    }

    const char *setBaseDeclines() { return at<int32_t>(kBlk80 + 0x4u) == 0 ? "assert C05648 (packet base: no buffer)" : nullptr; }

    void setBaseBody(uint32_t base) { at<uint32_t>(kBlk80 + 0x4u) = base; }

    const char *allocDeclines(int32_t qwords)
    {
        const int32_t cursor = at<int32_t>(kBlk80 + 0xcu);
        if (cursor == 0)
            return flipDeclinesImpl(false);
        const int32_t end = static_cast<int32_t>(static_cast<uint32_t>(cursor) + (static_cast<uint32_t>(qwords) << 4));
        const int32_t span = static_cast<int32_t>(static_cast<uint32_t>(end) - at<uint32_t>(kBlk80 + 0x8u)) >> 4;
        if (!(0xffff < span))
            return nullptr;
        if (const char *why = closeDeclines())
            return why;
        // the close's tag store must not change what the flip then tests (the state block up to the packet words)
        const int32_t tag = at<int32_t>(kBlk80 + 0x8u);
        const int32_t qwc = (static_cast<int32_t>(static_cast<uint32_t>(cursor) - static_cast<uint32_t>(tag)) >> 4) - 1;
        if (qwc != 0 && quadTouches(static_cast<uint32_t>(tag), kBlk20, kBlk80 + 0x10u))
            return "packet tag store aliases the packet state"; // UNVERIFIED
        return flipDeclinesImpl(true);
    }

    uint32_t allocBody(int32_t qwords)
    {
        const int32_t cursor = at<int32_t>(kBlk80 + 0xcu);
        const uint32_t bytes = static_cast<uint32_t>(qwords) << 4;
        if (cursor != 0)
        {
            const uint32_t end = static_cast<uint32_t>(cursor) + bytes;
            const int32_t span = static_cast<int32_t>(end - at<uint32_t>(kBlk80 + 0x8u)) >> 4;
            if (!(0xffff < span))
            {
                at<uint32_t>(kBlk80 + 0xcu) = end;
                return static_cast<uint32_t>(cursor);
            }
            closeBody();
        }
        const uint32_t buffer = flipBody();
        at<uint32_t>(kBlk80 + 0x8u) = buffer;
        at<uint32_t>(kBlk80 + 0xcu) = buffer + bytes + 0x10u;
        return buffer + 0x10u;
    }
} // namespace axlpacket

// orig zettai 0x00224990, mugen-1 0x0023e3e8, mugen-2 0x00226440, eigou-1 0x0024b0e8, eigou-2 0x0023f458; cluster 4597
// Closes the open packet: writes its tag (qwc = quadwords after the tag) unless it is empty, makes it the current buffer
// (+0x4 = cursor) and clears the tag and cursor words. Declines on the original's assert (+0x4 == 0 with a packet open).
void Axl_ClosePacket()
{
    if (const char *why = axlpacket::closeDeclines())
        ::ga2::decline(why);
    axlpacket::closeBody();
}

// orig zettai 0x00224258, mugen-1 0x0023dcb0, mugen-2 0x00225d08, eigou-1 0x0024a9b0, eigou-2 0x0023ed20; cluster 4577
// Switches to the other half of the double buffer (unless state bit 0 is set or double buffering is off): waits for its
// DMA (declined: the original spins), marks it busy, hands the finished half to the DMA chain (+0x0 and +0x4), advances
// the accumulator slot; then closes the packet (Axl_ClosePacket). Result: the current buffer (+0x4).
gptr<void> Axl_FlipPacketBuffer()
{
    if (const char *why = axlpacket::flipDeclines())
        ::ga2::decline(why);
    return gptr<void>(axlpacket::flipBody());
}

// orig zettai 0x002247f0, mugen-1 0x0023e248, mugen-2 0x002262a0, eigou-1 0x0024af48, eigou-2 0x0023f2b8; cluster 4594
// Sets the current buffer word (+0x4). Declines on the original's assert (it is 0).
void Axl_SetPacketBase(uint32_t base)
{
    if (const char *why = axlpacket::setBaseDeclines())
        ::ga2::decline(why); // UNVERIFIED: the assert
    axlpacket::setBaseBody(base);
}

// orig zettai 0x00224860, mugen-1 0x0023e2b8, mugen-2 0x00226310, eigou-1 0x0024afb8, eigou-2 0x0023f328; cluster 4595
// Reserves `qwords` quadwords in the open packet and returns their address; when no packet is open, or the packet would
// exceed 0xffff quadwords, closes it (if open), flips the buffer and opens a new packet after a tag quadword.
gptr<void> Axl_AllocPacketQwords(int32_t qwords)
{
    if (const char *why = axlpacket::allocDeclines(qwords))
        ::ga2::decline(why);
    return gptr<void>(axlpacket::allocBody(qwords));
}

GA2_END_DISC_NS
