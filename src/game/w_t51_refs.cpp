// t51: the two large per-disc reference updaters of the game proper (clusters C01030 and C01128). Both drive the bit setter
// (Cg_SetBit30) and the reference replacer (Common_ReplaceReference_C00617) on objects held in the word list at +0x28 of the
// owner. Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t51.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A word loaded with LW and used as a whole 64-bit argument register.
    uint64_t sx(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }
    uint32_t word(uint32_t address)
    {
        return field<uint32_t>(gptr<void>(address), 0);
    }
    uint32_t wordAt(uint32_t address, uint32_t offset)
    {
        return field<uint32_t>(gptr<void>(address), offset);
    }
    void setBit30(uint32_t manager, uint32_t object, int32_t flag)
    {
        Cg_SetBit30(gptr<void>(manager), gptr<void>(object), flag);
    }
    void replaceReference(uint32_t manager, uint32_t object, uint32_t value)
    {
        Common_ReplaceReference_C00617(sx(manager), sx(object), sx(value));
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// C01030
// ---------------------------------------------------------------------------------------------------------------------
// orig zettai 0x0013cf80, mugen-1 0x0013e090, mugen-2 0x0013db30, eigou-1 0x0013dca0, eigou-2 0x0013eec0; cluster C01030
// Groups g of the object list (the word array at +8; its entries start at +0x20 of the array): the three objects at array index
// first[g] + 0..2 get Cg_SetBit30 with the flag (selector word == g) (first argument: the word +0x20). Then count[g] reference
// replacements (first argument +0x20) on the objects from array index start[g]: replacement i takes the word of the value array
// at index pair[2 g + (i != 0)] + (match word of the group == i). The tables are consecutive words of the program's data: count,
// first, start (one word per group each) and pair (two words per group).
//   zettai, mugen-2 (family A): eight groups; selector +0x12c, match words +0x130 + 4 g, value array +0x10c.
//   mugen-1, eigou-1, eigou-2 (families B and C): five groups; selector +0xac, match words +0xb0 + 4 g, value array +0x9c. Group
//   4 has no replacements: for each of its count[4] records (two words a, b of the 16 byte record table, which the original
//   first copies to its frame) the object a gets the flag 1 and b the flag 0 when the match word +0xc0 differs from the record
//   number, else b gets 1 and a gets 0 (the two calls in that order).
void Game_UpdateGroupReferences_C01030(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr int32_t kGroups = 8;
    constexpr uint32_t kSelector = 0x12C;
    constexpr uint32_t kMatch = 0x130;
    constexpr uint32_t kValues = 0x10C; // (self + 0xc) + 0x100
    constexpr uint32_t kCountTable = kData_Count8_C01030;
    constexpr uint32_t kFirstTable = kData_First8_C01030;
    constexpr uint32_t kStartTable = kData_Start8_C01030;
    constexpr uint32_t kPairTable = kData_Pair8_C01030;
#else
    constexpr int32_t kGroups = 5;
    constexpr uint32_t kSelector = 0xAC;
    constexpr uint32_t kMatch = 0xB0;
    constexpr uint32_t kValues = 0x9C; // (self + 0xc) + 0x90
    constexpr uint32_t kCountTable = kData_Count5_C01030;
    constexpr uint32_t kFirstTable = kData_First5_C01030;
    constexpr uint32_t kStartTable = kData_Start5_C01030;
    constexpr uint32_t kPairTable = kData_Pair5_C01030;
#endif
    const uint32_t base = self.addr;
    const uint32_t list = base + 8u;
    for (int32_t group = 0; group < kGroups; ++group)
    {
        const uint32_t g4 = static_cast<uint32_t>(group) * 4u;
        const uint32_t g8 = static_cast<uint32_t>(group) * 8u;
        const int32_t flag = field<int32_t>(self, kSelector) == group ? 1 : 0;
        uint32_t objAddr = (word(kFirstTable + g4) << 2) + list + 0x20u;
        for (int32_t n = 2; n >= 0; --n)
        {
            const uint32_t obj = word(objAddr);
            objAddr += 4u;
            setBit30(field<uint32_t>(self, 0x20), obj, flag);
        }
#if !GA2_FAMILY_IS(A)
        if (group == 4)
        {
            // The original copies the 16 bytes at kRecord5 to its frame and reads the pairs from there; the table is constant data,
            // so the pairs are read in place. The table holds two records (count[4] == 2); the original would read its own frame
            // beyond them.
            const int32_t count = static_cast<int32_t>(word(kCountTable + g4));
            for (int32_t i = 0; i < count; ++i)
            {
                const uint32_t a = word(kData_Record5_C01030 + 8u * static_cast<uint32_t>(i));
                const uint32_t b = word(kData_Record5_C01030 + 8u * static_cast<uint32_t>(i) + 4u);
                const uint32_t objA = wordAt(list + (a << 2), 0x20);
                const uint32_t objB = wordAt(list + (b << 2), 0x20);
                if (field<int32_t>(self, kMatch + g4) == i)
                {
                    setBit30(field<uint32_t>(self, 0x20), objB, 1);
                    setBit30(field<uint32_t>(self, 0x20), objA, 0);
                }
                else
                {
                    setBit30(field<uint32_t>(self, 0x20), objA, 1);
                    setBit30(field<uint32_t>(self, 0x20), objB, 0);
                }
            }
            continue;
        }
#endif
        const int32_t count = static_cast<int32_t>(word(kCountTable + g4));
        if (count <= 0)
            continue;
        uint32_t source = (word(kStartTable + g4) << 2) + list + 0x20u;
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t pairIndex = i != 0 ? (g8 + 4u) : g8;
            const uint32_t match = field<int32_t>(self, kMatch + g4) == i ? 1u : 0u;
            const uint32_t obj = word(source);
            const uint32_t slot = ((word(kPairTable + pairIndex) + match) << 2) + base;
            const uint32_t value = wordAt(slot, kValues);
            source += 4u;
            replaceReference(field<uint32_t>(self, 0x20), obj, value);
        }
    }
}

