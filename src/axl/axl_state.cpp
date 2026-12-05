// The Axl library's static state (N1): a block of globals (flags, vectors, slot tables, the random generator's state)
// and a block of static tables, both addressed from one anchor per disc (include/ga2/data_addr_n1.h). The functions here
// are the setters, getters and small initialisers that touch only that state. Names are descriptive (the program has no
// symbols for them); "Axl" is the library prefix of its own assert strings (axl_matrix.c, axl_mempool.c).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::at;

    // Members of the state block, as byte offsets from kData_AxlBss.
    constexpr uint32_t kOffSetting0 = 0x1d30 - 0x0; // four floats written together (Axl_SetVec4)
    constexpr uint32_t kOffFlags = 0x1d90;          // bit flags (3..10 are set and cleared by number)
    constexpr uint32_t kOffVec2Slots = 0x1d50;      // two slots of 16 bytes, first two floats used

    uint32_t &bss(uint32_t offset) { return at<uint32_t>(kData_AxlBss + offset); }
    uint32_t &tab(uint32_t offset) { return at<uint32_t>(kData_AxlTab + offset); }

    // lq / sq of one 64-byte block: all four quadwords are read before any is written.
    void copyBlock64(uint32_t dst, uint32_t src)
    {
        uint64_t q[8];
        for (int i = 0; i < 4; ++i)
        {
            const uint32_t a = (src + 0x10u * i) & ~0xfu; // lq ignores the low four address bits
            q[2 * i] = ::ga2::load<uint64_t>(a);
            q[2 * i + 1] = ::ga2::load<uint64_t>(a + 8);
        }
        for (int i = 0; i < 4; ++i)
        {
            ::ga2::store<uint64_t>(dst + 0x10u * i, q[2 * i]);
            ::ga2::store<uint64_t>(dst + 0x10u * i + 8, q[2 * i + 1]);
        }
    }
}

// orig zettai 0x00230bc8, mugen-1 0x0024a628, mugen-2 0x00232678, eigou-1 0x00257328, eigou-2 0x0024b698; cluster 4752
// Sets flag number n (1..8) in the flag word: bit n + 2. Other numbers do nothing.
void Axl_SetFlag(int32_t n)
{
    const uint32_t k = static_cast<uint32_t>(n) - 1u;
    if (k < 8u)
        bss(kOffFlags) = bss(kOffFlags) | (8u << k);
}

// orig zettai 0x00230c08, mugen-1 0x0024a668, mugen-2 0x002326b8, eigou-1 0x00257368, eigou-2 0x0024b6d8; cluster 4753
// Sets flag 2 (bit 4) in the flag word.
void Axl_SetFlag2()
{
    bss(kOffFlags) = bss(kOffFlags) | 0x10u;
}

// orig zettai 0x00230cb8, mugen-1 0x0024a718, mugen-2 0x00232768, eigou-1 0x00257418, eigou-2 0x0024b788; cluster 4760
// Clears flag number n (1..8) in the flag word (the inverse of Axl_SetFlag).
void Axl_ClearFlag(int32_t n)
{
    const uint32_t k = static_cast<uint32_t>(n) - 1u;
    if (k < 8u)
        bss(kOffFlags) = bss(kOffFlags) & ~(8u << k);
}

// orig zettai 0x002318f8, mugen-1 0x0024b358, mugen-2 0x002333a8, eigou-1 0x00258058, eigou-2 0x0024c3c8; cluster 4770
// The flag word.
uint32_t Axl_GetFlags()
{
    return bss(kOffFlags);
}

// orig zettai 0x00231828, mugen-1 0x0024b288, mugen-2 0x002332d8, eigou-1 0x00257f88, eigou-2 0x0024c2f8; cluster 4766
// Stores four floats (x, y, z, w) into the state block.
void Axl_SetVec4(float x, float y, float z, float w)
{
    ::ga2::store<float>(kData_AxlBss + kOffSetting0 + 0xc, w);
    ::ga2::store<float>(kData_AxlBss + kOffSetting0, x);
    ::ga2::store<float>(kData_AxlBss + kOffSetting0 + 4, y);
    ::ga2::store<float>(kData_AxlBss + kOffSetting0 + 8, z);
}

