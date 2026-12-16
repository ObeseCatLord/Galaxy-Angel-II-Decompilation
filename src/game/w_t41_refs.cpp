// t41: reference and flag updates of the game proper that feed the Cg bit setter (Cg_SetBit30), the reference replacer
// (Common_ReplaceReference_C00617) and the colour setter (Cg_SetColorBytes). Names are descriptive (no symbols); every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t41.h"
#include "ga2/field.h"
#include "ga2/ee.h"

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
    // Word `index` of a table of the program's data.
    uint32_t tableWord(uint32_t table, uint32_t index)
    {
        return field<uint32_t>(gptr<void>(table), index * 4u);
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x0014fd58; cluster C01279
// Replaces the reference at +0x28 of the object at +0x58 by the word picked from the table at +0x264 of self (entry
// 2 * (n - 1) + the word at +0x118 + 4 * +0x1ac, where n is the word at +0x100 + 4 * +0x1ac; the first argument is the word +0x48), prepares the
// axis scales (flag 0) and, when the word at +0x7c + 4 * (n - 1) is not zero, stores it at +4 of the object at +0x970 and copies the
// 16 bytes at +0xa0 + 0x10 * (n - 1) to +0x20 of that object.
void Game_RefreshEntryReference_C01279(gptr<void> self)
{
    const uint32_t base = self.addr;
    const uint32_t selector = field<uint32_t>(self, 0x1AC);
    const uint32_t row = (selector << 2) + base;
    uint32_t entry = field<uint32_t>(gptr<void>(row), 0x100);
    const uint32_t tableBase = field<uint32_t>(gptr<void>(row), 0x118);
    entry = entry - 1u;
    const uint32_t valueAddr = (((entry << 1) + tableBase) << 2) + base;
    Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(field<uint32_t>(self, 0x58)),
                                   sx(field<uint32_t>(gptr<void>(valueAddr), 0x264)));
    Game_SetupAxisScalesFromTables(self, 0);
    const uint32_t source = base + (entry << 4) + 0xA0u;
    const uint32_t record = field<uint32_t>(gptr<void>((entry << 2) + base), 0x7C);
    if (record != 0u)
    {
        const uint32_t target = field<uint32_t>(self, 0x970);
        field<uint32_t>(gptr<void>(target), 4) = record;
        ::ga2::store128(target + 0x20u, ::ga2::load128(source));
    }
}
#endif

// orig mugen-1 0x0015ef88, eigou-1 0x00160fe8, eigou-2 0x0015f9b8; cluster C01528
// Mode word at +0x1f8 (+0x258 on eigou-1): three reference replacements on the object at +0x48 (first argument), targets +0x50,
// +0x54, +0x5c and sources +0x60 / +0x64: mode 0 takes (+0x64, +0x60, +0x60), mode 1 (+0x60, +0x64, +0x60), mode 2
// (+0x60, +0x60, +0x64); any other mode does nothing.
void Game_ReplaceReferencesByMode_C01528(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMode = 0x258;
#else
    constexpr uint32_t kMode = 0x1F8;
#endif
    const int32_t mode = field<int32_t>(self, kMode);
    uint32_t first;
    uint32_t second;
    uint32_t third;
    if (mode == 0)
    {
        first = 0x64;
        second = 0x60;
        third = 0x60;
    }
    else if (mode == 1)
    {
        first = 0x60;
        second = 0x64;
        third = 0x60;
    }
    else if (mode == 2)
    {
        first = 0x60;
        second = 0x60;
        third = 0x64;
    }
    else
    {
        return;
    }
    Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(field<uint32_t>(self, 0x50)), sx(field<uint32_t>(self, first)));
    Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(field<uint32_t>(self, 0x54)), sx(field<uint32_t>(self, second)));
    Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x48)), sx(field<uint32_t>(self, 0x5C)), sx(field<uint32_t>(self, third)));
}

