// The GS register list packet of the Axl library and the Z state set through it (N6 group P; complete natives).
// A register list is a GIF packet in A+D mode: one header quadword (GIF tag: NLOOP = n, EOP, one register (A+D)) followed by n
// quadwords (data doubleword, register number doubleword). The packet comes from Axl_AllocPacketQwords (C04595).
// The register shadow block: 0x50 bytes per GS context (ctx 0 at +0x20 of the block; +0x10 into it ZBUF_n, +0x40 TEST_n);
// the Z state words are three words per context at +0 (z write enabled), +4 (z test enabled), +8 (z test mode).
// Names are descriptive (the program has no symbols for them).
#include "ga2gen.h"

#include "ga2/axl_packet_p.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    constexpr uint32_t kShadow = kData_SlotWords_7f8df0;
} // namespace

namespace axlpacket_p
{
    static void adListHeader(uint32_t p, int32_t n)
    {
        // pcpyld: high doubleword 0xe (A+D), low doubleword the GIF tag NREG = 1 (bit 60), EOP (bit 15), NLOOP = n
        const uint64_t tag = (1ull << 60) | static_cast<uint32_t>(static_cast<uint32_t>(n) | 0x8000u);
        ::ga2::store128(p, _mm_set_epi64x(0xe, static_cast<int64_t>(tag)));
    }

    void adListBody(uint32_t src, int32_t n)
    {
        const uint32_t base = Axl_AllocPacketQwords(static_cast<int32_t>(static_cast<uint32_t>(n) + 1u)).addr;
        adListHeader(base, n);
        uint32_t dst = base + 0x10u;
        for (uint32_t i = 0; i < static_cast<uint32_t>(n); ++i)
        {
            ::ga2::store128(dst, ::ga2::load128(src));
            src += 0x10u;
            dst += 0x10u;
        }
    }

    void adListBodyHost(const uint64_t (*pairs)[2], int32_t n)
    {
        const uint32_t base = Axl_AllocPacketQwords(static_cast<int32_t>(static_cast<uint32_t>(n) + 1u)).addr;
        adListHeader(base, n);
        uint32_t dst = base + 0x10u;
        for (int32_t i = 0; i < n; ++i)
        {
            ::ga2::store128(dst, _mm_set_epi64x(static_cast<int64_t>(pairs[i][1]), static_cast<int64_t>(pairs[i][0])));
            dst += 0x10u;
        }
    }
} // namespace axlpacket_p

// orig zettai 0x002256c8, mugen-1 0x0023f120, mugen-2 0x00227178, eigou-1 0x0024be20, eigou-2 0x00240190; cluster 4620
// Writes a GIF A+D packet of `count` register writes read from the quadwords at `src` (data doubleword, register number).
void Gs_WriteRegisterList(gptr<void> src, int32_t count)
{
    axlpacket_p::adListBody(src.addr, count);
}

// orig zettai 0x00225ad8, mugen-1 0x0023f530, mugen-2 0x00227588, eigou-1 0x0024c230, eigou-2 0x002405a0; cluster 4623
// Z state of context 0 by selector (0..14, else the result is 0): 0 sets the z test enable word (+4) and writes TEST_1 with
// ZTST = the mode word (+8), or 1 (always) when the test is disabled; 1 sets the z write word (+0) and clears (value != 0) or
// sets ZBUF_1.ZMSK; 2 sets the mode word and writes TEST_1 as for 0; 3..14 store the value in one of twelve plain words
// (at +0x110.. of the block). Result 1.
int32_t Gs_SetZState(uint32_t selector, uint32_t value)
{
    if (selector >= 15u)
        return 0;
    switch (selector)
    {
    case 0:
    case 2:
    {
        if (selector == 0)
            at<uint32_t>(kShadow + 4u) = value != 0u ? 1u : 0u;
        else
            at<uint32_t>(kShadow + 8u) = value;
        int32_t mode = at<int32_t>(kShadow + 8u);
        if (at<int32_t>(kShadow + 4u) == 0) // movz: the test disabled selects mode 1
            mode = 1;
        const uint32_t old = static_cast<uint32_t>(at<uint64_t>(kShadow + 0x60u));
        const uint64_t test = static_cast<uint32_t>((old & 0xfff9ffffu) | ((static_cast<uint32_t>(mode) << 17) & 0x60000u));
        at<uint64_t>(kShadow + 0x60u) = test;
        const uint64_t pairs[1][2] = {{test, 0x47}}; // TEST_1
        axlpacket_p::adListBodyHost(pairs, 1);
        return 1;
    }
    case 1:
    {
        const uint32_t on = value != 0u ? 1u : 0u;
        at<uint32_t>(kShadow + 0u) = on;
        uint64_t zbuf = at<uint64_t>(kShadow + 0x30u);
        zbuf = on != 0u ? (zbuf & ~(1ull << 32)) : (zbuf | (1ull << 32)); // ZMSK
        at<uint64_t>(kShadow + 0x30u) = zbuf;
        const uint64_t pairs[1][2] = {{zbuf, 0x4e}}; // ZBUF_1
        axlpacket_p::adListBodyHost(pairs, 1);
        return 1;
    }
    default:
    {
        // 3: +0x110, 4: +0x118, 5: +0x114, then +0x11c up to +0x13c for 6..14
        static const uint32_t kOffsets[12] = {0x110u, 0x118u, 0x114u, 0x11cu, 0x120u, 0x124u, 0x128u, 0x12cu, 0x130u, 0x134u, 0x138u, 0x13cu};
        at<uint32_t>(kShadow + kOffsets[selector - 3u]) = value;
        return 1;
    }
    }
}

