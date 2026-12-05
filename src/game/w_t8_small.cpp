// Small functions of the game proper (wave t8): empty functions, constant results, word accessors, short searches and the
// slot-record visibility test. Offsets that differ between the disc families (A = zettai + mugen-2, B = mugen-1 + eigou-2,
// C = eigou-1) are per-family constants read from the instruction listings of each disc; a function that does not exist on a
// disc keeps the family-B value there (never executed).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t8.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x00155ea0, mugen-1 0x00159e10, mugen-2 0x00156798, eigou-1 0x0015bdd8, eigou-2 0x0015ac80; cluster 1424
// Returns at once.
void Game_EmptyFn1424() {}

// orig zettai 0x0016c8c0, mugen-1 0x00177368, mugen-2 0x0016e360, eigou-1 0x0017b030, eigou-2 0x00177e88; cluster 1886
// Returns at once.
void Game_EmptyFn1886() {}

// orig mugen-1 0x0015e250, eigou-1 0x001602b0, eigou-2 0x0015ec80; cluster 1504
// Returns idx when the word idx of the table at +0x3d0 is non-zero, otherwise 0 (daddu / movz).
int32_t Game_GetIndexIfWord3D0(gptr<void> self, int32_t idx)
{
    const uint32_t w = field<uint32_t>(self, static_cast<uint32_t>(idx) * 4u + 0x3D0u);
    return w == 0u ? 0 : idx;
}

// orig mugen-1 0x0016fec0, eigou-1 0x00173b90, eigou-2 0x001709e0; cluster 1726
// The float at +0xb84 (+0xd70 on eigou-1).
float Game_GetFloatB84(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    return field<float>(self, 0xD70);
#else
    return field<float>(self, 0xB84);
#endif
}

// orig mugen-1 0x001c0178, eigou-1 0x001c73d0, eigou-2 0x001c0d10; cluster 2837
// Returns 1.
uint32_t Game_ReturnOne2837()
{
    return 1u;
}

// orig mugen-2 0x001be948; cluster 7347
// Returns 1 (the same body as C02837, which mugen-2 does not have).
uint32_t Game_ReturnOne7347()
{
    return 1u;
}

// orig mugen-1 0x001720c0, eigou-1 0x00175d90, eigou-2 0x00172be0; cluster 1783
// Entry count of the pointer list at +0x40 of the object the word at +4 points to ((end - begin) >> 2, arithmetic, list begin
// at +4 and end at +8 of the list); 0 when there is no such object.
int32_t Game_GetCountOfList40(gptr<void> self)
{
    const uint32_t obj = field<uint32_t>(self, 4);
    if (obj == 0u)
        return 0;
    const int32_t begin = field<int32_t>(gptr<void>(obj + 0x40u), 4);
    const int32_t end = field<int32_t>(gptr<void>(obj + 0x40u), 8);
    return (end - begin) >> 2;
}

// orig mugen-1 0x0017bcd8, eigou-1 0x0017fb38, eigou-2 0x0017c7f8; cluster 1932
// 1 when the word at +0x16c is 0 or 0x32 (0x3c on eigou-1), else 0.
uint32_t Game_IsWord16CZeroOrLimit(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kLimit = 0x3C;
#else
    constexpr int32_t kLimit = 0x32;
#endif
    const int32_t w = field<int32_t>(self, 0x16C);
    if (w == 0)
        return 1u;
    return w == kLimit ? 1u : 0u;
}

// orig zettai 0x001cbf90, mugen-1 0x001e3a98, mugen-2 0x001cda30, eigou-1 0x001ed9d8, eigou-2 0x001e4678; cluster 3232
// The address of a data object (lui / addiu).
gptr<void> Game_AddressOfData3232()
{
    return gptr<void>(kData_DataObj_2e43f0);
}

// orig zettai 0x001d5d00, mugen-1 0x001edf40, mugen-2 0x001d77a8, eigou-1 0x001f7ff0, eigou-2 0x001eeb20; cluster 3394
// 1 when the word at +0xa4 is 6 (7 on eigou-1), else 0 (xori / sltiu).
uint32_t Game_IsWordA4Final(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kValue = 7u;
#else
    constexpr uint32_t kValue = 6u;
#endif
    return field<uint32_t>(self, 0xA4) == kValue ? 1u : 0u;
}

// orig zettai 0x001d83b0, mugen-1 0x001f0948, mugen-2 0x001d9e58, eigou-1 0x001fab40, eigou-2 0x001f1528; cluster 3458
// Index of the first entry whose word equals key in the table of 8 byte entries at +0x80 (+0x90 with 4 entries on mugen-1 and
// eigou-2, +0xb0 with 6 entries on eigou-1; 3 entries on zettai and mugen-2); -1 when none.
int32_t Game_FindWordInStride8Table(gptr<void> self, int32_t key)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kBase = 0xB0, kCount = 6;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kBase = 0x90, kCount = 4;
#else
    constexpr uint32_t kBase = 0x80, kCount = 3;
#endif
    for (uint32_t i = 0; i < kCount; ++i)
    {
        if (field<int32_t>(self, kBase + i * 8u) == key)
            return static_cast<int32_t>(i);
    }
    return -1;
}

// orig eigou-1 0x00173130; cluster 1691
// The first record of the 100 pointers at +0x178 whose word +0x170 equals key (empty entries are skipped), else 0.
uint32_t Game_FindRecordByWord170(gptr<void> self, int32_t key)
{
    uint32_t p = self.addr + 0x178u;
    uint32_t rec = 0u;
    int32_t n = 0;
    do
    {
        const uint32_t v = field<uint32_t>(gptr<void>(p), 0);
        p += 4u;
        rec = v;
        if (v != 0u)
        {
            if (field<int32_t>(gptr<void>(v), 0x170) == key)
                return rec;
        }
        n = n + 1;
    } while (n < 0x64);
    return 0u;
}

// orig zettai 0x00159318, mugen-1 0x0015f728, mugen-2 0x0015adb0, eigou-1 0x001617a8, eigou-2 0x00160158; cluster 1538
// Cg_TestVisible(the Cg manager at +0x48, the record the selected index names); 0 when the record is empty. The record is the
// word idx of the table at +0x124 (+0x128, +0x158 on eigou-1), idx the word at +0x1f0 (+0x1f4, +0x254 on eigou-1). Tail call.
uint32_t Game_TestVisibleOfSelectedRecord(gptr<void> self)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kIdx = 0x254, kTab = 0x158;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kIdx = 0x1F4, kTab = 0x128;
#else
    constexpr uint32_t kIdx = 0x1F0, kTab = 0x124;
#endif
    const uint32_t idx = field<uint32_t>(self, kIdx);
    const uint32_t rec = field<uint32_t>(self, idx * 4u + kTab);
    if (rec == 0u)
        return 0u;
    return Cg_TestVisible(gptr<void>(field<uint32_t>(self, 0x48)), gptr<void>(rec));
}
GA2_END_DISC_NS
