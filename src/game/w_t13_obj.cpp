// Object functions of the game proper (wave t13): the two-pointer table reads of the game object, the Cg start/hide
// state step, the pair setter that steps a Cg pair animation, the slot-object scans and the CEnemyUnitModel field
// initialiser. Per-disc offsets and counts are taken from the instruction listings.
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

// orig zettai 0x0016f888, mugen-1 0x0017a2b0, mugen-2 0x00171328, eigou-1 0x0017e000, eigou-2 0x0017add0; cluster C01918
// With the game object g (the global pointer): when the table word idx of g is non-zero, and it addresses a record whose
// word at +0x364 is non-zero and whose signed word at +0x1d0 is positive (offsets per disc), stores that table word at
// +0x2fc (per disc) of self. The table reader is Game_GetTableWord174 (Game_GetTableWord178 on mugen-1 and eigou-2); the
// global is read again for every call.
void Game_StoreTableWordIfRecordActive(gptr<void> self, int32_t idx)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOffA = 0x3BC, kOffB = 0x204, kOffDst = 0x340;
#define GA2_T13_TABLE(g, i) Game_GetTableWord178(g, i)
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffA = 0x3EC, kOffB = 0x208, kOffDst = 0x360;
#define GA2_T13_TABLE(g, i) Game_GetTableWord174(g, i)
#else
    constexpr uint32_t kOffA = 0x364, kOffB = 0x1D0, kOffDst = 0x2FC;
#define GA2_T13_TABLE(g, i) Game_GetTableWord174(g, i)
#endif
    const auto game = [] { return gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)); };
    if (GA2_T13_TABLE(game(), idx) == 0u)
        return;
    if (field<uint32_t>(gptr<void>(GA2_T13_TABLE(game(), idx)), kOffA) == 0u)
        return;
    if (field<int32_t>(gptr<void>(GA2_T13_TABLE(game(), idx)), kOffB) <= 0)
        return;
    field<uint32_t>(self, kOffDst) = GA2_T13_TABLE(game(), idx);
#undef GA2_T13_TABLE
}

// orig zettai 0x001d2dd8, mugen-1 0x001eb008, mugen-2 0x001d4878, eigou-1 0x001f4ff8, eigou-2 0x001ebbe8; cluster C03344
// State word at +0x70 (negative: nothing happens): 0 starts the Cg object at +0x4c (mode 2, time 0.0) on the manager at
// +0x48 and hides the object at +0x50; 1 only hides the object at +0x50; any state >= 0 is then set to -1.
void Game_RunCgStateAt70(gptr<void> self)
{
    const int32_t state = field<int32_t>(self, 0x70);
    if (state < 0)
        return;
    if (state == 0)
    {
        Cg_Start(0.0f, gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x4C)), 2);
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x50)), 0);
    }
    else if (state == 1)
    {
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(field<uint32_t>(self, 0x50)), 0);
    }
    field<int32_t>(self, 0x70) = -1;
}

// orig zettai 0x001d5ab8, mugen-1 0x001edcf8, mugen-2 0x001d7560, eigou-1 0x001f7da8, eigou-2 0x001ee8d8; cluster C03386
// Stores the float pair (x in f12, y in f13) at +0x88 / +0x8c of self and runs Game_StepCgPairAnim with a delta of 0.0.
void Game_SetCgPairAndStep(gptr<void> self, float x, float y)
{
    field<float>(self, 0x88) = x;
    field<float>(self, 0x8C) = y;
    Game_StepCgPairAnim(self, 0.0f);
}