// orig mugen-1 0x0013ee40, eigou-1 0x0013ea50, eigou-2 0x0013fc70; cluster C01037
// Six groups g. The word at +0xf8 selects the group (flag 1 for it, else 0): the three objects at +0x28 + 4 * (first[g] + i) get that
// flag through Cg_SetBit30 (first argument: the word +0x20). Then count[g] reference replacements (first argument +0x20) on the objects
// from +0x28 + 4 * start[g]: replacement j takes the word +0xe0 + 4 * (pair[2 g + (j != 0)] + (word at +0xfc + 4 g == j)).
// The tables are consecutive words of the program's data: count (6), first (6), start (6) and pair (12).
void Game_UpdateGroupReferences6_C01037(gptr<void> self)
{
    const uint32_t base = self.addr;
    const uint32_t list = base + 8u;
    const uint32_t kCount = kData_Words_2f9e80;
    const uint32_t kFirst = kData_Words_2f9e80 + 0x18u;
    const uint32_t kStart = kData_Words_2f9e80 + 0x30u;
    const uint32_t kPair = kData_Words_2f9e80 + 0x48u;
    for (int32_t group = 0; group < 6; ++group)
    {
        const uint32_t g4 = static_cast<uint32_t>(group) * 4u;
        const uint32_t g8 = static_cast<uint32_t>(group) * 8u;
        const int32_t flag = static_cast<int64_t>(field<int32_t>(self, 0xF8)) == group ? 1 : 0;
        uint32_t objAddr = (word(kFirst + g4) << 2) + list + 0x20u;
        for (int32_t n = 2; n >= 0; --n)
        {
            const uint32_t obj = word(objAddr);
            objAddr += 4u;
            Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(obj), flag);
        }
        const int32_t count = static_cast<int32_t>(word(kCount + g4));
        if (count <= 0)
            continue;
        uint32_t source = (word(kStart + g4) << 2) + list + 0x20u;
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t pairIndex = i != 0 ? (g8 + 4u) : g8;
            const uint32_t match = static_cast<int64_t>(field<int32_t>(self, 0xFC + g4)) == i ? 1u : 0u;
            const uint32_t obj = word(source);
            const uint32_t slot = ((word(kPair + pairIndex) + match) << 2) + base;
            const uint32_t value = field<uint32_t>(gptr<void>(slot), 0xE0);
            source += 4u;
            Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x20)), sx(obj), sx(value));
        }
    }
}

