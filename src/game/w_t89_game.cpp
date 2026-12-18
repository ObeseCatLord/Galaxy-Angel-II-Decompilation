// Wave t89, game routines: the four-group entry table of the event/rambling area (C03893 clears flag bits and a word of every
// entry, C03901 / C03908 look an entry up by its key word), the free-list pop C01735, the cubic Hermite basis C02001, the
// selection setter C04161 (a sibling of C04159) and the keyed entry update C04411. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t89.h"
#include "ga2/field.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // The four-group entry table: the word at self + 4 * group is the number of entries of the group; the entries of group g are
    // 0x58 bytes apart from self + g * 0x580 + 0x10 (the original steps the group base with t0 += 0xb and shifts it left by 7).
    inline uint32_t groupEntries(uint32_t self, uint32_t group)
    {
        return self + ((group * 0xBu) << 7) + 0x10u;
    }

    // C03901 / C03908: the first entry (groups in order) whose word +4 equals key (a whole register against the sign-extended
    // word); stores the address of that entry in `found` and returns true, or returns false.
    bool findEntry(gptr<void> self, int64_t key, uint32_t &found)
    {
        for (uint32_t group = 0; group < 4u; ++group)
        {
            const int32_t count = field<int32_t>(self, group * 4u);
            if (count <= 0)
                continue;
            uint32_t entry = groupEntries(self.addr, group);
            int32_t index = 0;
            do
            {
                if (static_cast<int64_t>(field<int32_t>(gptr<void>(entry), 4)) == key)
                {
                    found = entry;
                    return true;
                }
                ++index;
                entry += 0x58u;
            } while (index < count);
        }
        return false;
    }
} // namespace

// orig zettai 0x001f2ad0, mugen-1 0x0020bef8, mugen-2 0x001f4588, eigou-1 0x00218520, eigou-2 0x0020cc58; cluster C03893
// descriptive name: for each of the four groups (count word at self + 4 * group, read when the group is reached), every entry
// (0x58 bytes apart) gets its word +0x54 zeroed and the bits 1..3 of its word +0 cleared (the zeroing store is first).
void Game_ClearEntryFlags_C03893(gptr<void> self)
{
    for (uint32_t group = 0; group < 4u; ++group)
    {
        int32_t count = field<int32_t>(self, group * 4u);
        if (count <= 0)
            continue;
        uint32_t entry = groupEntries(self.addr, group);
        do
        {
            const uint32_t flags = field<uint32_t>(gptr<void>(entry), 0);
            --count;
            field<uint32_t>(gptr<void>(entry), 0x54) = 0u;
            field<uint32_t>(gptr<void>(entry), 0) = flags & 0xFFFFFFF1u;
            entry += 0x58u;
        } while (count != 0);
    }
}

// orig zettai 0x001f2ff0, mugen-1 0x0020c418, mugen-2 0x001f4aa8, eigou-1 0x00218a40, eigou-2 0x0020d178; cluster C03901
// descriptive name: the word +0x14 of the first entry (see C03893) whose word +4 equals key; -1 when none does.
// key is a whole register (BNEL against the sign-extended word).
int32_t Game_FindEntryWord14_C03901(gptr<void> self, int64_t key)
{
    uint32_t entry = 0;
    if (!findEntry(self, key, entry))
        return -1;
    return field<int32_t>(gptr<void>(entry), 0x14);
}

// orig zettai 0x001f35a0, mugen-1 0x0020c9c8, mugen-2 0x001f5058, eigou-1 0x00218ff0, eigou-2 0x0020d728; cluster C03908
// descriptive name: the word +0x54 of the first entry whose word +4 equals key; 0 when none does.
int32_t Game_FindEntryWord54_C03908(gptr<void> self, int64_t key)
{
    uint32_t entry = 0;
    if (!findEntry(self, key, entry))
        return 0;
    return field<int32_t>(gptr<void>(entry), 0x54);
}

// orig zettai 0x00165af0, mugen-1 0x001700f0, mugen-2 0x00167590, eigou-1 0x00173dc0, eigou-2 0x00170c10; cluster C01735
// descriptive name: takes up to `count` nodes off the free list headed by the word at self + kFreeHead (nodes link through +0x74)
// and returns the first one with the chain cut after the last node taken (its +0x74 zeroed); 0 when the list is empty. A count that
// is not above 0 (signed, whole register) takes no node off the list but still zeroes the first node's link. The list head moves
// one node at a time, so a list shorter than count empties completely.
gptr<void> Game_PopFreeNodes_C01735(gptr<void> self, int64_t count)
{
    // offset of the free-list head word in the pool object (the list links through the word +0x74 of its nodes)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFreeHead = 0xCCCu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFreeHead = 0xEB8u;
#else
    constexpr uint32_t kFreeHead = 0x814u; // zettai, mugen-2
#endif
    const uint32_t first = field<uint32_t>(self, kFreeHead);
    if (first == 0u)
        return gptr<void>(0u);
    uint32_t last = first;
    if (count > 0)
    {
        uint32_t next = field<uint32_t>(gptr<void>(first), 0x74);
        field<uint32_t>(self, kFreeHead) = next;
        int64_t taken = 0;
        while (next != 0u)
        {
            ++taken;
            if (!(taken < count))
                break;
            last = field<uint32_t>(self, kFreeHead);
            next = field<uint32_t>(gptr<void>(last), 0x74);
            field<uint32_t>(self, kFreeHead) = next;
        }
    }
    field<uint32_t>(gptr<void>(last), 0x74) = 0u;
    return gptr<void>(first);
}

