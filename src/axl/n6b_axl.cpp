// Axl library functions of group B (N6): the blit state readers (the block at kData_BlitState_2cfa28 that Gs_EmitImageUploadPackets
// reads), a byte table setter and the sprite rectangle packet builder. Nothing here declines; every callee is native.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // The sign-extended 64-bit value of a 32-bit register result.
    inline uint64_t sx(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
    inline int32_t shl(int32_t v, unsigned n) { return static_cast<int32_t>(static_cast<uint32_t>(v) << n); }
}

// orig zettai 0x0024eea0, mugen-1 0x00268aa0, mugen-2 0x00250950, eigou-1 0x00275818, eigou-2 0x00269b10; cluster 5253
// The word the pointer at +0x40 points to.
uint32_t Axl_GetWordOfWord40(gptr<void> self)
{
    const uint32_t p = field<uint32_t>(self, 0x40);
    return at<uint32_t>(p);
}

// orig zettai 0x00244830, mugen-1 0x0025e430, mugen-2 0x002462e0, eigou-1 0x0026b138, eigou-2 0x0025f4a0; cluster 5037
// A status of the blit state block (kData_BlitState_2cfa28) from its mode word at +0: with mode 1, 1 when the word +0x110 is 3 else 0; with
// mode 2, the result of Axl_GetWordOfWord40 on the block + 8; with any other mode 1.
uint32_t Axl_GetBlitModeResult()
{
    const uint32_t blk = kData_BlitState_2cfa28;
    const uint32_t mode = at<uint32_t>(blk);
    if (mode == 1u)
        return (at<uint32_t>(blk + 0x110u) ^ 3u) == 0u ? 1u : 0u;
    if (mode != 2u)
        return 1u;
    return Axl_GetWordOfWord40(gptr<void>(blk + 8u));
}

// orig zettai 0x00245800, mugen-1 0x0025f400, mugen-2 0x002472b0, eigou-1 0x0026c140, eigou-2 0x00260470; cluster 5068
// 1 unless the signed word at +0x58 is below the signed word at +0x4c.
uint32_t Axl_IsWord58NotBelow4C(gptr<void> p)
{
    const int32_t a = field<int32_t>(p, 0x4c);
    const int32_t b = field<int32_t>(p, 0x58);
    return (b < a) ? 0u : 1u;
}

// orig zettai 0x002449f0, mugen-1 0x0025e5f0, mugen-2 0x002464a0, eigou-1 0x0026b308, eigou-2 0x0025f660; cluster 5047
// 1 when the word at +0x19c of the blit state block (kData_BlitState_2cfa28) is 0, else Axl_IsWord58NotBelow4C of the sub-block at +0x118
// (a tail call).
uint32_t Axl_IsBlitRangeValid()
{
    const uint32_t blk = kData_BlitState_2cfa28;
    if (at<uint32_t>(blk + 0x19cu) == 0u)
        return 1u;
    return Axl_IsWord58NotBelow4C(gptr<void>(blk + 0x118u));
}

// orig zettai 0x00232ac0, mugen-1 0x0024c520, mugen-2 0x00234570, eigou-1 0x00259220, eigou-2 0x0024d590; cluster 4784
// Stores the low bytes of sixteen word arguments into the byte table kData_ByteTable_2cf630: the first four (a0-a3) at +0x18..+0x1b,
// the next four (t0-t3) at +0x28..+0x2b, the stack arguments 9..12 at +0x38..+0x3b and 13..16 at +0x48..+0x4b. No result (the original
// leaves the table address in v0).
void Axl_SetByteTable(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1, uint32_t t2, uint32_t t3,
                      uint32_t s0, uint32_t s1, uint32_t s2, uint32_t s3, uint32_t s4, uint32_t s5, uint32_t s6, uint32_t s7)
{
    const uint32_t t = kData_ByteTable_2cf630;
    at<uint8_t>(t + 0x38u) = static_cast<uint8_t>(s0);
    at<uint8_t>(t + 0x49u) = static_cast<uint8_t>(s5);
    at<uint8_t>(t + 0x4au) = static_cast<uint8_t>(s6);
    at<uint8_t>(t + 0x4bu) = static_cast<uint8_t>(s7);
    at<uint8_t>(t + 0x18u) = static_cast<uint8_t>(a0);
    at<uint8_t>(t + 0x19u) = static_cast<uint8_t>(a1);
    at<uint8_t>(t + 0x1au) = static_cast<uint8_t>(a2);
    at<uint8_t>(t + 0x1bu) = static_cast<uint8_t>(a3);
    at<uint8_t>(t + 0x28u) = static_cast<uint8_t>(t0);
    at<uint8_t>(t + 0x29u) = static_cast<uint8_t>(t1);
    at<uint8_t>(t + 0x2au) = static_cast<uint8_t>(t2);
    at<uint8_t>(t + 0x2bu) = static_cast<uint8_t>(t3);
    at<uint8_t>(t + 0x39u) = static_cast<uint8_t>(s1);
    at<uint8_t>(t + 0x3au) = static_cast<uint8_t>(s2);
    at<uint8_t>(t + 0x3bu) = static_cast<uint8_t>(s3);
    at<uint8_t>(t + 0x48u) = static_cast<uint8_t>(s4);
}

