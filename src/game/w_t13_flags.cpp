// Small table and flag functions of the game proper (wave t13): a three-byte record flag setter family, a threshold search, a
// slot state step, a ring of id/value pairs and a four-way state code. Per-disc numbers (record base, index threshold) are
// taken from the instruction listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t13.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int32_t kLowLimit = 8;       // slti a1, 8: an index below it is used as given
    constexpr int32_t kBias = 0x2B;        // 0x33..0x38 map to 8..13
    constexpr uint32_t kRecBase = 0x8554;
#else
    constexpr int32_t kLowLimit = 6;       // slti a1, 6
    constexpr int32_t kBias = 0x2D;        // 0x33..0x38 map to 6..11
    constexpr uint32_t kRecBase = 0x89E4;
#endif

    // The record index the four setters share. slti tests the whole 64-bit register: below the limit the register itself is
    // the index (and only an all-ones register equals -1); otherwise the low word decides (addiu/sltiu): low - bias for
    // 0x33..0x38, else -1. The record address uses the low word (sll/addu).
    int64_t recordIndex(int64_t idx)
    {
        if (idx < kLowLimit)
            return idx;
        const uint32_t lo = static_cast<uint32_t>(idx);
        if (lo - 0x33u < 6u)
            return static_cast<int32_t>(lo - static_cast<uint32_t>(kBias));
        return -1;
    }

    // The byte at self + 0x89e4 (0x8554) + index * 3.
    uint8_t &recordByte(gptr<void> self, int32_t index)
    {
        return field<uint8_t>(self, static_cast<uint32_t>(index) * 3u + kRecBase);
    }
}

// orig zettai 0x0015a058, mugen-1 0x00160a10, mugen-2 0x0015baf8, eigou-2 0x00161488; cluster C06789
// Sets (on != 0, the whole 64-bit register as the listing tests it) or clears bit 0 of the flag byte of the three-byte record
// idx (see recordIndex); nothing for an index that maps to -1.
void Game_SetRecordFlag1(gptr<void> self, int64_t idx, int64_t on)
{
    const int64_t i = recordIndex(idx);
    if (i == -1)
        return;
    uint8_t &b = recordByte(self, static_cast<int32_t>(i));
    if (on != 0)
        b = static_cast<uint8_t>(b | 0x01u);
    else
        b = static_cast<uint8_t>(b & 0xFEu);
}

// orig zettai 0x0015a0d0, mugen-1 0x00160a88, mugen-2 0x0015bb70, eigou-2 0x00161500; cluster C06790
// As Game_SetRecordFlag1 for bit 1.
void Game_SetRecordFlag2(gptr<void> self, int64_t idx, int64_t on)
{
    const int64_t i = recordIndex(idx);
    if (i == -1)
        return;
    uint8_t &b = recordByte(self, static_cast<int32_t>(i));
    if (on != 0)
        b = static_cast<uint8_t>(b | 0x02u);
    else
        b = static_cast<uint8_t>(b & 0xFDu);
}

// orig zettai 0x0015a148, mugen-1 0x00160b00, mugen-2 0x0015bbe8, eigou-2 0x00161578; cluster C06791
// As Game_SetRecordFlag1 for bit 2.
void Game_SetRecordFlag4(gptr<void> self, int64_t idx, int64_t on)
{
    const int64_t i = recordIndex(idx);
    if (i == -1)
        return;
    uint8_t &b = recordByte(self, static_cast<int32_t>(i));
    if (on != 0)
        b = static_cast<uint8_t>(b | 0x04u);
    else
        b = static_cast<uint8_t>(b & 0xFBu);
}