// orig zettai 0x001d8788, mugen-1 0x001f0da0, mugen-2 0x001da230, eigou-1 0x001fb080, eigou-2 0x001f1980; cluster C03470
// Scans the object pointers in the pairs of words from +0x50 (8 bytes per pair: 3 pairs on zettai and mugen-2, 4 on mugen-1
// and eigou-2, 6 on eigou-1): 0 as soon as a non-null pointer's object has a non-zero word at +0x3c (+0x40 on eigou-1),
// else 1.
uint32_t Game_NoSlotObjectBusy(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int32_t kPairs = 4;
    constexpr uint32_t kOffWord = 0x3C;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kPairs = 6;
    constexpr uint32_t kOffWord = 0x40;
#else
    constexpr int32_t kPairs = 3;
    constexpr uint32_t kOffWord = 0x3C;
#endif
    for (int32_t i = 0; i < kPairs; ++i)
    {
        for (int32_t k = 0; k < 2; ++k)
        {
            const uint32_t p = field<uint32_t>(self, static_cast<uint32_t>(i) * 8u + 0x50u + static_cast<uint32_t>(k) * 4u);
            if (p != 0u && field<uint32_t>(gptr<void>(p), kOffWord) != 0u)
                return 0u;
        }
    }
    return 1u;
}

// orig zettai 0x001d87e8, mugen-1 0x001f0e00, mugen-2 0x001da290, eigou-1 0x001fb0e0, eigou-2 0x001f19e0; cluster C03471
// Stores the float pair (x in f12 -> +0x24, y in f13 -> +0x28; the y store comes first) into every non-null object
// pointer of the two groups of pairs from +0x50 (3 pairs per group on zettai and mugen-2, 4 on mugen-1 and eigou-2, 6 on
// eigou-1 where the last pair of each group is skipped; 8 bytes per pair, groups 24 / 32 / 48 bytes apart).
void Game_SetSlotObjectFloatPair(gptr<void> self, float x, float y)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kPerGroup = 4;
    constexpr bool kSkipLast = false;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kPerGroup = 6;
    constexpr bool kSkipLast = true;
#else
    constexpr uint32_t kPerGroup = 3;
    constexpr bool kSkipLast = false;
#endif
    for (uint32_t g = 0; g < 2; ++g)
    {
        for (uint32_t j = 0; j < kPerGroup; ++j)
        {
            if (kSkipLast && j == kPerGroup - 1)
                continue;
            for (uint32_t k = 0; k < 2; ++k)
            {
                const uint32_t p = field<uint32_t>(self, (g * kPerGroup + j) * 8u + 0x50u + k * 4u);
                if (p != 0u)
                {
                    field<float>(gptr<void>(p), 0x28) = y;
                    field<float>(gptr<void>(p), 0x24) = x;
                }
            }
        }
    }
}

// orig zettai 0x0018d030, mugen-2 0x0018ead0; cluster C06945
// Field initialiser of a CEnemyUnitModel (vtable symbol vtbl_CEnemyUnitModel in the program's symbols): stores the vtable
// at +0, zeroes or sets the listed words (the stores in the listing's order), clears one global word and the six words
// +0x70..+0x84, and sets the float at +0xbc to 2.0.
void Game_InitEnemyUnitModelFields(gptr<void> self)
{
    field<uint32_t>(self, 0x00) = kData_VtblCEnemyUnitModel_2d57b8;
    field<uint32_t>(self, 0x10) = 0u;
    field<int32_t>(self, 0x64) = -1;
    field<uint32_t>(self, 0x08) = 0u;
    field<uint32_t>(self, 0x0C) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x1C) = 0u;
    field<uint32_t>(self, 0x20) = 0u;
    field<uint32_t>(self, 0x24) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    field<uint32_t>(self, 0x2C) = 0u;
    field<uint32_t>(self, 0x30) = 0u;
    field<uint32_t>(self, 0x50) = 0u;
    field<uint32_t>(self, 0x54) = 0u;
    field<uint32_t>(self, 0x58) = 0u;
    field<uint32_t>(self, 0x5C) = 1u;
    field<uint32_t>(self, 0x60) = 1u;
    at<uint32_t>(kData_Word_2cd36c) = 0u;
    field<uint32_t>(self, 0x68) = 1u;
    field<uint32_t>(self, 0x6C) = 0u;
    for (uint32_t off = 0x84; off >= 0x70; off -= 4)
        field<uint32_t>(self, off) = 0u;
    field<uint32_t>(self, 0xBC) = 0x40000000u; // 2.0f
}
GA2_END_DISC_NS