// orig zettai 0x00231888, mugen-1 0x0024b2e8, mugen-2 0x00233338, eigou-1 0x00257fe8, eigou-2 0x0024c358; cluster 4769
// Stores two floats into slot idx (0 or 1) of the two-float slots; any other index does nothing.
void Axl_SetVec2Slot(float x, float y, uint32_t idx)
{
    if (idx < 2u)
    {
        ::ga2::store<float>(kData_AxlBss + kOffVec2Slots + idx * 16u, x);
        ::ga2::store<float>(kData_AxlBss + kOffVec2Slots + idx * 16u + 4u, y);
    }
}

// orig zettai 0x00228748, mugen-1 0x002421a0, mugen-2 0x0022a1f8, eigou-1 0x0024eea0, eigou-2 0x00243210; cluster 4650
// Stores two words into the slot-table header.
void Axl_SetSlotHeader(uint32_t a, uint32_t b)
{
    bss(0u - 0x2410u) = a;
    bss(0u - 0x240cu) = b;
}

// orig zettai 0x00224ca0, mugen-1 0x0023e6f8, mugen-2 0x00226750, eigou-1 0x0024b3f8, eigou-2 0x0023f768; cluster 4601
// Bit 0 of the word at -0x2dd0 of the state block.
uint32_t Axl_TestStateBit0()
{
    return (bss(0u - 0x2dd0u) & 1u) != 0u ? 1u : 0u;
}

// orig zettai 0x0022f8d8, mugen-1 0x00249330, mugen-2 0x00231388, eigou-1 0x00256030, eigou-2 0x0024a3a0; cluster 4727
// The word at -0x370 of the state block: a pointer to an object (see Axl_SetObjectWord10).
gptr<void> Axl_GetObjectPtr()
{
    return gptr<void>(bss(0u - 0x370u));
}

// orig zettai 0x0022f9d0, mugen-1 0x00249428, mugen-2 0x00231480, eigou-1 0x00256128, eigou-2 0x0024a498; cluster 4731
// Stores a word at +0x10 of the object the pointer at -0x370 of the state block names; returns 1.
uint32_t Axl_SetObjectWord10(uint32_t value)
{
    ::ga2::store<uint32_t>(bss(0u - 0x370u) + 0x10u, value);
    return 1u;
}

// orig zettai 0x0022fa20, mugen-1 0x00249478, mugen-2 0x002314d0, eigou-1 0x00256178, eigou-2 0x0024a4e8; cluster 4733
// Reads the two words at -0x20 and -0x1c of the state block into *a and *b.
void Axl_GetPair(gptr<uint32_t> a, gptr<uint32_t> b)
{
    *a = bss(0u - 0x20u);
    *b = bss(0u - 0x1cu);
}

// orig zettai 0x0022fa40, mugen-1 0x00249498, mugen-2 0x002314f0, eigou-1 0x00256198, eigou-2 0x0024a508; cluster 4734
// Resets the pair read by Axl_GetPair to (0, -1).
void Axl_ResetPair()
{
    bss(0u - 0x1cu) = 0xffffffffu;
    bss(0u - 0x20u) = 0u;
}

// orig zettai 0x00237730, mugen-1 0x00251190, mugen-2 0x002391e0, eigou-1 0x0025de90, eigou-2 0x00252200; cluster 4834
// The doubleword at +0x25c8 of the state block.
uint64_t Axl_GetState64()
{
    return ::ga2::load<uint64_t>(kData_AxlBss + 0x25c8u);
}

