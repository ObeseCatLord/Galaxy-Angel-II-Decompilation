// Small game-proper functions of wave t45: a keyed range lookup over four record groups, a random float in [0, 1], and
// two eigou-1 only helpers that read the game object's slot table (+0x178) and stream state. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t45.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    float floatFromBits(uint32_t b)
    {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    }
}

// orig zettai 0x001f1d18, mugen-1 0x0020b140, mugen-2 0x001f37d0, eigou-1 0x00217768, eigou-2 0x0020bea0; cluster C03890
// Four groups: the count of group g is the word at self + 4 * g, its records (0x58 bytes each) start at self + 0x10 + 0x580 * g.
// The first record whose word at +4 equals key gives the word at +8, unless both range words (+0xc low, +0x10 high) and value
// are non-negative and value lies outside [low, high]: then -1. No record in any group: -1. key and value are 64 bit registers.
int32_t Game_LookupGroupedEntry_C03890(gptr<void> self, int64_t key, int64_t value)
{
    for (int32_t g = 0; g < 4; ++g)
    {
        const int32_t count = field<int32_t>(self, static_cast<uint32_t>(g) * 4u);
        uint32_t rec = self.addr + static_cast<uint32_t>(g) * 0x580u + 0x10u;
        for (int32_t i = 0; i < count; ++i, rec += 0x58u)
        {
            const gptr<void> r(rec);
            if (static_cast<int64_t>(field<int32_t>(r, 4)) != key)
                continue;
            const int32_t low = field<int32_t>(r, 0xc);
            if (low < 0)
                return field<int32_t>(r, 8);
            const int32_t high = field<int32_t>(r, 0x10);
            if (high < 0)
                return field<int32_t>(r, 8);
            if (value < 0)
                return field<int32_t>(r, 8);
            if (value < static_cast<int64_t>(low))
                return -1;
            if (static_cast<int64_t>(high) < value)
                return -1;
            return field<int32_t>(r, 8);
        }
    }
    return -1;
}

// orig zettai 0x00178c18, mugen-1 0x00183998, mugen-2 0x0017a6b8, eigou-1 0x001878b8, eigou-2 0x001844b8; cluster C02029
// (float)(int)Axl_NextRandomFromGlobalState() / 2147483520.0f (0x4effffff).
float Game_RandomFloatScaled_C02029()
{
    const uint32_t r = Axl_NextRandomFromGlobalState();
    const float f = static_cast<float>(static_cast<int32_t>(r));
    return ::ga2::fdivS(f, floatFromBits(0x4effffffu));
}

// orig zettai 0x001fc078, mugen-1 0x00215628, mugen-2 0x001fdb20, eigou-1 0x00221fa0, eigou-2 0x00216388; cluster C04010
// Searches the table kData_Tbl_C04010 of 11 pairs (word key, word value) for the key (a 64 bit register compared with the
// sign extended word) and returns the value of the first pair, 14 when there is none. The original first copies the 0x58 byte table to its
// frame (dead stack) and searches the copy; the table is constant data so the search reads it in place.
int32_t Game_MapKeyToCode_C04010(int64_t key)
{
    for (uint32_t i = 0; i < 11u; ++i)
    {
        if (static_cast<int64_t>(at<int32_t>(kData_Tbl_C04010 + i * 8u)) == key)
            return at<int32_t>(kData_Tbl_C04010 + i * 8u + 4u);
    }
    return 14;
}

// orig zettai 0x00159f28, mugen-1 0x001608e0, mugen-2 0x0015b9c8, eigou-1 0x001629d8, eigou-2 0x00161358; cluster C01584
// descriptive name: n = C01601(first, second); when n is not negative the 0x124 byte record n of the array at self + 0x5c44
// (+0x5c84 on eigou-1) is copied to self + 0x5b20 (+0x5b60 on eigou-1). Source and destination never overlap (0x124 apart at least).
void Game_CopyRecordByLookup_C01584(gptr<void> self, int32_t first, int32_t second)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDst = 0x5b60u, kSrc = 0x5c84u;
#else
    constexpr uint32_t kDst = 0x5b20u, kSrc = 0x5c44u;
