// Small leaf functions of the game proper (wave t13): word accessors, a global test, a keyed pair lookup, a field address,
// word clears and two empty functions. Offsets that differ between the discs (the object layout moved) are per-disc
// constants taken from the instruction listings; a function that does not exist on a disc keeps the zettai value there
// (never executed).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t13.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00159368, mugen-1 0x0015f770, mugen-2 0x0015ae00, eigou-1 0x001617f0, eigou-2 0x001601a0; cluster C01539
// The word at +0x1f0 (+0x1f8 on mugen-1 and eigou-2, +0x258 on eigou-1).
uint32_t Game_GetWord1F0(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0x1F8;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x258;
#else
    constexpr uint32_t kOff = 0x1F0;
#endif
    return field<uint32_t>(self, kOff);
}

// orig zettai 0x00165f90, mugen-1 0x00170590, mugen-2 0x00167a30, eigou-1 0x00174260, eigou-2 0x001710b0; cluster C01754
// 1 when the global word 8 bytes after the game object pointer is non-zero, else 0.
uint32_t Game_IsWord2CCA74Set()
{
    return at<uint32_t>(kData_GameWord_2cca74) != 0u ? 1u : 0u;
}

// orig mugen-1 0x00192a08, eigou-1 0x00198090, eigou-2 0x00193568; cluster C02226
// When the word at +0x16c is 10 (0x14 on eigou-1): the word at +0x6c of the object whose address is the word at +0x684
// (+0x764 on eigou-1); otherwise the word at +0x3c0 (+0x3f0 on eigou-1).
uint32_t Game_GetWordByState16C(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14, kPtr = 0x764, kDirect = 0x3F0;
#else
    constexpr uint32_t kState = 0xA, kPtr = 0x684, kDirect = 0x3C0;
#endif
    if (field<uint32_t>(self, 0x16C) == kState)
        return field<uint32_t>(gptr<void>(field<uint32_t>(self, kPtr)), 0x6C);
    return field<uint32_t>(self, kDirect);
}

// orig mugen-1 0x00192a30, eigou-1 0x001980b8, eigou-2 0x00193590; cluster C02227
// The store form of Game_GetWordByState16C: value goes to the same word.
void Game_SetWordByState16C(gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0x14, kPtr = 0x764, kDirect = 0x3F0;
#else
    constexpr uint32_t kState = 0xA, kPtr = 0x684, kDirect = 0x3C0;
#endif
    if (field<uint32_t>(self, 0x16C) == kState)
    {
        field<uint32_t>(gptr<void>(field<uint32_t>(self, kPtr)), 0x6C) = value;
        return;
    }
    field<uint32_t>(self, kDirect) = value;
}

// orig zettai 0x001cbd98, mugen-1 0x001e38a0, mugen-2 0x001cd838, eigou-1 0x001ed7e0, eigou-2 0x001e4480; cluster C03227
// A vector of (key, value) word pairs (begin at +4, end at +8): the value of the first pair whose key equals `key`, or
// `dflt` when none does (the pair count is (end - begin) >> 3, arithmetic).
int32_t Game_FindPairValue(gptr<void> self, int32_t key, int32_t dflt)
{
    uint32_t p = field<uint32_t>(self, 4);
    const int32_t n = static_cast<int32_t>(field<uint32_t>(self, 8) - p) >> 3;
    if (n <= 0)
        return dflt;
    int32_t i = 0;
    do
    {
        if (field<int32_t>(gptr<void>(p), 0) == key)
            return field<int32_t>(gptr<void>(p), 4);
        i = i + 1;
        p = p + 8u;
    } while (i < n);
    return dflt;
}

// orig zettai 0x001cbfd8, mugen-1 0x001e3ae0, mugen-2 0x001cda78, eigou-1 0x001eda20, eigou-2 0x001e46c0; cluster C03235
// The address self + idx * 16 + 0x12c for idx 0 or 1 (unsigned 64-bit test as the listing does); 0 otherwise.
gptr<void> Game_GetPairAddr12C(gptr<void> self, uint64_t idx)
{
    if (idx < 2u)
        return gptr<void>(self.addr + (static_cast<uint32_t>(idx) << 4) + 0x12Cu);
    return gptr<void>(0u);
}

// orig zettai 0x001ce7a8, mugen-1 0x001e62b0, mugen-2 0x001d0248, eigou-1 0x001f01f0, eigou-2 0x001e6e90; cluster C03274
// Clears the words at +0x1c0c and +0x1c08 (in that order).
void Game_ClearWords1C08And1C0C(gptr<void> self)
{
    field<uint32_t>(self, 0x1C0C) = 0u;
    field<uint32_t>(self, 0x1C08) = 0u;
}

// orig zettai 0x001ce7b8, mugen-1 0x001e62c0, mugen-2 0x001d0258, eigou-1 0x001f0200, eigou-2 0x001e6ea0; cluster C03275
// When t > 0: stores t at +0x1c1c and +0x1c20 and sets the word at +0x1c04 to 2; otherwise clears +0x1c0c and +0x1c08.
void Game_SetRateOrClear1C08(float t, gptr<void> self)
{
    if (t <= 0.0f)
    {
        field<uint32_t>(self, 0x1C0C) = 0u;
        field<uint32_t>(self, 0x1C08) = 0u;
        return;
    }
    field<float>(self, 0x1C1C) = t;
    field<float>(self, 0x1C20) = t;
    field<uint32_t>(self, 0x1C04) = 2u;
}

// orig mugen-1 0x002aa388, eigou-1 0x002b8348, eigou-2 0x002ab408; cluster C06434
// CUnit virtual slot 6 (name from RTTI class CUnit, db/vtables.tsv): returns at once (the cluster is only `jr ra`).
void CUnit_vfn_6(gptr<void> self)
{
    (void)self;
}

// orig zettai 0x0028e0f8, mugen-2 0x0028fc08; cluster C07276
// A second empty function that db/clusters.tsv also names CUnit::vfn_6 (the listing is only `jr ra`).
void Game_EmptyFn7276()
{
}

// orig zettai 0x0028b440, mugen-1 0x002a76d0, mugen-2 0x0028cf50, eigou-1 0x002b5580, eigou-2 0x002a8750; cluster C06384
// CLODModel virtual slot 21 (RTTI class CLODModel, db/vtables.tsv): tail call of Common_CurrentRecordWord4 with the word
// at +4; returns its result.
uint32_t CLODModel_vfn_21(gptr<void> self)
{
    return Common_CurrentRecordWord4(gptr<void>(field<uint32_t>(self, 4)));
}
GA2_END_DISC_NS