// orig zettai 0x00225e70, mugen-1 0x0023f8c8, mugen-2 0x00227920, eigou-1 0x0024c5c8, eigou-2 0x00240938; cluster 4625
// Z state of context ctx (0 or 1; 3 words per context): stores the test enable (+4), the write flag (+0) and the mode (+8,
// 0..3), updates the shadows of TEST_n.ZTST (mode, or 1 when the test is disabled) and ZBUF_n.ZMSK (set when the write flag
// is 0) and writes both registers. Result 1, or 0 for ctx > 1 or mode > 3 (nothing written).
int32_t Gs_SetZStateContext(uint32_t ctx, uint32_t testEnable, uint32_t testMode, uint32_t writeFlag)
{
    if (!(ctx < 2u))
        return 0;
    if (!(testMode < 4u))
        return 0;
    const uint32_t words = kShadow + ctx * 12u;
    const uint32_t regs = kShadow + 0x20u + ctx * 0x50u;
    at<uint32_t>(words + 4u) = testEnable;
    at<uint32_t>(words + 0u) = writeFlag;
    at<uint32_t>(words + 8u) = testMode;
    const uint32_t mode = testEnable == 0u ? 1u : testMode; // movz
    const uint32_t old = static_cast<uint32_t>(at<uint64_t>(regs + 0x40u));
    const uint64_t test = static_cast<uint32_t>((old & 0xfff9ffffu) | ((mode << 17) & 0x60000u));
    uint64_t zbuf = at<uint64_t>(regs + 0x10u);
    zbuf = writeFlag == 0u ? (zbuf | (1ull << 32)) : (zbuf & ~(1ull << 32));
    at<uint64_t>(regs + 0x40u) = test;
    at<uint64_t>(regs + 0x10u) = zbuf;
    const uint64_t pairs[2][2] = {{test, 0x47u + ctx}, {zbuf, 0x4eu + ctx}};
    axlpacket_p::adListBodyHost(pairs, 2);
    return 1;
}

// orig zettai 0x00226050, mugen-1 0x0023faa8, mugen-2 0x00227b00, eigou-1 0x0024c7a8, eigou-2 0x00240b18; cluster 4627
// Loads a block of twelve register quadwords (0xc0 bytes) into the register shadow block, sets ZTE in both TEST shadows,
// derives the Z state words of both contexts from them (+4 = 1 unless ZTST = 1 (movn; the L1 mismatch of the first version), mode = ZTST, z write enabled when
// ZBUF.ZMSK is clear) and writes the whole block as a register list.
void Gs_LoadRegisterBlock(gptr<void> src)
{
    uint32_t to = kShadow + 0x20u;
    uint32_t from = src.addr;
    for (int i = 0; i < 6; ++i)
    {
        const uint64_t a = ::ga2::load<uint64_t>(from), b = ::ga2::load<uint64_t>(from + 8u);
        const uint64_t c = ::ga2::load<uint64_t>(from + 0x10u), d = ::ga2::load<uint64_t>(from + 0x18u);
        at<uint64_t>(to) = a;
        at<uint64_t>(to + 8u) = b;
        at<uint64_t>(to + 0x10u) = c;
        at<uint64_t>(to + 0x18u) = d;
        from += 0x20u;
        to += 0x20u;
    }
    for (uint32_t ctx = 0; ctx < 2u; ++ctx)
    {
        const uint32_t test = kShadow + 0x60u + ctx * 0x50u;
        const uint32_t zbuf = kShadow + 0x30u + ctx * 0x50u;
        const uint32_t words = kShadow + ctx * 12u;
        const uint64_t v = at<uint64_t>(test) | 0x10000u; // ZTE
        at<uint64_t>(test) = v;
        const uint32_t mode = static_cast<uint32_t>(v >> 17) & 3u;
        at<uint32_t>(words + 4u) = (mode ^ 1u) != 0u ? 1u : 0u; // movn: 1 unless ZTST == 1
        at<uint32_t>(words + 8u) = mode;
        if ((at<uint32_t>(zbuf + 4u) & 1u) == 0u)
            at<uint32_t>(words + 0u) = 1u;
        else
            at<uint32_t>(words + 0u) = 0u;
    }
    axlpacket_p::adListBody(kShadow + 0x20u, 12);
}

GA2_END_DISC_NS