#endif
    const int32_t n = C01601(first, second);
    if (n < 0)
        return;
    uint32_t src = self.addr + static_cast<uint32_t>(n) * 0x124u + kSrc;
    uint32_t dst = self.addr + kDst;
    for (uint32_t i = 0; i < 0x124u; ++i)
        field<uint8_t>(gptr<void>(dst), i) = field<uint8_t>(gptr<void>(src), i);
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00171c28; cluster C01676
// For slot ids 1..6 the first non-null pointer of the 100 word table at game + 0x178 whose word at +0x170 equals the id is
// the slot. A found slot counts; when its word at +0x200 (a) is positive and its word at +0x754 (b) non-negative it also adds
// cvt.w.s((float)(a - b) / (float)a * 100000.0f) if that is not negative. Returns the sum divided by the count (signed 32 bit
// division), rounded to the nearest integer as cvt.w.s(x + 0.5f) (x - 0.5f for a negative x); 0 when no slot was found.
int32_t Game_AverageSlotRatio_C01676()
{
    const float scale = floatFromBits(0x47c35000u); // 100000.0f
    int32_t count = 0;
    uint32_t sum = 0;
    for (int32_t id = 1; id < 7; ++id)
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        uint32_t slot = 0;
        for (int32_t i = 0; i < 100; ++i)
        {
            const uint32_t p = field<uint32_t>(game, 0x178u + static_cast<uint32_t>(i) * 4u);
            if (p != 0 && field<int32_t>(gptr<void>(p), 0x170) == id)
            {
                slot = p;
                break;
            }
        }
        if (slot == 0)
            continue;
        const gptr<void> s(slot);
        const int32_t a = field<int32_t>(s, 0x200);
        uint32_t add = 0;
        if (a > 0)
        {
            const int32_t b = field<int32_t>(s, 0x754);
            if (b >= 0)
            {
                const float fa = static_cast<float>(a);
                const float fd = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(a) - static_cast<uint32_t>(b)));
                float q = ::ga2::fdivS(fd, fa);
                q = q * scale;
                const int32_t v = ::ga2::cvtWS(q);
                if (v >= 0)
                    add = static_cast<uint32_t>(v);
            }
        }
        sum += add;
        count += 1;
    }
    if (count == 0)
        return 0;
    const int32_t avg = static_cast<int32_t>(sum) / count;
    const float f1 = static_cast<float>(avg);
    const float half = floatFromBits(0x3f000000u);
    if (0.0f <= f1)
        return ::ga2::cvtWS(f1 + half);
    return ::ga2::cvtWS(f1 - half); // UNVERIFIED: the average of non-negative terms is never negative
}

// orig eigou-1 0x001c6fc8; cluster C02826
// The two signed bytes Common_GetIndexedByte2B(self, 0) and (self, 1) name slots of the game object's table
// (Game_GetTableWord174; a negative byte takes the word +0x5fc of the game object instead, no slot when that is not positive).
// When both slots exist, each has non-zero words +0x3ec and positive +0x208, and the first's word +0x360 is the second slot:
// seek self to its first table word (Common_SeekStream(self, Common_GetTableWord(self, 0))). Returns 0.
uint32_t Game_SeekStreamIfSlotsLinked_C02826(gptr<void> self)
{
    const int32_t b0 = Common_GetIndexedByte2B(self, 0u);
    const int32_t b1 = Common_GetIndexedByte2B(self, 1u);
    uint32_t slotA = 0;
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        int32_t idx = b0;
        bool call = true;
        if (b0 < 0)
        {
            idx = field<int32_t>(game, 0x5fc);
            call = idx > 0;
        }
        if (call)
            slotA = Game_GetTableWord174(game, idx);
    }
    uint32_t slotB = 0;
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
        int32_t idx = b1;
        bool call = true;
        if (b1 < 0)
        {
            idx = field<int32_t>(game, 0x5fc);
            call = idx > 0;
        }
        if (call)
            slotB = Game_GetTableWord174(game, idx);
    }
    if (slotA == 0)
        return 0u;
    const gptr<void> a(slotA);
    if (field<int32_t>(a, 0x3ec) == 0)
        return 0u;
    if (field<int32_t>(a, 0x208) <= 0)
        return 0u;
    if (slotB == 0)
        return 0u;
    const gptr<void> b(slotB);
    if (field<int32_t>(b, 0x3ec) == 0)
        return 0u;
    if (field<int32_t>(b, 0x208) <= 0)
        return 0u;
    if (field<uint32_t>(a, 0x360) != slotB)
        return 0u;
    const gptr<uint32_t> s(self.addr);
    Common_SeekStream(s, static_cast<int32_t>(Common_GetTableWord(s, 0)));
    return 0u;
}
#endif
GA2_END_DISC_NS