// orig zettai 0x002265d8, mugen-1 0x00240030, mugen-2 0x00228088, eigou-1 0x0024cd30, eigou-2 0x002410a0; cluster 4630
// Reads the entry idx (0 or 1; 12 bytes each, at -0x2d00 of the state block) into *a (word 1), *c (word 2), *b (word 0).
// 1 when idx was valid, else 0 and nothing is written.
uint32_t Axl_GetEntry12(uint32_t idx, gptr<uint32_t> a, gptr<uint32_t> c, gptr<uint32_t> b)
{
    if (idx >= 2u)
        return 0u;
    const uint32_t e = kData_AxlBss - 0x2d00u + idx * 12u;
    *a = ::ga2::load<uint32_t>(e + 4u);
    *b = ::ga2::load<uint32_t>(e);
    *c = ::ga2::load<uint32_t>(e + 8u);
    return 1u;
}

// orig zettai 0x00226950, mugen-1 0x002403a8, mugen-2 0x00228400, eigou-1 0x0024d0a8, eigou-2 0x00241418; cluster 4632
// Reads the two halfwords (at +0 and +4) of the 0x50-byte entry idx (0 or 1; at -0x2cc0 of the state block), as
// floats scaled by 1/16, into *x and *y. 1 when idx was valid, else 0.
uint32_t Axl_GetScaledPair(uint32_t idx, gptr<float> x, gptr<float> y)
{
    if (idx >= 2u)
        return 0u;
    const uint32_t e = kData_AxlBss - 0x2cc0u + idx * 0x50u;
    const uint16_t u = ::ga2::load<uint16_t>(e);
    const uint16_t v = ::ga2::load<uint16_t>(e + 4u);
    *x = static_cast<float>(static_cast<int32_t>(u)) * 0.0625f;
    *y = static_cast<float>(static_cast<int32_t>(v)) * 0.0625f;
    return 1u;
}

// orig zettai 0x00230b48, mugen-1 0x0024a5a8, mugen-2 0x002325f8, eigou-1 0x002572a8, eigou-2 0x0024b618; cluster 4751
// Initialises the state block: the two list headers at +0x1d00 and +0x1d10, the flag word (0x48) and the two vector
// slots (0, 0, 1.0, 0).
void Axl_InitState()
{
    const uint32_t base = kData_AxlBss;
    ::ga2::store<uint32_t>(base + 0x1d00 + 8, 0x42u);
    ::ga2::store<uint32_t>(base + 0x1d00 + 0xc, 1u);
    ::ga2::store<uint32_t>(base + 0x1d00 + 0x14, 0u);
    ::ga2::store<uint32_t>(base + 0x1d00, base);
    ::ga2::store<uint32_t>(base + 0x1d90, 0x48u);
    ::ga2::store<uint32_t>(base + 0x1d18, 0x42u);
    ::ga2::store<uint32_t>(base + 0x1d1c, 1u);
    ::ga2::store<uint32_t>(base + 0x1d00 + 0x10, 0u);
    ::ga2::store<uint32_t>(base + 0x1d24, 0u);
    ::ga2::store<uint32_t>(base + 0x1d00 + 4, base + 0x1ce0);
    uint32_t p = base + 0x1d5c;
    for (int32_t i = 1; i >= 0; --i)
    {
        ::ga2::store<uint32_t>(p - 0xc, 0u);
        ::ga2::store<uint32_t>(p - 0x8, 0u);
        ::ga2::store<uint32_t>(p - 0x4, 0x3f800000u);
        ::ga2::store<uint32_t>(p, 0u);
        p += 0x10;
    }
}

// orig zettai 0x00230300, mugen-1 0x00249d60, mugen-2 0x00231db0, eigou-1 0x00256a60, eigou-2 0x0024add0; cluster 4741
// Copies a 200-byte block (the first 192 bytes and then one more quadword) into the static table block at +0x90 and
// +0x220. The source is read with lq: its low four address bits are ignored.
void Axl_SetTableBlock(gptr<const void> srcp)
{
    const uint32_t src = srcp.addr;
    copyBlock64(kData_AxlTab + 0x90u, src);
    copyBlock64(kData_AxlTab + 0xd0u, src + 0x40u);
    copyBlock64(kData_AxlTab + 0x110u, src + 0x80u);
    const uint32_t a = (src + 0xc0u) & ~0xfu;
    const uint64_t lo = ::ga2::load<uint64_t>(a);
    const uint64_t hi = ::ga2::load<uint64_t>(a + 8);
    ::ga2::store<uint64_t>(kData_AxlTab + 0x220u, lo);
    ::ga2::store<uint64_t>(kData_AxlTab + 0x228u, hi);
}

