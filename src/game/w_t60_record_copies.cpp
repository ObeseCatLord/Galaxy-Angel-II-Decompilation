// t60, game: copies of the 0xdc byte (0xe8 / 0xec on other discs) records that hold three CFixString<30> members (class
// t10CFixString2ZUsUs_30_: 30 characters, the 16-bit length at +0x20, the vtable pointer at +0x24; kData_VtblFixString30).
// C06630 fills a range with copies of one record, C06631 copies a range, C06632 fills `count` records. The record layout moves
// by disc: zettai and mugen-2 (layout A), mugen-1 and eigou-2 (layout B: 12 bytes more in the middle), eigou-1 (layout C: one
// word more and the third string moved by 4).
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // Record layout of the disc: the unaligned block copy at +0x14 runs kBlocks 12 byte pieces, then a word at kW50, the string
    // members at kFsA, kFsB, kFsC (each 0x28 bytes), words at kW7C, kW80, (kWB8 on eigou-1) and the last two words kWD4, kWD8.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kFsA = 0x60, kW7C = 0x88, kW80 = 0x8c, kFsB = 0x90, kWB8 = 0xb8, kFsC = 0xbc,
                       kWD4 = 0xe4, kWD8 = 0xe8, kStride = 0xec;
    constexpr bool kHasB8 = true;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kFsA = 0x60, kW7C = 0x88, kW80 = 0x8c, kFsB = 0x90, kWB8 = 0, kFsC = 0xb8,
                       kWD4 = 0xe0, kWD8 = 0xe4, kStride = 0xe8;
    constexpr bool kHasB8 = false;
#else
    constexpr uint32_t kBlocks = 5, kW50 = 0x50, kFsA = 0x54, kW7C = 0x7c, kW80 = 0x80, kFsB = 0x84, kWB8 = 0, kFsC = 0xac,
                       kWD4 = 0xd4, kWD8 = 0xd8, kStride = 0xdc;
    constexpr bool kHasB8 = false;
#endif

    // A word made by ADDIU/ADDU or loaded with LW lives sign-extended in its 64 bit register.
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    uint32_t rd(uint32_t a) { return field<uint32_t>(gptr<void>(a), 0u); }
    void wr(uint32_t a, uint32_t v) { field<uint32_t>(gptr<void>(a), 0u) = v; }
    uint32_t lhu(uint32_t a) { return field<uint16_t>(gptr<void>(a), 0u); }
    void sh(uint32_t a, uint32_t v) { field<uint16_t>(gptr<void>(a), 0u) = static_cast<uint16_t>(v); }
    void copyString(uint32_t d, uint32_t s, uint32_t count)
    {
        (void)Libc_memcpy(gptr<void>(d), gptr<const void>(s), count);
    }

    // the five words at +0 .. +0x10 (loaded and stored one after the other) and the 12 byte pieces from +0x14 (an 8 byte unaligned
    // load/store pair and a 4 byte one, both loaded before they are stored)
    void copyHead(uint32_t d, uint32_t s)
    {
        for (uint32_t o = 0; o <= 0x10u; o += 4u)
            wr(d + o, rd(s + o));
        uint32_t from = s + 0x14u, to = d + 0x14u;
        for (uint32_t i = 0; i < kBlocks; ++i)
        {
            uint64_t eight;
            uint32_t four;
            std::memcpy(&eight, &at<uint8_t>(from), 8);
            std::memcpy(&four, &at<uint8_t>(from + 8u), 4);
            std::memcpy(&at<uint8_t>(to), &eight, 8);
            std::memcpy(&at<uint8_t>(to + 8u), &four, 4);
            from += 12u;
            to += 12u;
        }
    }
} // namespace