// orig zettai 0x0015a1c0, mugen-1 0x00160b78, mugen-2 0x0015bc60, eigou-2 0x001615f0; cluster C06792
// As Game_SetRecordFlag1 for bit 3.
void Game_SetRecordFlag8(gptr<void> self, int64_t idx, int64_t on)
{
    const int64_t i = recordIndex(idx);
    if (i == -1)
        return;
    uint8_t &b = recordByte(self, static_cast<int32_t>(i));
    if (on != 0)
        b = static_cast<uint8_t>(b | 0x08u);
    else
        b = static_cast<uint8_t>(b & 0xF7u);
}

// orig zettai 0x0015a560, mugen-1 0x00160f18, mugen-2 0x0015c000, eigou-1 0x00162f60, eigou-2 0x00161990; cluster C01600
// The index of the first of the five signed thresholds (a table in the program's data, copied to the stack by the
// original) that is greater than value (signed); 5 when none is.
int32_t Game_FindThresholdIndex5(int32_t value)
{
    for (int32_t i = 0; i < 5; ++i)
    {
        if (value < field<int32_t>(gptr<void>(kData_ThresholdTable5_2decf0), static_cast<uint32_t>(i) * 4u))
            return i;
    }
    return 5;
}

// orig zettai 0x00169a30, mugen-1 0x00174460, mugen-2 0x0016b4d0, eigou-1 0x00178120, eigou-2 0x00174f80; cluster C01820
// Slot (id & 0xff) of three 0x38-byte slots at +0x10 (the listing forms record = self + slot * 0x38 + 0x10): when that
// index is below 3, the record's word at +0xc equals id and the slot's word at self + slot * 0x38 + 0x14 is 2, the record's
// word at +4 (the same word, +0x14 of the slot) is set to 3.
void Game_PromoteSlotState2To3(gptr<void> self, uint32_t id)
{
    const uint32_t slot = id & 0xFFu;
    if (slot >= 3u)
        return;
    const uint32_t rec = self.addr + slot * 0x38u + 0x10u;
    if (field<uint32_t>(gptr<void>(rec), 0xC) != id)
        return;
    if (field<uint32_t>(gptr<void>(self.addr + slot * 0x38u), 0x14) != 2u)
        return;
    field<uint32_t>(gptr<void>(rec), 4) = 3u;
}

// orig zettai 0x00169bd0, mugen-1 0x00174600, mugen-2 0x0016b670, eigou-1 0x001782c0, eigou-2 0x00175120; cluster C01826
// A ring of sixteen (id, value) word pairs with the write position in the word at +0x80: an earlier pair with the same id
// (the first one found) gets id -2, then the new pair is written at the position and the position advances (back to 0 at 16).
void Game_PushIdPairRing(gptr<void> self, int32_t id, int32_t value)
{
    if (field<int32_t>(self, 0) == id)
    {
        field<int32_t>(self, 0) = -2;
    }
    else
    {
        for (int32_t i = 1; i < 0x10; ++i)
        {
            if (field<int32_t>(self, static_cast<uint32_t>(i) << 3) == id)
            {
                field<int32_t>(self, static_cast<uint32_t>(i) << 3) = -2;
                break;
            }
        }
    }
    // the position word is read again before each use (the stores may land on it)
    field<int32_t>(self, static_cast<uint32_t>(field<int32_t>(self, 0x80)) << 3) = id;
    field<int32_t>(self, (static_cast<uint32_t>(field<int32_t>(self, 0x80)) << 3) + 4u) = value;
    const int32_t next = field<int32_t>(self, 0x80) + 1;
    field<int32_t>(self, 0x80) = next;
    if (next >= 0x10)
        field<int32_t>(self, 0x80) = 0;
}

// orig eigou-1 0x001925e8; cluster C02184
// A code from two numbers: 1 when b == 1; 3 when b == 2; otherwise 2 when a (unsigned 64-bit) is at least 2 and 0 when it is not.
uint32_t Game_StateCode2184(uint64_t a, int32_t b)
{
    if (b == 1)
        return 1u;
    if (b == 2)
        return 3u;
    return a >= 2u ? 2u : 0u;
}
GA2_END_DISC_NS