// orig zettai 0x00230390, mugen-1 0x00249df0, mugen-2 0x00231e40, eigou-1 0x00256af0, eigou-2 0x0024ae60; cluster 4742
// Stores two floats into the static table block at +0x210.
void Axl_SetTablePair(float x, float y)
{
    ::ga2::store<float>(kData_AxlTab + 0x214u, y);
    ::ga2::store<float>(kData_AxlTab + 0x210u, x);
}

// orig zettai 0x00230408, mugen-1 0x00249e68, mugen-2 0x00231eb8, eigou-1 0x00256b68, eigou-2 0x0024aed8; cluster 4743
// Copies a 64-byte block (read with lq) into one of two places of the static table block (0: +0x2a0, clears bit 2 of
// the word at +0; 1: +0x2e0, clears bit 3). Any other selector does nothing.
void Axl_SetTableMatrix(gptr<const void> srcp, int32_t which)
{
    const uint32_t src = srcp.addr;
    if (which == 0)
    {
        copyBlock64(kData_AxlTab + 0x2a0u, src);
        tab(0) = tab(0) & 0xfffffffbu;
    }
    else if (which == 1)
    {
        copyBlock64(kData_AxlTab + 0x2e0u, src);
        tab(0) = tab(0) & 0xfffffff7u;
    }
}

// orig zettai 0x002331d8, mugen-1 0x0024cc38, mugen-2 0x00234c88, eigou-1 0x00259938, eigou-2 0x0024dca8; cluster 4793
// Stores a rectangle (x, y, width, height in pixels) as 16-bit corner coordinates in 1/16 pixels plus 8, at +0x530
// (x, y) and +0x540 (x + width, y + height) of the static table block.
void Axl_SetRect(int32_t x, int32_t y, int32_t w, int32_t h)
{
    const uint32_t x2 = static_cast<uint32_t>(x + w) << 4;
    const uint32_t y2 = static_cast<uint32_t>(y + h) << 4;
    ::ga2::store<uint16_t>(kData_AxlTab + 0x542u, static_cast<uint16_t>(y2 + 8u));
    ::ga2::store<uint16_t>(kData_AxlTab + 0x530u, static_cast<uint16_t>((static_cast<uint32_t>(x) << 4) + 8u));
    ::ga2::store<uint16_t>(kData_AxlTab + 0x532u, static_cast<uint16_t>((static_cast<uint32_t>(y) << 4) + 8u));
    ::ga2::store<uint16_t>(kData_AxlTab + 0x540u, static_cast<uint16_t>(x2 + 8u));
}

// orig zettai 0x00233220, mugen-1 0x0024cc80, mugen-2 0x00234cd0, eigou-1 0x00259980, eigou-2 0x0024dcf0; cluster 4794
// Axl_SetRect with float arguments: the corners are truncated (cvt.w.s) after multiplying by 16, no +8.
void Axl_SetRectF(float x, float y, float w, float h)
{
    ::ga2::store<uint16_t>(kData_AxlTab + 0x530u, static_cast<uint16_t>(::ga2::cvtWS(x * 16.0f)));
    ::ga2::store<uint16_t>(kData_AxlTab + 0x532u, static_cast<uint16_t>(::ga2::cvtWS(y * 16.0f)));
    ::ga2::store<uint16_t>(kData_AxlTab + 0x540u, static_cast<uint16_t>(::ga2::cvtWS((x + w) * 16.0f)));
    ::ga2::store<uint16_t>(kData_AxlTab + 0x542u, static_cast<uint16_t>(::ga2::cvtWS((y + h) * 16.0f)));
}
GA2_END_DISC_NS
