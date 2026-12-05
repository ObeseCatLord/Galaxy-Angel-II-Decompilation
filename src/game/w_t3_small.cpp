// Small functions of the game proper (wave t3): word and bit accessors, a list count, and lookups through the game object's
// record table (Game_GetTableWord174/178 of wave t1). Offsets that differ between the disc families (A = zettai + mugen-2,
// B = mugen-1 + eigou-2, C = eigou-1) are per-family constants read from the instruction listings of each disc; a function
// that does not exist on a disc keeps the family-B (or A) value there (never executed).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // The record table lookup the original calls: family C and A call the +0x174/+0x178 table reader that is
    // Game_GetTableWord174 (the table is at +0x178 on eigou-1), the others Game_GetTableWord178.
    inline uint32_t tableRecord(gptr<void> game, int32_t idx)
    {
#if GA2_FAMILY_IS(B)
        return Game_GetTableWord178(game, idx);
#else
        return Game_GetTableWord174(game, idx);
#endif
    }
}

// orig mugen-1 0x001633a8, eigou-1 0x001653f0, eigou-2 0x00163e20; cluster 1632
// Number of entries of the pointer list at +4 (begin) / +8 (end): (end - begin) >> 2, arithmetic.
int32_t Game_GetListEntryCount(gptr<void> self)
{
    const int32_t begin = field<int32_t>(self, 4);
    const int32_t end = field<int32_t>(self, 8);
    return (end - begin) >> 2;
}

// orig zettai 0x00165c48, mugen-1 0x00170248, mugen-2 0x001676e8, eigou-1 0x00173f18, eigou-2 0x00170d68; cluster 1742
// Returns idx when the word idx of the table at +0x71c (+0xbc0 on mugen-1 and eigou-2, +0xdac on eigou-1) is non-zero, otherwise 0 (daddu / movz).
int32_t Game_GetIndexIfWord71C(gptr<void> self, int32_t idx)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kTab = 0xBC0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTab = 0xDAC;
#else
    constexpr uint32_t kTab = 0x71C;
#endif
    const uint32_t w = field<uint32_t>(self, static_cast<uint32_t>(idx) * 4u + kTab);
    return w == 0u ? 0 : idx;
}

// orig zettai 0x001817c0, mugen-1 0x0018cd38, mugen-2 0x00183260, eigou-1 0x00192328, eigou-2 0x0018d858; cluster 2175
// The word at +0x2f4 (+0x334 on mugen-1 and eigou-2, +0x354 on eigou-1).
uint32_t Game_GetWord2F4(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    return field<uint32_t>(self, 0x334);
#elif GA2_DISC_IS(EIGOU_1)
    return field<uint32_t>(self, 0x354);
#else
    return field<uint32_t>(self, 0x2F4);
#endif
}

// orig zettai 0x001fee00, mugen-1 0x002184a0, mugen-2 0x002008a8, eigou-1 0x002250a0, eigou-2 0x00219510; cluster 4061
// Bit 0 of the word at +0x48 (the same body as Game_GetBit0OfWord48, a separate cluster).
uint32_t Game_GetBit0OfWord48Dup(gptr<void> self)
{
    return field<uint32_t>(self, 0x48) & 1u;
}

// orig mugen-1 0x001ea100, eigou-1 0x001f40b8, eigou-2 0x001eace0; cluster 3318
// Bit 4 of the word at +0.
uint32_t Game_GetBit4OfWord0(gptr<void> self)
{
    return (field<uint32_t>(self, 0) >> 4) & 1u;
}

// orig mugen-1 0x0018ce98, eigou-1 0x00192488, eigou-2 0x0018d9b8; cluster 2181
// Looks up the record the table reader returns for (game, a1) (the original passes its own second argument on untouched:
// a1 is the table index). 0 when there is none or the record's word at +0x3bc (+0x3ec on eigou-1) is 0. Otherwise 1 when the
// word of the game object at ((self[+0x174] * 3 + record[+0x174]) * 4) + 0x6a8 (+0x76c on eigou-1) is non-zero, else 0.
int32_t Game_IsSlotFlagA(gptr<void> self, int32_t idx)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kCheck = 0x3EC, kTab = 0x76C;
#else
    constexpr uint32_t kCheck = 0x3BC, kTab = 0x6A8;