// orig zettai 0x001768b8, mugen-1 0x00181550, mugen-2 0x00178358, eigou-1 0x00185430, eigou-2 0x00182070; cluster C02001
// descriptive name: the four cubic Hermite basis weights of t (out[0] = 2t^3 - 3t^2 + 1 ... as the single precision steps below
// give them: out[0] = ((t3 + t3) - 3 t2) + 1, out[1] = t3 * -2 + 3 t2, out[2] = (t3 - 2 t2) + t, out[3] = t3 - t2). The integer
// argument a0 is not read.
void Game_HermiteBasis_C02001(float t, uint64_t unusedA0, gptr<float> out)
{
    (void)unusedA0;
    const float three = std::bit_cast<float>(0x40400000u);
    const float minusTwo = std::bit_cast<float>(0xC0000000u);
    const float one = std::bit_cast<float>(0x3F800000u);
    const float f1 = t * t;
    float f0 = t * f1;
    const float f5 = f1 * three;
    float f2 = f1 + f1;
    float f3 = f0 + f0;
    float f4 = f0 * minusTwo;
    f2 = f0 - f2;
    f0 = f0 - f1;
    f3 = f3 - f5;
    f4 = f4 + f5;
    f2 = f2 + t;
    field<float>(out, 0xC) = f0;
    f3 = f3 + one;
    field<float>(out, 0x4) = f4;
    field<float>(out, 0x8) = f2;
    field<float>(out, 0x0) = f3;
}

// orig zettai 0x002038e0, mugen-1 0x0021d010, mugen-2 0x00205388, eigou-1 0x00229cc8, eigou-2 0x0021e080; cluster C04161
// descriptive name: the sibling of C04159 that takes its page and count from the object itself: flag +0xbc = 1 when the signed
// word +0xb4 is not below 10 (else 0), the words +0xb8 and +0xb4 are stored back unchanged (both loaded first), +0xc8 and +0xc4 are
// cleared, then the slot references are updated (C04153) and the selected Cg shown (C04152); that result is left in v0, not
// returned.
void Game_ReapplySlotPage_C04161(gptr<void> self)
{
    const int32_t count = field<int32_t>(self, 0xB4);
    const uint32_t page = field<uint32_t>(self, 0xB8);
    field<uint32_t>(self, 0xBC) = count < 10 ? 0u : 1u;
    field<uint32_t>(self, 0xB8) = page;
    field<int32_t>(self, 0xB4) = count;
    field<uint32_t>(self, 0xC8) = 0u;
    field<uint32_t>(self, 0xC4) = 0u;
    Game_UpdateSlotReferences_C04153(self);
    Game_ShowSelectedCg4152(self);
}

// orig zettai 0x002179f0, mugen-1 0x00231220, mugen-2 0x002194a0, eigou-1 0x0023df20, eigou-2 0x00232290; cluster C04411
// descriptive name: searches the table (pointer at kData_TablePtr_C04411_t89, 16-bit entry count at kData_TableCount_C04411_t89,
// entries 0x14 bytes) for the first entry whose word +0 equals key (a whole register against the sign-extended word); on a hit
// stores value into the word +0xc and 1 into the byte +0x10 and returns 0. Returns -2 when the table pointer is null and -1 when
// no entry matches (a count of 0 included).
int32_t Game_SetEntryValueByKey_C04411(int32_t value, int64_t key)
{
    uint32_t entry = field<uint32_t>(gptr<void>(kData_TablePtr_C04411_t89), 0);
    if (entry == 0u)
        return -2;
    const uint32_t count = field<uint16_t>(gptr<void>(kData_TableCount_C04411_t89), 0);
    if (count == 0u)
        return -1;
    int32_t index = 0;
    do
    {
        ++index;
        if (static_cast<int64_t>(field<int32_t>(gptr<void>(entry), 0)) == key)
        {
            field<int32_t>(gptr<void>(entry), 0xC) = value;
            field<uint8_t>(gptr<void>(entry), 0x10) = 1u;
            return 0;
        }
        entry += 0x14u;
    } while (index < static_cast<int32_t>(count));
    return -1;
}
GA2_END_DISC_NS