// orig zettai 0x00229040, mugen-1 0x00242a98, mugen-2 0x0022aaf0, eigou-1 0x0024f798, eigou-2 0x00243b08; cluster 4659
// Writes a GIF packet that fills the rectangle (x, y, w, h) with the colour (r, g, b, a) as sprites into the packet buffer at pkt
// (quadword stores: the buffer may be a scratchpad packet). Layout: a header tag at pkt + 0 (written last), then the quadwords
// 0x47 (the value 0x30000, 0x31001 or 0x32001 chosen by flagA and flagB), 0x18, 0x40 (the clip rectangle x | (y + h - 1) << 48 |
// y << 32 | (x + w - 1) << 16), 0x45, 6, and the colour (RGBA bytes | Q = 1.0 | 1) as the GS state; then the sprites as
// pairs of XYZ2 quadwords (register 5): the rectangle is cut into columns at 64 pixel boundaries (a leading strip from x up to the
// first multiple of 64 when x is not on one, 64 pixel wide strips, a trailing strip to x + w), or one strip when no boundary lies
// inside. Coordinates are written in 12.4 fixed point (x << 4 | y << 20). The header tag is (the quadword count - 1) | 0x8000 |
// 1 << 60 with 0xe in its upper half. Returns the number of quadwords written (header included). The argument unk_s8 is the
// stack argument 10 (not read); a is the stack argument 9 (its low byte), flagA and flagB the stack arguments 11 and 12.
int32_t Axl_BuildRectSpritePacket(uint32_t pkt, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t r, uint32_t g, uint32_t b,
                                  uint32_t a, uint32_t unk_s8, uint32_t flagA, uint32_t flagB)
{
    const uint32_t s3 = pkt;
    uint32_t t4 = pkt + 0x10u;
    const uint64_t t6 = sx(x);
    const uint64_t t8 = sx(y);
    const uint64_t s0 = g & 0xffu;
    const uint64_t s1 = r & 0xffu;
    const uint64_t t5c = b & 0xffu;
    const uint64_t s2 = a & 0xffu;
    uint64_t gifWord;
    if (flagA != 0u && flagB != 0u)
        gifWord = 0x30000u;
    else if (flagA != 0u)
        gifWord = 0x31001u;
    else
        gifWord = 0x32001u;
    const int32_t t7 = static_cast<int32_t>(static_cast<uint32_t>(x) + static_cast<uint32_t>(w));
    const int32_t t9 = static_cast<int32_t>(static_cast<uint32_t>(y) + static_cast<uint32_t>(h));
    uint64_t a1r = sx(t9 - 1);
    uint64_t v1r = sx(t7 - 1);
    v1r <<= 16;
    const int32_t t0 = x + 0x3f;
    a1r <<= 48;
    uint64_t a0r = t8 << 32;
    ::ga2::store128(t4, _mm_set_epi64x(0x47, static_cast<long long>(gifWord)));
    t4 += 0x10u;
    a0r |= v1r;
    const bool t0neg = t0 < 0;
    const bool t7neg = t7 < 0;
    a1r = t6 | a1r;
    const int32_t t3v = x + 0x7e;
    const int32_t t2v = t7 + 0x3f;
    int32_t a3 = t7;
    ::ga2::store128(t4, _mm_set_epi64x(0x18, 0));
    t4 += 0x10u;
    a1r |= a0r;
    uint64_t colour = 0x3f80000000000000ull;
    int32_t t0v = t0neg ? t3v : t0;
    uint64_t a2c = t5c << 16;
    if (t7neg)
        a3 = t2v;
    const uint64_t t1c = s0 << 8;
    ::ga2::store128(t4, _mm_set_epi64x(0x40, static_cast<long long>(a1r)));
    t4 += 0x10u;
    colour = s1 | colour;
    a2c |= t1c;
    const int32_t t0s = t0v >> 6;
    a3 >>= 6;
    ::ga2::store128(t4, _mm_set_epi64x(0x45, 0));
    t4 += 0x10u;
    colour |= a2c;
    const uint64_t alpha = s2 << 24;
    a3 = shl(a3, 6);
    const int32_t t5r = shl(t0s, 6);
    ::ga2::store128(t4, _mm_set_epi64x(0, 6));
    t4 += 0x10u;
    colour |= alpha;
    const bool narrow = a3 < t5r;
    ::ga2::store128(t4, _mm_set_epi64x(1, static_cast<long long>(colour)));
    t4 += 0x10u;

    // One strip of two XYZ2 quadwords: (xs, y) and (xe, y + h) in 12.4 fixed point (xs and xe already shifted).
    auto strip = [&](int32_t xs, int32_t xe) {
        const uint64_t lo1 = sx(xs) | (sx(shl(y, 4)) << 16);
        const uint64_t lo2 = sx(xe) | (sx(shl(t9, 4)) << 16);
        ::ga2::store128(t4, _mm_set_epi64x(5, static_cast<long long>(lo1)));
        ::ga2::store128(t4 + 0x10u, _mm_set_epi64x(5, static_cast<long long>(lo2)));
        t4 += 0x20u;
    };

    if (narrow)
    {
        strip(shl(x, 4), shl(t7, 4));
    }
    else
    {
        if (sx(t5r) != t6)
            strip(shl(x, 4), shl(t0s, 10));
        int32_t cur = t5r;
        if (cur < a3)
        {
            do
            {
                const int32_t next = cur + 0x40;
                strip(shl(cur, 4), shl(next, 4));
                cur = next;
            } while (cur < a3);
        }
        if (a3 != t7)
            strip(shl(a3, 4), shl(t7, 4));
    }

    int32_t count = static_cast<int32_t>(t4 - s3) >> 4;
    count -= 1;
    uint64_t head = static_cast<uint64_t>(static_cast<uint32_t>(count) | 0x8000u);
    head |= 0x1000000000000000ull;
    ::ga2::store128(s3, _mm_set_epi64x(0xe, static_cast<long long>(head)));
    return static_cast<int32_t>(t4 - pkt) >> 4;
}
GA2_END_DISC_NS