// orig zettai 0x002969b8, mugen-1 0x002b2e70, mugen-2 0x002984c8, eigou-1 0x002c0ec8, eigou-2 0x002b3ef0; cluster C06630
// descriptive name: uninitialized fill of the records [first, last) with copies of the record at src (the copy constructor of the
// record: the head and the words, and the three CFixString<30> members by memcpy of length + 1 bytes (length = the 16-bit word
// at +0x20, read before the memcpy and again after it for the copy) without touching their vtable word). first and last are whole
// registers (beq/bne on them); no value is returned (v0 is left over).
void Game_FillRecordRange_C06630(uint64_t first, uint64_t last, gptr<const void> src)
{
    uint64_t s2 = first;
    const uint32_t s = src.addr;
    if (s2 == last)
        return;
    do
    {
        const uint32_t d = static_cast<uint32_t>(s2);
        copyHead(d, s);
        const uint32_t v0 = rd(s + kW50);
        uint32_t a2 = lhu(s + kFsA + 0x20u) + 1u;
        wr(d + kW50, v0);
        copyString(d + kFsA, s + kFsA, a2);
        uint32_t v1 = lhu(s + kFsA + 0x20u);
        const uint32_t a3 = rd(s + kW7C);
        sh(d + kFsA + 0x20u, v1);
        const uint32_t v0b = rd(s + kW80);
        a2 = lhu(s + kFsB + 0x20u) + 1u;
        wr(d + kW7C, a3);
        wr(d + kW80, v0b);
        copyString(d + kFsB, s + kFsB, a2);
        v1 = lhu(s + kFsB + 0x20u);
        if (kHasB8)
        {
            const uint32_t w = rd(s + kWB8);
            sh(d + kFsB + 0x20u, v1);
            wr(d + kWB8, w);
            a2 = lhu(s + kFsC + 0x20u) + 1u;
        }
        else
        {
            sh(d + kFsB + 0x20u, v1);
            a2 = lhu(s + kFsC + 0x20u) + 1u;
        }
        copyString(d + kFsC, s + kFsC, a2);
        const uint32_t last16 = lhu(s + kFsC + 0x20u);
        const uint32_t w1 = rd(s + kWD4), w2 = rd(s + kWD8);
        wr(d + kWD4, w1);
        wr(d + kWD8, w2);
        s2 = widen(d + kStride);
        sh(d + kFsC + 0x20u, last16); // the delay slot of the loop branch
    } while (s2 != last);
}

// orig zettai 0x00296b38, mugen-1 0x002b2ff0, mugen-2 0x00298648, eigou-1 0x002c1050, eigou-2 0x002b4070; cluster C06631
// descriptive name: uninitialized copy of the records [first, last) to dest (the record copy of C06630, but each string member's
// vtable word (kData_VtblFixString30) is stored at +0x24 before the memcpy of the member). A null dest entry is not written
// (dest still advances). Returns the advanced dest. first, last and dest are whole registers.
uint64_t Game_CopyRecordRange_C06631(uint64_t first, uint64_t last, uint64_t dest)
{
    uint64_t s5 = first, s4 = dest;
    if (s5 == last)
        return s4;
    do
    {
        const uint32_t s = static_cast<uint32_t>(s5);
        const uint32_t d = static_cast<uint32_t>(s4);
        if (s4 != 0u)
        {
            copyHead(d, s);
            const uint32_t v0 = rd(s + kW50);
            uint32_t a2 = lhu(s + kFsA + 0x20u) + 1u;
            wr(d + kFsA + 0x24u, kData_VtblFixString30);
            wr(d + kW50, v0);
            copyString(d + kFsA, s + kFsA, a2);
            uint32_t v1 = lhu(s + kFsA + 0x20u);
            const uint32_t a3 = rd(s + kW7C);
            sh(d + kFsA + 0x20u, v1);
            const uint32_t v0b = rd(s + kW80);
            a2 = lhu(s + kFsB + 0x20u) + 1u;
            wr(d + kW7C, a3);
            wr(d + kW80, v0b);
            wr(d + kFsB + 0x24u, kData_VtblFixString30); // the delay slot of the call
            copyString(d + kFsB, s + kFsB, a2);
            v1 = lhu(s + kFsB + 0x20u);
            if (kHasB8)
            {
                const uint32_t w = rd(s + kWB8);
                sh(d + kFsB + 0x20u, v1);
                wr(d + kWB8, w);
                a2 = lhu(s + kFsC + 0x20u) + 1u;
                wr(d + kFsC + 0x24u, kData_VtblFixString30);
            }
            else
            {
                wr(d + kFsC + 0x24u, kData_VtblFixString30);
                sh(d + kFsB + 0x20u, v1);
                a2 = lhu(s + kFsC + 0x20u) + 1u;
            }
            copyString(d + kFsC, s + kFsC, a2);
            v1 = lhu(s + kFsC + 0x20u);
            const uint32_t w1 = rd(s + kWD4), w2 = rd(s + kWD8);
            sh(d + kFsC + 0x20u, v1);
            wr(d + kWD4, w1);
            wr(d + kWD8, w2);
        }
        s5 = widen(s + kStride);
        s4 = widen(d + kStride);
    } while (s5 != last);
    return s4;
}

