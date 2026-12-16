// Wave t42, game: small routines (a constant, a record store, a flag-code pop, a string-table search, a bounded random
// number and the swing-target selection). Offsets that differ between discs are per-disc constants from the listings.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/leaf_branch.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;
}

// orig zettai 0x00153ac0, mugen-1 0x00157a40, mugen-2 0x001543b8, eigou-1 0x001599f0, eigou-2 0x001588b0; cluster C01373
// A jump-table case target: returns 1.
int32_t Game_ReturnOne_C01373()
{
    recordLeafBranch(kAddr_Game_ReturnOne_C01373, 0u);
    return 1;
}

// orig zettai 0x001f2da8, mugen-1 0x0020c1d0, mugen-2 0x001f4860, eigou-1 0x002187f8, eigou-2 0x0020cf30; cluster C03898
// Stores five floats into record `index` (stride 0x14) of the table at +0x40: the first four at +0 .. +0xc, the fifth at +0x10.
void Game_StoreFiveFloats_C03898(gptr<void> base, int32_t index, float a, float b, float c, float d, float e)
{
    recordLeafBranch(kAddr_Game_StoreFiveFloats_C03898, 0x34u);
    const uint32_t record = base.addr + static_cast<uint32_t>(index) * 20u + 0x40u;
    field<float>(gptr<void>(record), 0u) = a;
    field<float>(gptr<void>(record), 4u) = b;
    field<float>(gptr<void>(record), 8u) = c;
    field<float>(gptr<void>(record), 0xcu) = d;
    field<float>(gptr<void>(record), 0x10u) = e;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00155130; cluster C01339
// When the word at +0 is zero: takes the first set bit of the flag word at +4 from a fixed priority list, clears it and
// returns its code (0x27 .. 0x36). -1 when the word at +0 is not zero or no listed bit is set.
int32_t Game_TakeFlagCode_C01339(gptr<void> self)
{
    struct Entry
    {
        uint32_t mask;
        int32_t code;
    };
    static constexpr Entry kList[] = {
        {0x40u, 0x27},      {0x4000u, 0x2a},    {0x8000u, 0x2b},     {0x10000u, 0x2c},    {0x20000u, 0x2d},
        {0x40000u, 0x2e},   {0x80000u, 0x2f},   {0x400000u, 0x32},   {0x800000u, 0x33},   {0x1000000u, 0x34},
        {0x2000000u, 0x35}, {0x4000000u, 0x36},
    };
    if (field<uint32_t>(self, 0u) != 0u)
    {
        recordLeafBranch(kAddr_Game_TakeFlagCode_C01339, 0x180u);
        return -1;
    }
    const uint32_t flags = field<uint32_t>(self, 4u);
    for (const Entry &entry : kList)
    {
        if ((flags & entry.mask) != 0u)
        {
            field<uint32_t>(self, 4u) = flags & ~entry.mask;
            recordLeafBranch(kAddr_Game_TakeFlagCode_C01339, 0x178u);
            return entry.code;
        }
    }
    recordLeafBranch(kAddr_Game_TakeFlagCode_C01339, 0x180u);
    return -1;
}
#endif

// orig zettai 0x00200570, mugen-1 0x00219c10, mugen-2 0x00202018, eigou-1 0x00226810, eigou-2 0x0021ac80; cluster C04096
// Walks the 8-byte entries from the word at +4 to the word at +8 and returns the id (word +0) of the first entry whose
// string (word +4 of the entry) is NOT equal to `text`; -1 when every entry equals it (as the listing branches: a zero
// strcmp result continues the walk).
int32_t Game_FindFirstMismatchingEntry_C04096(gptr<void> self, gptr<const char> text)
{
    uint32_t entry = field<uint32_t>(self, 4u);
    if (entry == field<uint32_t>(self, 8u))
        return -1;
    for (;;)
    {
        if (Libc_strcmp(gptr<const char>(field<uint32_t>(gptr<void>(entry), 4u)), text) != 0)
            return field<int32_t>(gptr<void>(entry), 0u);
        entry += 8u;
        if (entry == field<uint32_t>(self, 8u))
            return -1;
    }
}

// orig zettai 0x001ec028, mugen-1 0x00204de8, mugen-2 0x001edad0, eigou-1 0x00210d68, eigou-2 0x00205a50; cluster C03772
// A 64-bit linear congruential generator at +0xa8 (state = state * 0x5851f42d4c957f2d + 1; the value is the high word
// masked to 31 bits). With mode 2 the result is drawn from the inclusive range of the two words at `range` (negative
// ends count as 0, ends in either order; equal ends give that value without drawing; the full 0 .. 0x7fffffff range is
// not reduced); any other mode stores the plain 31-bit value. Writes the number at `out`; returns 0.
int32_t Game_NextRandomInRange_C03772(gptr<void> self, uint64_t unusedA1, uint64_t unusedA2, int64_t mode, gptr<int32_t> range,
                                      gptr<int32_t> out)
{
    (void)unusedA1;
    (void)unusedA2;
    constexpr uint64_t kMultiplier = 0x5851f42d4c957f2dull;
    auto draw = [&]() -> int32_t {
        const uint64_t state = Libc_muldi3(field<uint64_t>(self, 0xa8u), kMultiplier) + 1u;
        field<uint64_t>(self, 0xa8u) = state;
        return static_cast<int32_t>(static_cast<uint32_t>(state >> 32) & 0x7fffffffu);
    };
    if (mode == 2)
    {
        int32_t high = range[1];
        int32_t low = range[0];
        if (high < 0)
            high = 0;
        if (low < 0)
            low = 0;
        if (low == high)
        {
            out[0] = low;
            return 0;
        }
        if (high < low)
        {
            const int32_t t = low;
            low = high;
            high = t;
        }
        if (!(high == 0x7fffffff && low == 0))
        {
            const int32_t value = draw();
            const int32_t span = static_cast<int32_t>(static_cast<uint32_t>(high) - static_cast<uint32_t>(low) + 1u);
            // UNVERIFIED: span is never 0 here (the original breaks on a zero divisor)
            out[0] = static_cast<int32_t>(static_cast<uint32_t>(value % span) + static_cast<uint32_t>(low));
            return 0;
        }
    }
    out[0] = draw();
    return 0;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0017f7c0, mugen-2 0x00181260; cluster C06892
// Chooses the swing target values from the range of the word at +0x168 (Game_RangeBaseOfWord168), the word at +0x970 and the
// word at +0x338, copies the matching pair of floats to +0x214 / +0x21c (some cases scale them by 1/10 or the +0x208 value by
// 10), stores the +0x208 float to +0x20c, clears +0x1c0 and steps the swing by dt.
void Game_SelectSwingTargets_C06892(gptr<void> self, float dt)
{
    const float ten = floatFromBits(0x41200000u);
    auto copyTargets = [&](uint32_t from) {
        field<float>(self, 0x214u) = field<float>(self, from);
        field<float>(self, 0x21cu) = field<float>(self, from + 4u);
    };
    if (Game_RangeBaseOfWord168(self) != 1)
    {
        field<float>(self, 0x208u) = field<float>(self, 0x204u);
        field<float>(self, 0x214u) = field<float>(self, 0x210u);
        field<float>(self, 0x21cu) = field<float>(self, 0x218u);
    }
    else
    {
        const int32_t mode = field<int32_t>(self, 0x970u);
        if (mode == 1 || mode == 3)
        {
            copyTargets(0x228u);
        }
        else if (mode == 0)
        {
            field<float>(self, 0x214u) = field<float>(self, 0x210u);
            field<float>(self, 0x21cu) = field<float>(self, 0x218u);
        }
        else if (mode == 2)
        {
            const int32_t range = field<int32_t>(self, 0x168u);
            if (range == 2)
            {
                if (field<int32_t>(self, 0x338u) == 0)
                {
                    copyTargets(0x228u);
                }
                else
                {
                    const float a = field<float>(self, 0x228u);
                    const float b = field<float>(self, 0x22cu);
                    field<float>(self, 0x214u) = ::ga2::fdivS(a, ten);
                    field<float>(self, 0x21cu) = ::ga2::fdivS(b, ten);
                }
            }
            else if (range != 4 || field<int32_t>(self, 0x338u) == 0)
            {
                copyTargets(0x228u);
            }
            else
            {
                const float scaled = field<float>(self, 0x208u) * ten;
                const float a = field<float>(self, 0x228u);
                const float b = field<float>(self, 0x22cu);
                field<float>(self, 0x214u) = a;
                field<float>(self, 0x21cu) = b;
                field<float>(self, 0x208u) = scaled;
            }
        }
    }
    const float current = field<float>(self, 0x208u);
    field<uint32_t>(self, 0x1c0u) = 0u;
    field<float>(self, 0x20cu) = current;
    Game_StepSwingRotation(self, dt);
}
#endif
GA2_END_DISC_NS
