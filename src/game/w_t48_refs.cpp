// Reference replacement over a list of objects (wave t48). Names are descriptive (no symbols). Every number that differs between the
// discs is taken from that disc's instruction listing; the three data tables are kData_ addresses of the generated header.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t48.h"
#include "ga2/field.h"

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
}

// orig zettai 0x0013c600, mugen-1 0x0013d7b8, mugen-2 0x0013d160, eigou-1 0x0013d418, eigou-2 0x0013e580; cluster C01020
// With the selector word sel (+0x44 on zettai, +0x80 on mugen-1 and eigou-2, +0x48 on mugen-2, +0x68 on eigou-1) and the count
// word at (base + 4 * sel) (+0x5c, +0x98, +0x60, +0x80), for i in 0 .. count - 1 (count re-read after every call, the selector
// too): Common_ReplaceReference_C00617(the word +0xc, target, value) where value is the first word (+0x3c, +0x78, +0x40, +0x60)
// when the compared word (+0x58, +0x94, +0x5c, +0x7c) equals i, else the second (+0x40, +0x7c, +0x44, +0x64). The target is the
// word +0x28 + 4 i on zettai; on the other discs the word at +0x20 + 4 * entry of the base (self + 8; self on eigou-1) with entry =
// the word of the program's table at row sel (6 words wide on mugen-1 and eigou-2, 5 on mugen-2 and eigou-1), column i.
void Game_ReplaceReferencesFromList_C01020(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSelector = 0x44, kCounts = 0x5C, kCompared = 0x58, kFirst = 0x3C, kSecond = 0x40;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kSelector = 0x80, kCounts = 0x98, kCompared = 0x94, kFirst = 0x78, kSecond = 0x7C, kRow = 6, kBase = 8;
    constexpr uint32_t kTable = kData_Table_C01020_A;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSelector = 0x48, kCounts = 0x60, kCompared = 0x5C, kFirst = 0x40, kSecond = 0x44, kRow = 5, kBase = 8;
    constexpr uint32_t kTable = kData_Table_C01020_B;
#else // eigou-1
    constexpr uint32_t kSelector = 0x68, kCounts = 0x80, kCompared = 0x7C, kFirst = 0x60, kSecond = 0x64, kRow = 5, kBase = 0;
    constexpr uint32_t kTable = kData_Table_C01020_C;
#endif
    int32_t selector = field<int32_t>(self, kSelector);
    int32_t count = field<int32_t>(self, static_cast<uint32_t>(selector) * 4u + kCounts);
    if (count <= 0)
        return;
    int32_t i = 0;
    do
    {
        const uint32_t value = field<int32_t>(self, kCompared) == i ? field<uint32_t>(self, kFirst) : field<uint32_t>(self, kSecond);
        uint32_t target;
#if GA2_DISC_IS(ZETTAI)
        target = field<uint32_t>(self, 0x28u + static_cast<uint32_t>(i) * 4u);
#else
        const uint32_t entry = field<uint32_t>(gptr<void>(kTable), (static_cast<uint32_t>(selector) * kRow + static_cast<uint32_t>(i)) << 2);
        target = field<uint32_t>(self, (entry << 2) + kBase + 0x20u);
#endif
        Common_ReplaceReference_C00617(sx(field<uint32_t>(self, 0xC)), sx(target), sx(value));
        i = i + 1;
        selector = field<int32_t>(self, kSelector);
        count = field<int32_t>(self, static_cast<uint32_t>(selector) * 4u + kCounts);
    } while (i < count);
}
GA2_END_DISC_NS