// orig zettai 0x00296cc8, mugen-1 0x002b3180, mugen-2 0x002987d8, eigou-1 0x002c11e8, eigou-2 0x002b4200; cluster C06632
// descriptive name: uninitialized fill of `count` records from dest with copies of the record at src (C06631's copy; the source
// is read again for each record). A null dest entry is skipped. count and dest are whole registers (beqz on them, count
// decremented by an addiu); returns the advanced dest. The listing keeps the address of src's first string at its stack slot 0
// and reloads it; the value is src + kFsA.
uint64_t Game_FillRecords_C06632(uint64_t dest, uint64_t count, gptr<const void> src)
{
    uint64_t s3 = dest, s6 = count;
    const uint32_t s = src.addr;
    if (s6 == 0u)
        return s3;
    do
    {
        const uint32_t d = static_cast<uint32_t>(s3);
        if (s3 != 0u)
        {
            copyHead(d, s);
            const uint32_t v0 = rd(s + kW50);
            wr(d + kW50, v0);
            uint32_t a2 = lhu(s + kFsA + 0x20u) + 1u;
            wr(d + kFsA + 0x24u, kData_VtblFixString30);
            copyString(d + kFsA, s + kFsA, a2);
            const uint32_t a3 = rd(s + kW7C);
            const uint32_t v0b = rd(s + kW80);
            uint32_t v1 = lhu(s + kFsA + 0x20u);
            wr(d + kW80, v0b);
            sh(d + kFsA + 0x20u, v1);
            wr(d + kW7C, a3);
            a2 = lhu(s + kFsB + 0x20u) + 1u;
            wr(d + kFsB + 0x24u, kData_VtblFixString30);
            copyString(d + kFsB, s + kFsB, a2);
            v1 = lhu(s + kFsB + 0x20u);
            if (kHasB8)
            {
                const uint32_t w = rd(s + kWB8);
                sh(d + kFsB + 0x20u, v1);
                wr(d + kWB8, w);
                a2 = lhu(s + kFsC + 0x20u) + 1u;
                wr(d + kFsC + 0x24u, kData_VtblFixString30);
            }
            else
            {
                sh(d + kFsB + 0x20u, v1);
                wr(d + kFsC + 0x24u, kData_VtblFixString30);
                a2 = lhu(s + kFsC + 0x20u) + 1u;
            }
            copyString(d + kFsC, s + kFsC, a2);
            v1 = lhu(s + kFsC + 0x20u);
            const uint32_t w1 = rd(s + kWD4), w2 = rd(s + kWD8);
            sh(d + kFsC + 0x20u, v1);
            wr(d + kWD4, w1);
            wr(d + kWD8, w2);
        }
        s6 = widen(static_cast<uint32_t>(s6) - 1u);
        s3 = widen(d + kStride);
    } while (s6 != 0u);
    return s3;
}
GA2_END_DISC_NS