// orig mugen-1 0x0013f6f0, eigou-1 0x0013f300, eigou-2 0x00140520; cluster C01042
// Five groups g, as Game_UpdateGroupReferences6_C01037 with the selector word at +0xd4, the replacement flags at +0xd8 + 4 g and the
// values taken from +0xbc + 4 * (pair[...] + match) (the word array of +0xc).
void Game_UpdateGroupReferences5_C01042(gptr<void> self)
{
    const uint32_t base = self.addr;
    const uint32_t list = base + 8u;
    const uint32_t kCount = kData_Words_2f9fc0;
    const uint32_t kFirst = kData_Words_2f9fc0 + 0x18u;
    const uint32_t kStart = kData_Words_2f9fc0 + 0x30u;
    const uint32_t kPair = kData_Words_2f9fc0 + 0x48u;
    for (int32_t group = 0; group < 5; ++group)
    {
        const uint32_t g4 = static_cast<uint32_t>(group) * 4u;
        const uint32_t g8 = static_cast<uint32_t>(group) * 8u;
        const int32_t flag = static_cast<int64_t>(field<int32_t>(self, 0xD4)) == group ? 1 : 0;
        uint32_t objAddr = (word(kFirst + g4) << 2) + list + 0x20u;
        for (int32_t n = 2; n >= 0; --n)
        {
            const uint32_t obj = word(objAddr);
            objAddr += 4u;
            Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(obj), flag);
        }
        const int32_t count = static_cast<int32_t>(word(kCount + g4));
        if (count <= 0)
            continue;
        uint32_t source = (word(kStart + g4) << 2) + list + 0x20u;
        for (int32_t i = 0; i < count; ++i)
        {
            const uint32_t pairIndex = i != 0 ? (g8 + 4u) : g8;
            const uint32_t match = static_cast<int64_t>(field<int32_t>(self, 0xD8 + g4)) == i ? 1u : 0u;
            const uint32_t obj = word(source);
            const uint32_t slot = ((word(kPair + pairIndex) + match) << 2) + base + 0xCu;
            const uint32_t value = field<uint32_t>(gptr<void>(slot), 0xB0);
            source += 4u;
            Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0x20)), sx(obj), sx(value));
        }
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00142c88; cluster C01109
// First argument of every call: the word +4. Twice (objects +0x28 / +0x2c, then +0x40 / +0x44): the reference replacements taking the
// words +0x64 + 4 * (+0x98) and +0x7c + 4 * (+0x9c). Then for j = 0, 1, 2: the object +0x1c + 4 j takes the word +0x4c + 4 * (2 j +
// (+0x94 == j)), and the object +0x28 + 4 j gets the colour bytes (ff, ff, ff, ff) when +0x94 == j, else (ff, ff, ff, c0) in the
// order the original spills them (word 0x00ffffff | alpha << 24). Last the objects +0xb68 / +0xb6c take the words +0xb74 / +0xb70
// (the word +0xb64 not zero) or +0xb70 / +0xb74.
void Game_UpdateReferencesAndColors_C01109(gptr<void> self)
{
    const uint32_t base = self.addr;
    uint32_t objects = base + 0x2Cu;
    for (int32_t pass = 0; pass < 2; ++pass)
    {
        const uint32_t firstIndex = field<uint32_t>(self, 0x98);
        const uint32_t firstObj = word(objects - 4u);
        const uint32_t firstValue = field<uint32_t>(gptr<void>((firstIndex << 2) + base + 4u), 0x60);
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(firstObj), sx(firstValue));
        const uint32_t secondIndex = field<uint32_t>(self, 0x9C);
        const uint32_t secondObj = word(objects);
        objects += 0x18u;
        const uint32_t secondValue = field<uint32_t>(gptr<void>((secondIndex << 2) + base + 0xCu), 0x70);
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(secondObj), sx(secondValue));
    }
    for (int32_t j = 0; j < 3; ++j)
    {
        const uint32_t jj = static_cast<uint32_t>(j);
        const uint32_t match = static_cast<int64_t>(field<int32_t>(self, 0x94)) == j ? 1u : 0u;
        const uint32_t obj = field<uint32_t>(self, 0x1C + 4u * jj);
        const uint32_t value = field<uint32_t>(gptr<void>((((jj << 1) + match) << 2) + base + 0xCu), 0x40);
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(obj), sx(value));
        const uint32_t alpha = static_cast<int64_t>(field<int32_t>(self, 0x94)) == j ? 0xFFu : 0xC0u;
        const uint32_t colorObj = field<uint32_t>(self, 0x28 + 4u * jj);
        Cg_SetColorBytes(gptr<void>(field<uint32_t>(self, 4)), gptr<void>(colorObj), 0x00FFFFFFu | (alpha << 24));
    }
    if (field<uint32_t>(self, 0xB64) != 0u)
    {
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(field<uint32_t>(self, 0xB68)), sx(field<uint32_t>(self, 0xB74)));
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(field<uint32_t>(self, 0xB6C)), sx(field<uint32_t>(self, 0xB70)));
    }
    else
    {
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(field<uint32_t>(self, 0xB68)), sx(field<uint32_t>(self, 0xB70)));
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 4)), sx(field<uint32_t>(self, 0xB6C)), sx(field<uint32_t>(self, 0xB74)));
    }
}
#endif

GA2_END_DISC_NS