#endif
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    const gptr<void> rec(tableRecord(game, idx));
    if (rec.addr == 0)
        return 0;
    if (field<uint32_t>(rec, kCheck) == 0)
        return 0;
    const uint32_t a0 = field<uint32_t>(self, 0x174);
    const uint32_t a1 = field<uint32_t>(rec, 0x174);
    const uint32_t a2 = at<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t v1 = (((a0 << 1) + a0 + a1) << 2) + a2;
    return field<uint32_t>(gptr<void>(v1), kTab) != 0u ? 1 : 0;
}

// orig mugen-1 0x0018cf20, eigou-1 0x00192510, eigou-2 0x0018da40; cluster 2182
// As Game_IsSlotFlagA, with the table word at +0x6cc (+0x790 on eigou-1).
int32_t Game_IsSlotFlagB(gptr<void> self, int32_t idx)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kCheck = 0x3EC, kTab = 0x790;
#else
    constexpr uint32_t kCheck = 0x3BC, kTab = 0x6CC;
#endif
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    const gptr<void> rec(tableRecord(game, idx));
    if (rec.addr == 0)
        return 0;
    if (field<uint32_t>(rec, kCheck) == 0)
        return 0;
    const uint32_t a0 = field<uint32_t>(self, 0x174);
    const uint32_t a1 = field<uint32_t>(rec, 0x174);
    const uint32_t a2 = at<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t v1 = (((a0 << 1) + a0 + a1) << 2) + a2;
    return field<uint32_t>(gptr<void>(v1), kTab) != 0u ? 1 : 0;
}

// orig zettai 0x00190138, mugen-1 0x0019d770, mugen-2 0x00191bd8, eigou-1 0x001a2c10, eigou-2 0x0019e2f8; cluster 2339
// 0 for a null self. Otherwise takes a record of the game object's table (family A: the index is the game word at +0x544;
// the others: the word at +0x554 (+0x5fc on eigou-1), no record when it is not positive). The result is the record's word at
// +0xaac (+0xc74, +0xd74 on eigou-1) when the record and the object its word at +0x2fc (+0x340, +0x360) names both have a
// non-zero check word (+0x364, +0x3bc, +0x3ec) and that object is self; 0 otherwise.
uint32_t Game_GetSlotResult(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kCheck = 0x364, kPeer = 0x2FC, kResult = 0xAAC;
#elif GA2_FAMILY_IS(C)
    constexpr uint32_t kCheck = 0x3EC, kPeer = 0x360, kResult = 0xD74;
#else
    constexpr uint32_t kCheck = 0x3BC, kPeer = 0x340, kResult = 0xC74;
#endif
    if (self.addr == 0)
        return 0;
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_FAMILY_IS(A)
    const gptr<void> rec(Game_GetTableWord174(game, field<int32_t>(game, 0x544)));
#else
#if GA2_FAMILY_IS(C)
    const int32_t idx = field<int32_t>(game, 0x5FC);
#else
    const int32_t idx = field<int32_t>(game, 0x554);
#endif
    const gptr<void> rec(idx > 0 ? tableRecord(game, idx) : 0u);
#endif
    if (rec.addr == 0)
        return 0;
    if (field<uint32_t>(rec, kCheck) == 0)
        return 0;
    const uint32_t peer = field<uint32_t>(rec, kPeer);
    if (peer == 0)
        return 0;
    if (field<uint32_t>(gptr<void>(peer), kCheck) == 0)
        return 0;
    return peer == self.addr ? field<uint32_t>(rec, kResult) : 0u;
}

// orig mugen-1 0x0018ee10, eigou-1 0x00194470, eigou-2 0x0018f970; cluster 2207
// Game_SetCgListVisible(flag) on the three Cg lists at +0x890, +0x8b4 and +0x8d8 (+0x998, +0x9bc, +0x9e0 on eigou-1).
void Game_SetThreeCgListsVisible(gptr<void> self, int32_t flag)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kA = 0x998, kB = 0x9BC, kC = 0x9E0;
#else
    constexpr uint32_t kA = 0x890, kB = 0x8B4, kC = 0x8D8;
#endif
    Game_SetCgListVisible(gptr<void>(self.addr + kA), flag);
    Game_SetCgListVisible(gptr<void>(self.addr + kB), flag);
    Game_SetCgListVisible(gptr<void>(self.addr + kC), flag);
}
GA2_END_DISC_NS