// ---------------------------------------------------------------------------------------------------------------------
// C01128
// ---------------------------------------------------------------------------------------------------------------------
namespace
{
    // The divide of the original's percentage: the code tests the divisor (`beql a3, zero` with `break 0, 7` in the slot) and
    // goes on after the trap with the R5900 result of a division by zero (LO = 1 for a negative dividend, else -1). The
    // divisors of its other divisions are constants (6, 8 or 10) and never trap.
    int32_t dividePercent(int32_t dividend, int32_t divisor, uint32_t trapBranch)
    {
        if (divisor == 0)
        {
            if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                // UNVERIFIED: the zero divisor has not been exercised by the tests (they run without a runtime).
                ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
                ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
                const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
                ctx->branch_pc = trapBranch;
                ctx->pc = trapBranch + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = savedPc;
            }
            return dividend < 0 ? 1 : -1;
        }
        if (divisor == -1 && dividend == std::numeric_limits<int32_t>::min())
            return dividend;
        return dividend / divisor;
    }
}

// orig zettai 0x00142360, mugen-1 0x00144688, mugen-2 0x00142ca0, eigou-1 0x00145730, eigou-2 0x001451d0; cluster C01128
// Three groups of updates on the owner (the manager word +4 is the first argument of every call):
//  1. six slots: the objects +0x48 + 4 i get Cg_SetBit30 with the flag (word +8 not zero and the selector word == i).
//  2. with n (the step word) and m (the level word): reference replacements on the objects +0x78 / +0x7c / +0x80 take the words
//     (self + 0xc) + 0x90 + 4 n, and the ring words at index (n + R - 1) % R and (n + 1) % R (R = 6, or 8 on eigou-1); the objects
//     +0x90 / +0x94 take the digit words at index (m + 1) % 10 and (m + 1) / 10; the object +0x94 also gets the flag
//     ((m + 1) / 10 > 0).
//  3. a table of 0x12c byte records (0x150 on eigou-1) behind the header at (record pointer + 0x10 * n + 8) (record pointer +
//     0x28 on eigou-1): from record 6 m on, while records last and for at most six, the object +0x30 + 4 k is replaced by the
//     record's value word and gets the flag (halfword +6 > 0), the object +0x18 + 4 k gets the flag 1 and the object +0x60 + 4 k
//     the flag (halfword +4 >= 2 and halfword +6 > 0). The remaining slots k (up to 6) clear the flag of the objects +0x18, +0x30,
//     +0x60 + 4 k.
//  4. a percentage 100 * header word 1 / header word 2 (a zero result becomes 1 when the numerator word is positive): the object
//     +0x8c gets the flag (== 100), the object +0x88 the flag (>= 10) with, for 10 or more, the replacement by digit
//     word (p / 10) % 10, and the object +0x84 is replaced by digit word p % 10.
// The digit words are at (self + 0xc) + 0xc0 + 4 index (0xd0 on eigou-1). v0 is the last callee's result and is not returned.
void Game_UpdateSelectionReferences_C01128(gptr<void> self)
{
#if GA2_FAMILY_IS(C)
    // eigou-1
    constexpr uint32_t kSelected = 0x114;
    constexpr uint32_t kStep = 0x104;
    constexpr uint32_t kLevel = 0x10C;
    constexpr uint32_t kRecords = 0x11C;
    constexpr int32_t kRing = 8;
    constexpr uint32_t kRingOffset = 0xB0;
    constexpr uint32_t kDigitOffset = 0xD0;
    constexpr uint32_t kRecordSize = 0x150;
    constexpr uint32_t kRecordValue = 0x14C;
    constexpr uint32_t kTrapBranch = 0x344;
#else
    constexpr uint32_t kSelected = 0x100;
    constexpr uint32_t kStep = 0xF4;
    constexpr uint32_t kLevel = 0xF8;
    constexpr uint32_t kRecords = 0x108;
    constexpr int32_t kRing = 6;
    constexpr uint32_t kRingOffset = 0xA8;
    constexpr uint32_t kDigitOffset = 0xC0;
    constexpr uint32_t kRecordSize = 300;
    constexpr uint32_t kRecordValue = 0x128;
    constexpr uint32_t kTrapBranch = 0x350;
#endif
    const uint32_t base = self.addr;
    const uint32_t fp = base + 0xCu;
    const auto manager = [&] { return field<uint32_t>(self, 4); };
    const auto slotWord = [&](int32_t index, uint32_t offset) { return wordAt(fp + (static_cast<uint32_t>(index) << 2), offset); };
    // the record header: A: the pointer + 0x10 * n + 8; eigou-1: the pointer + 0x28
    const auto header = [&] {
#if GA2_FAMILY_IS(C)
        return field<uint32_t>(self, kRecords) + 0x28u;
#else
        return field<uint32_t>(self, kRecords) + (field<uint32_t>(self, kStep) << 4) + 8u;
#endif
    };

    for (int32_t i = 0; i < 6; ++i)
    {
        const uint32_t object = wordAt(base, 0x48u + 4u * static_cast<uint32_t>(i));
        const int32_t flag = field<uint32_t>(self, 8) != 0u && field<int32_t>(self, kSelected) == i ? 1 : 0;
        setBit30(manager(), object, flag);
    }

    replaceReference(manager(), field<uint32_t>(self, 0x78), slotWord(field<int32_t>(self, kStep), 0x90));
    {
        const int32_t index = static_cast<int32_t>(field<uint32_t>(self, kStep) + static_cast<uint32_t>(kRing - 1)) % kRing;
        replaceReference(manager(), field<uint32_t>(self, 0x7C), slotWord(index, kRingOffset));
    }
    {
        const int32_t index = static_cast<int32_t>(field<uint32_t>(self, kStep) + 1u) % kRing;
        replaceReference(manager(), field<uint32_t>(self, 0x80), slotWord(index, kRingOffset));
    }
    replaceReference(manager(), field<uint32_t>(self, 0x90),
                     slotWord(static_cast<int32_t>(field<uint32_t>(self, kLevel) + 1u) % 10, kDigitOffset));
    replaceReference(manager(), field<uint32_t>(self, 0x94),
                     slotWord(static_cast<int32_t>(field<uint32_t>(self, kLevel) + 1u) / 10, kDigitOffset));
    setBit30(manager(), field<uint32_t>(self, 0x94), static_cast<int32_t>(field<uint32_t>(self, kLevel) + 1u) / 10 > 0 ? 1 : 0);

    // the records
    const uint32_t entry = header();
    uint32_t record = field<uint32_t>(self, kLevel) * 6u; // the record number, 32 bit
    int32_t k = 0;
    if (static_cast<int32_t>(record) < field<int32_t>(gptr<void>(entry), 0))
    {
        do
        {
            const uint32_t recordAddr = wordAt(entry, 0xC) + kRecordSize * record;
            const uint32_t k4 = 4u * static_cast<uint32_t>(k);
            replaceReference(manager(), wordAt(base, 0x30 + k4), wordAt(recordAddr, kRecordValue));
            setBit30(manager(), wordAt(base, 0x30 + k4), field<int16_t>(gptr<void>(recordAddr), 6) > 0 ? 1 : 0);
            setBit30(manager(), wordAt(base, 0x18 + k4), 1);
            const int32_t flag = field<int16_t>(gptr<void>(recordAddr), 4) >= 2 && field<int16_t>(gptr<void>(recordAddr), 6) > 0 ? 1 : 0;
            setBit30(manager(), wordAt(base, 0x60 + k4), flag);
            ++record;
            ++k;
        } while (static_cast<int32_t>(record) < field<int32_t>(gptr<void>(entry), 0) && k < 6);
    }
    for (; k < 6; ++k)
    {
        const uint32_t k4 = 4u * static_cast<uint32_t>(k);
        setBit30(manager(), wordAt(base, 0x18 + k4), 0);
        setBit30(manager(), wordAt(base, 0x30 + k4), 0);
        setBit30(manager(), wordAt(base, 0x60 + k4), 0);
    }

    // the percentage
    const uint32_t entry2 = header();
    const int32_t numerator = field<int32_t>(gptr<void>(entry2), 4);
    const int32_t divisor = field<int32_t>(gptr<void>(entry2), 8);
    int32_t percent = dividePercent(static_cast<int32_t>(100u * static_cast<uint32_t>(numerator)), divisor, kAddr_Game_UpdateSelectionReferences_C01128 + kTrapBranch);
    const int32_t below = percent < numerator ? 1 : 0;
    if (percent == 0)
        percent = below;
    setBit30(manager(), field<uint32_t>(self, 0x8C), percent == 100 ? 1 : 0);
    if (percent < 10)
    {
        setBit30(manager(), field<uint32_t>(self, 0x88), 0);
    }
    else
    {
        setBit30(manager(), field<uint32_t>(self, 0x88), 1);
        replaceReference(manager(), field<uint32_t>(self, 0x88), slotWord(percent / 10 % 10, kDigitOffset));
    }
    replaceReference(manager(), field<uint32_t>(self, 0x84), slotWord(percent % 10, kDigitOffset));
}

GA2_END_DISC_NS
