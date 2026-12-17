// t55: the object updater of one entry (cluster C01346). Names are descriptive (no symbols); every number that differs between
// the discs is taken from that disc's listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t55.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW and used as a whole 64-bit argument register.
    uint64_t sx(uint32_t w)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w)));
    }
    uint32_t word(uint32_t address)
    {
        return field<uint32_t>(gptr<void>(address), 0);
    }
    int32_t half(uint32_t address)
    {
        return field<int16_t>(gptr<void>(address), 0);
    }
    void setBit(uint32_t manager, uint32_t object, int32_t flag)
    {
        Cg_SetBit30(gptr<void>(manager), gptr<void>(object), flag);
    }
    void replaceReference(uint32_t manager, uint32_t object, uint32_t value)
    {
        Common_ReplaceReference_C00617(sx(manager), sx(object), sx(value));
    }
}

// orig zettai 0x00151108, mugen-1 0x00154d40, mugen-2 0x001519b8, eigou-1 0x00156df0, eigou-2 0x001559a0; cluster C01346
// Nothing while the object word +4 is zero. Otherwise (the manager is the word +0; E is the entry number, the state word of the
// owner; entries are 0x30 bytes apart and Game_RemapEntryState(self, E) == 2 selects the "active" form of the entry):
//  1. the object slots of the entry get Cg_SetBit30: active, for each of the table's entries t (five on zettai and mugen-2, six
//     elsewhere) with bit = Game_TestBit100 of the entry's bit set (the word +0x5b20 / +0x5b60 of the entry's object) and a
//     selector value k from Game_GetIndexedWord, three or four slots take bit, one of them after a reference replacement when
//     k selects a value word; inactive: all slots are cleared;
//  2. with the entry active again, the cursor word is clamped to 0 .. (halfword sum) - 5 (or set to that end when `jumpToEnd` is
//     not zero) and the objects of two runs of slots get the flag "index below a limit" (the limits come from two halfwords of
//     the entry's object); with the entry inactive the cursor becomes -1 and the limits 0;
//  3. the time (E / 60 as a float) of the object word +4 is set (Cg_SetTime) and two slots get the flag (flag word == 0), a third
//     the flag word itself.
// Families: A (zettai, mugen-2: state +0xcfc), B (mugen-1: +0xe38, eigou-2: +0xe3c; the bit 0xb of the entry's bit set selects
// one of two slot layouts) and C (eigou-1: +0x10a4). v0 is not meaningful (left by the last call).
void Game_UpdateEntryObjects_C01346(gptr<void> self, int32_t jumpToEnd)
{
    const uint32_t base = self.addr;
    const auto manager = [&] { return field<uint32_t>(self, 0); };
    const auto slot = [&](uint32_t offset) { return word(base + offset); }; // the object word at self + offset
    if (field<uint32_t>(self, 4) == 0u)
        return;

#if GA2_FAMILY_IS(A)
    constexpr uint32_t kState = 0xCFC;
    constexpr uint32_t kCursor = 0xD00;
    constexpr uint32_t kEnd = 0xD04;
    constexpr uint32_t kFlagWord = 0xD08;
    constexpr uint32_t kObjectTable = 0xC + 0xA80; // (self + 0xc) + 0x30 E + 0xa80: the entry's object
    const auto entryObject = [&] { return word(base + field<uint32_t>(self, kState) * 0x30u + kObjectTable); };
    const auto active = [&] { return Game_RemapEntryState(self, field<int32_t>(self, kState)) == 2u; };

    if (active())
    {
        const gptr<void> flagsOf(entryObject() + 0x5B20u);
        for (uint32_t i = 0; i < 5; ++i)
        {
            const uint32_t t = word(kData_Tbl5_C01346 + 4u * i);
            const int32_t bit = Game_TestBit100(flagsOf, static_cast<int32_t>(t + 4u));
            const int32_t k = Game_FindThresholdIndex5(static_cast<int32_t>(Game_GetIndexedWord(flagsOf, static_cast<int32_t>(t + 4u))));
            setBit(manager(), slot(8u + 4u * i), bit);
            if (k == 0)
            {
                setBit(manager(), slot(0x1Cu + 4u * i), 0);
            }
            else
            {
                replaceReference(manager(), slot(0x1Cu + 4u * i), word(base + 0x118u + (static_cast<uint32_t>(k) << 2)));
                setBit(manager(), slot(0x1Cu + 4u * i), bit);
            }
            setBit(manager(), slot(0x30u + 4u * i), bit);
        }
    }
    else
    {
        for (uint32_t i = 0; i < 5; ++i)
        {
            setBit(manager(), slot(8u + 4u * i), 0);
            setBit(manager(), slot(0x1Cu + 4u * i), 0);
            setBit(manager(), slot(0x30u + 4u * i), 0);
        }
    }

    uint64_t limit; // the first limit as the whole register the original compares (a sign-extended halfword)
    int32_t limit2;
    if (active())
    {
        const uint32_t object = entryObject();
        const int32_t high = half(object + 0x5C40u);
        const int32_t sum = high * 4 + half(object + 0x5C42u);
        const int32_t last = sum - 5;
        int32_t cursor = field<int32_t>(self, kCursor);
        field<int32_t>(self, kEnd) = sum - 4;
        if (cursor > last)
            cursor = last;
        if (cursor < 0)
            cursor = 0;
        field<int32_t>(self, kCursor) = cursor;
        if (jumpToEnd != 0)
            field<int32_t>(self, kCursor) = last;
        limit = static_cast<uint64_t>(static_cast<int64_t>(high));
        limit2 = sum - 4;
    }
    else
    {
        field<int32_t>(self, kEnd) = 0;
        field<int32_t>(self, kCursor) = -1;
        field<int32_t>(self, kFlagWord) = 0;
        limit = 0;
        limit2 = 0;
    }
    for (uint32_t i = 0; i < 10; ++i)
        setBit(manager(), slot(0x44u + 4u * i), static_cast<uint64_t>(i) < limit ? 1 : 0);
    for (int32_t i = 0; i < 41; ++i)
        setBit(manager(), slot(0x6Cu + 4u * static_cast<uint32_t>(i)), i < limit2 ? 1 : 0);
    constexpr uint32_t kTimeSlots = 0x110;
    constexpr uint32_t kLastSlot = 0x118;
#else
    // families B and C: the slots are four word arrays (named by the offset of their first word in the layout the selector picks)
    constexpr uint32_t kTableEntries = 6;
#if GA2_FAMILY_IS(B)
    constexpr uint32_t kState = GA2_DISC_IS(EIGOU_2) ? 0xE3C : 0xE38;
    constexpr uint32_t kObjectTable = (GA2_DISC_IS(EIGOU_2) ? 0xC : 8) + 0xBC0;
    constexpr uint32_t kFlagsBase = 0x5B20;
    constexpr uint32_t kReplaceTable = 0x1A0;
    constexpr uint32_t kDataTable = kData_Tbl6B_C01346;
    constexpr uint32_t kTimeSlots = 0x180;
    constexpr uint32_t kLastSlot = 0x188;
#else
    constexpr uint32_t kState = 0x10A4;
    constexpr uint32_t kObjectTable = 4 + 0xE30;
    constexpr uint32_t kFlagsBase = 0x5B60;
    constexpr uint32_t kReplaceTable = 0x168;
    constexpr uint32_t kDataTable = kData_Tbl6C_C01346;
    constexpr uint32_t kTimeSlots = 0x148;
    constexpr uint32_t kLastSlot = 0x150;
#endif
    constexpr uint32_t kCursor = kState + 4;
#if GA2_FAMILY_IS(B)
    constexpr uint32_t kEnd = kState + 8;
    constexpr uint32_t kFlagWord = kState + 0xC;
#else
    constexpr uint32_t kFound = kState + 8;
    constexpr uint32_t kEnd = kState + 0xC;
    constexpr uint32_t kFlagWord = kState + 0x10;
#endif
    const auto entryObject = [&] { return word(base + field<uint32_t>(self, kState) * 0x30u + kObjectTable); };
    const auto active = [&] { return Game_RemapEntryState(self, field<int32_t>(self, kState)) == 2u; };

    const gptr<void> flagsOf(entryObject() + kFlagsBase);
    // the four slot arrays: a = the selector's slots, d = the slots of the replaced references, c = the closing slots and b = the
    // slots set from the entry (self + offset of the first word)
    uint32_t arrayA = 8, arrayB = 0x50, arrayC = 0x20, arrayD = 0x38;
#if GA2_FAMILY_IS(B)
    // 0xb of the entry's bit set picks the second layout; all 24 slots of the first twelve pairs are cleared first
    const bool second = Game_TestBit100(flagsOf, 0xB) != 0;
    if (second)
    {
        arrayA = 0x68;
        arrayB = 0xB0;
        arrayC = 0x80;
        arrayD = 0x98;
    }
    for (uint32_t pair = 0; pair < 3; ++pair)
    {
        for (uint32_t row = 0; row < 8; ++row)
            setBit(manager(), slot(0xCu + 0x18u * row + 8u * pair), 0);
    }
#endif
    if (active())
    {
        for (uint32_t i = 0; i < kTableEntries; ++i)
        {
            const uint32_t t = word(kDataTable + 4u * i);
            const int32_t bit = Game_TestBit100(flagsOf, static_cast<int32_t>(t + 5u));
            const int32_t c = static_cast<int32_t>(Game_GetIndexedWord(flagsOf, static_cast<int32_t>(t - 1u)));
            const int32_t k = c + (c < 3 ? 1 : 0);
            setBit(manager(), slot(arrayA + 4u * i), bit);
            if (k == 0)
            {
                setBit(manager(), slot(arrayB + 4u * i), 0);
                setBit(manager(), slot(arrayC + 4u * i), 0);
            }
            else
            {
                setBit(manager(), slot(arrayB + 4u * i), bit);
                replaceReference(manager(), slot(arrayC + 4u * i), word(base + kReplaceTable + (static_cast<uint32_t>(k) << 2)));
                setBit(manager(), slot(arrayC + 4u * i), bit);
            }
            setBit(manager(), slot(arrayB + 4u * i), bit);
            setBit(manager(), slot(arrayD + 4u * i), bit);
        }
    }
    else
    {
        for (uint32_t i = 0; i < kTableEntries; ++i)
        {
            setBit(manager(), slot(arrayA + 4u * i), 0);
            setBit(manager(), slot(arrayC + 4u * i), 0);
            setBit(manager(), slot(arrayD + 4u * i), 0);
            setBit(manager(), slot(arrayB + 4u * i), 0);
        }
    }

    uint64_t limit; // the first limit as the whole register the original compares (a sign-extended halfword)
    int32_t limit2;
#if GA2_FAMILY_IS(C)
    int32_t found;
    if (active())
    {
        const uint32_t object = entryObject();
        limit = static_cast<uint64_t>(static_cast<int64_t>(half(object + 0x5C80u)));
        const int32_t sum = half(object + 0x5C80u) * 4 + half(object + 0x5C82u);
        // the first of the 48 records (0x124 bytes from +0x5da0) that is in use (halfword +6 not -1): its halfword +4 of 1 or less
        // goes on, of exactly 1 stops with 0, of 2 or more stops with the record number + 1
        found = 0;
        for (int32_t n = 0; n < 0x30; ++n)
        {
            const uint32_t record = object + 0x5DA0u + 0x124u * static_cast<uint32_t>(n);
            if (half(record + 6u) == -1)
                continue;
            const int32_t kind = half(record + 4u);
            if (kind == 1)
                break;
            if (kind >= 2)
            {
                found = n + 1;
                break;
            }
        }
        const int32_t last = sum - 5;
        int32_t cursor = field<int32_t>(self, kCursor);
        field<int32_t>(self, kFound) = found;
        field<int32_t>(self, kEnd) = sum - 4;
        if (cursor > last)
            cursor = last;
        if (cursor < 0)
            cursor = 0;
        field<int32_t>(self, kCursor) = cursor;
        if (jumpToEnd != 0)
            field<int32_t>(self, kCursor) = last;
        limit2 = sum - 4;
    }
    else
    {
        field<int32_t>(self, kFound) = 0;
        field<int32_t>(self, kCursor) = -1;
        field<int32_t>(self, kEnd) = 0;
        field<int32_t>(self, kFlagWord) = 0;
        limit = 0;
        limit2 = 0;
        found = 0;
    }
    for (uint32_t i = 0; i < 11; ++i)
        setBit(manager(), slot(0x68u + 4u * i), static_cast<uint64_t>(i) < limit ? 1 : 0);
    for (int32_t i = 0; i < 45; ++i)
        setBit(manager(), slot(0x94u + 4u * static_cast<uint32_t>(i)), i >= found && i < limit2 ? 1 : 0);
#else
    if (active())
    {
        const uint32_t object = entryObject();
        const int32_t high = half(object + 0x5C40u);
        const int32_t sum = high * 4 + half(object + 0x5C42u);
        const int32_t last = sum - 5;
        int32_t cursor = field<int32_t>(self, kCursor);
        field<int32_t>(self, kEnd) = sum - 4;
        if (cursor > last)
            cursor = last;
        if (cursor < 0)
            cursor = 0;
        field<int32_t>(self, kCursor) = cursor;
        if (jumpToEnd != 0)
            field<int32_t>(self, kCursor) = last;
        limit = static_cast<uint64_t>(static_cast<int64_t>(high));
        limit2 = sum - 4;
    }
    else
    {
        field<int32_t>(self, kEnd) = 0;
        field<int32_t>(self, kCursor) = -1;
        field<int32_t>(self, kFlagWord) = 0;
        limit = 0;
        limit2 = 0;
    }
    for (uint32_t i = 0; i < 9; ++i)
    {
#if GA2_DISC_IS(EIGOU_2)
        const bool on = i + 7u < 9u && static_cast<uint64_t>(i + 7u) < limit;
#else
        const bool on = static_cast<uint64_t>(i) < limit;
#endif
        setBit(manager(), slot(0xC8u + 4u * i), on ? 1 : 0);
    }
    for (int32_t i = 0; i < 37; ++i)
    {
#if GA2_DISC_IS(EIGOU_2)
        const bool on = i + 0x1C < limit2;
#else
        const bool on = i < limit2;
#endif
        setBit(manager(), slot(0xECu + 4u * static_cast<uint32_t>(i)), on ? 1 : 0);
    }
#endif
#endif

    // the time of the object word +4 (the entry number as seconds * 60), the flag word
    if (field<uint32_t>(self, 4) != 0u)
    {
        const float seconds = static_cast<float>(field<int32_t>(self, kState)) * ::ga2::floatFromBits(0x3C888888u);
        Cg_SetTime(seconds, gptr<void>(manager()), gptr<void>(field<uint32_t>(self, 4)));
        for (uint32_t i = 0; i < 2; ++i)
            setBit(manager(), slot(kTimeSlots + 4u * i), field<uint32_t>(self, kFlagWord) == 0u ? 1 : 0);
        setBit(manager(), slot(kLastSlot), field<int32_t>(self, kFlagWord));
    }
}

GA2_END_DISC_NS
