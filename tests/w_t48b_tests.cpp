// Art-free tests of the wave t48 natives, part two (compiled once per disc): the reference replacement over a list (C01020), the two
// settings loaders over a synthetic CIdxRead (C02081, C02098), the triangle fan (C01292) and the linked record block (C03522). Per-disc
// numbers below are the lui / addiu pairs and offsets of each disc's instruction listing (the dossiers), not the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t48.h"
#include "ga2/ee.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/abi.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"
#include "w_strtod_env.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kRegion = 0x00800000u;
        constexpr uint32_t kRegionSize = 0x00100000u;
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kObjs = 0x00840000u; // objects, 0x100 apart
        constexpr uint32_t kVals = 0x00860000u; // referenced values, 0x100 apart
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t obj(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t val(uint32_t k) { return kVals + 0x100u * k; }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        // lui / addiu: (high << 16) + the sign-extended low half
        constexpr uint32_t pair(uint32_t high, int32_t low) { return (high << 16) + static_cast<uint32_t>(low); }

        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
            std::memset(mem(kRegion), 0, kRegionSize);
        }
        bool sameAsModel(const std::function<void()> &model, const std::function<void()> &run)
        {
            const auto before = snap();
            model();
            const auto expected = snap();
            restore(before);
            run();
            return snap() == expected;
        }
        // The documented effects of Common_ReplaceReference_C00617 (old reference 0 in these tests).
        void repl(uint32_t o, uint32_t v)
        {
            if (o == 0 || R32(o + 8) != 0)
                return;
            W32(o + 0x28, v);
            if (v != 0)
                W32(v + 0x18, R32(v + 0x18) + 1u);
        }

        // ------------------------------------------------------------------------------------------------ C01020
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kSel = 0x44, kCounts = 0x5C, kCmp = 0x58, kFirst = 0x3C, kSecond = 0x40;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kSel = 0x80, kCounts = 0x98, kCmp = 0x94, kFirst = 0x78, kSecond = 0x7C, kRow = 6, kBase = 8;
        constexpr uint32_t kTable = kData_Table_C01020_A;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSel = 0x48, kCounts = 0x60, kCmp = 0x5C, kFirst = 0x40, kSecond = 0x44, kRow = 5, kBase = 8;
        constexpr uint32_t kTable = kData_Table_C01020_B;
#else
        constexpr uint32_t kSel = 0x68, kCounts = 0x80, kCmp = 0x7C, kFirst = 0x60, kSecond = 0x64, kRow = 5, kBase = 0;
        constexpr uint32_t kTable = kData_Table_C01020_C;
#endif
        // The table entry of row r, column c (distinct small numbers 0 .. 7) and the word of self that holds the target of entry e.
#if GA2_DISC_IS(ZETTAI)
        uint32_t targetWord(uint32_t, uint32_t i) { return kSelf + 0x28u + 4u * i; }
#else
        uint32_t entryOf(uint32_t r, uint32_t c) { return (r * 3u + c * 5u + 1u) % 6u; }
        uint32_t targetWord(uint32_t r, uint32_t c) { return kSelf + kBase + 0x20u + 4u * entryOf(r, c); }
#endif

        void prepareList(uint32_t sel, int32_t count, uint32_t cmp)
        {
            begin();
            for (uint32_t k = 0; k < 32; ++k)
            {
                W32(obj(k) + 0x10, 0x10u + k);
                W32(val(k) + 0x18, 5u + k);
            }
            W32(kSelf + 0xC, 0x1234u);
            W32(kSelf + kSel, sel);
            for (uint32_t r = 0; r < 3; ++r)
                W32(kSelf + kCounts + 4u * r, r == sel ? static_cast<uint32_t>(count) : 1u);
            W32(kSelf + kCmp, cmp);
            W32(kSelf + kFirst, val(1));
            W32(kSelf + kSecond, val(2));
#if GA2_DISC_IS(ZETTAI)
            for (uint32_t i = 0; i < 5; ++i) // the words from +0x3c on are other members
                W32(targetWord(sel, i), obj(i));
#else
            for (uint32_t e = 0; e < 6; ++e)
                W32(kSelf + kBase + 0x20u + 4u * e, obj(e));
            for (uint32_t r = 0; r < 3; ++r)
                for (uint32_t c = 0; c < kRow; ++c)
                    W32(kTable + 4u * (r * kRow + c), entryOf(r, c));
#endif
        }

        void testReplaceFromList()
        {
            // the generated table addresses against the listings' lui / addiu pairs
#if GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kTable == pair(0x30, -0x64E0));
#elif GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(kTable == pair(0x30, -0x51B0));
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kTable == pair(0x2E, -0x1170));
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kTable == pair(0x30, 0x7DA0));
#endif
            for (uint32_t sel : {0u, 1u, 2u})
                for (int32_t count : {0, 1, 2, 4, -1, -5})
                    for (uint32_t cmp : {0u, 1u, 3u, 99u})
                    {
                        prepareList(sel, count, cmp);
                        const bool same = sameAsModel(
                            [&] {
                                for (int32_t i = 0; i < count; ++i)
                                {
                                    const uint32_t target = R32(targetWord(sel, static_cast<uint32_t>(i)));
                                    const uint32_t value = (cmp == static_cast<uint32_t>(i)) ? R32(kSelf + kFirst) : R32(kSelf + kSecond);
                                    repl(target, value);
                                }
                            },
                            [&] { Game_ReplaceReferencesFromList_C01020(gptr<void>(kSelf)); });
                        GA2T_CHECK(same);
                    }
            // anchored: sel 1, count 3, compared word 1: objects 0, 1, 2 (of that row) get second, first, second
            prepareList(1, 3, 1);
            Game_ReplaceReferencesFromList_C01020(gptr<void>(kSelf));
            GA2T_CHECK(R32(R32(targetWord(1, 0)) + 0x28) == val(2) && R32(R32(targetWord(1, 1)) + 0x28) == val(1) &&
                       R32(R32(targetWord(1, 2)) + 0x28) == val(2));
            GA2T_CHECK(R32(val(2) + 0x18) == 5u + 2u + 2u && R32(val(1) + 0x18) == 5u + 1u + 1u);
            // a negative count or one of zero does nothing; the selector word of another row is not looked at
            prepareList(2, 0, 0);
            const auto before = snap();
            Game_ReplaceReferencesFromList_C01020(gptr<void>(kSelf));
            GA2T_CHECK(snap() == before);
            // the count is read again after every call: the replacement of the first target stores the value 2 over the count word
            // (the target is the object whose +0x28 member is that word), so only two of the five passes happen
            {
                prepareList(0, 5, 99);
                const uint32_t countWord = kSelf + kCounts;
                W32(kSelf + kFirst, 0u); // the word +8 of the target must be zero: it is this member (never used with a compared word of 99)
                W32(targetWord(0, 0), countWord - 0x28u);
                W32(kSelf + kSecond, 2u);
                Game_ReplaceReferencesFromList_C01020(gptr<void>(kSelf));
                GA2T_CHECK(R32(countWord) == 2u);
                GA2T_CHECK(R32(R32(targetWord(0, 1)) + 0x28) == 2u);
                GA2T_CHECK(R32(R32(targetWord(0, 2)) + 0x28) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------------ C02081, C02098
        // lui / addiu pairs of the listings: the section and the seven keys, then the seven result words
#if GA2_DISC_IS(ZETTAI)
        const uint32_t kStrings81[8] = {pair(0x2E, 0x1028), pair(0x2E, 0x1038), pair(0x2E, 0x1058), pair(0x2E, 0x1078), pair(0x2E, 0x1098), pair(0x2E, 0x10B8), pair(0x2E, 0x10D0), pair(0x2E, 0x10E8)};
        const uint32_t kWords81 = pair(0x2D, -0x2E98);
        const uint32_t kStrings98[8] = {pair(0x2E, 0x1118), pair(0x2E, 0x1128), pair(0x2E, 0x1148), pair(0x2E, 0x1168), pair(0x2E, 0x1180), pair(0x2E, 0x1198), pair(0x2E, 0x11B0), pair(0x2E, 0x11C8)};
        const uint32_t kWords98 = pair(0x2D, -0x2E48);
#elif GA2_DISC_IS(MUGEN_1)
        const uint32_t kStrings81[8] = {pair(0x30, -0x1CD8), pair(0x30, -0x1CC8), pair(0x30, -0x1CA8), pair(0x30, -0x1C88), pair(0x30, -0x1C68), pair(0x30, -0x1C48), pair(0x30, -0x1C30), pair(0x30, -0x1C18)};
        const uint32_t kWords81 = pair(0x2F, -0x6910);
        const uint32_t kStrings98[8] = {pair(0x30, -0x1BE8), pair(0x30, -0x1BD8), pair(0x30, -0x1BB8), pair(0x30, -0x1B98), pair(0x30, -0x1B80), pair(0x30, -0x1B68), pair(0x30, -0x1B50), pair(0x30, -0x1B38)};
        const uint32_t kWords98 = pair(0x2F, -0x68C0);
#elif GA2_DISC_IS(MUGEN_2)
        const uint32_t kStrings81[8] = {pair(0x2E, 0x2CC8), pair(0x2E, 0x2CD8), pair(0x2E, 0x2CF8), pair(0x2E, 0x2D18), pair(0x2E, 0x2D38), pair(0x2E, 0x2D58), pair(0x2E, 0x2D70), pair(0x2E, 0x2D88)};
        const uint32_t kWords81 = pair(0x2D, -0x1378);
        const uint32_t kStrings98[8] = {pair(0x2E, 0x2DB8), pair(0x2E, 0x2DC8), pair(0x2E, 0x2DE8), pair(0x2E, 0x2E08), pair(0x2E, 0x2E20), pair(0x2E, 0x2E38), pair(0x2E, 0x2E50), pair(0x2E, 0x2E68)};
        const uint32_t kWords98 = pair(0x2D, -0x1328);
#elif GA2_DISC_IS(EIGOU_1)
        const uint32_t kStrings81[8] = {pair(0x31, -0x3688), pair(0x31, -0x3678), pair(0x31, -0x3658), pair(0x31, -0x3638), pair(0x31, -0x3618), pair(0x31, -0x35F8), pair(0x31, -0x35E0), pair(0x31, -0x35C8)};
        const uint32_t kWords81 = pair(0x2F, 0x77A0);
        const uint32_t kStrings98[8] = {pair(0x31, -0x3598), pair(0x31, -0x3588), pair(0x31, -0x3568), pair(0x31, -0x3548), pair(0x31, -0x3530), pair(0x31, -0x3518), pair(0x31, -0x3500), pair(0x31, -0x34E8)};
        const uint32_t kWords98 = pair(0x2F, 0x77F0);
#else
        const uint32_t kStrings81[8] = {pair(0x30, -0x8A8), pair(0x30, -0x898), pair(0x30, -0x878), pair(0x30, -0x858), pair(0x30, -0x838), pair(0x30, -0x818), pair(0x30, -0x800), pair(0x30, -0x7E8)};
        const uint32_t kWords81 = pair(0x2F, -0x5860);
        const uint32_t kStrings98[8] = {pair(0x30, -0x7B8), pair(0x30, -0x7A8), pair(0x30, -0x788), pair(0x30, -0x768), pair(0x30, -0x750), pair(0x30, -0x738), pair(0x30, -0x720), pair(0x30, -0x708)};
        const uint32_t kWords98 = pair(0x2F, -0x5810);
#endif

        uint32_t hashOf(const std::string &s)
        {
            uint32_t h = 0;
            for (unsigned char c : s)
                h = h * 0x25 + c;
            return h;
        }
        void putString(uint32_t at, const std::string &s) { std::memcpy(mem(at), s.c_str(), s.size() + 1); }

        constexpr uint32_t kIdxText = 0x00600000u;
        constexpr uint32_t kIdxSections = 0x00610000u;
        constexpr uint32_t kIdxKeys = 0x00620000u;
        constexpr uint32_t kIdxData = 0x00630000u;
        constexpr uint32_t kReader = 0x00640000u;

        struct Entry
        {
            uint32_t key;      // address of the key string (a program string)
            std::string value; // value text
        };
        struct Section
        {
            uint32_t name; // address of the section name string
            std::vector<Entry> entries;
        };

        // The section name and key strings are read back from guest memory (they were written at the program's addresses).
        std::string cstring(uint32_t at) { return std::string(reinterpret_cast<const char *>(mem(at))); }

        // A reader with the sections laid out as the loader does: a 12 byte record per section, a 20 byte record per key.
        void buildReader(const std::vector<Section> &secs)
        {
            uint32_t textAt = kIdxText;
            uint32_t keyIndex = 0;
            for (size_t s = 0; s < secs.size(); ++s)
            {
                W32(kIdxSections + 12 * static_cast<uint32_t>(s) + 0, hashOf(cstring(secs[s].name)));
                W32(kIdxSections + 12 * static_cast<uint32_t>(s) + 4, secs[s].name);
                W32(kIdxSections + 12 * static_cast<uint32_t>(s) + 8, keyIndex);
                for (const Entry &e : secs[s].entries)
                {
                    const uint32_t value = textAt;
                    putString(value, e.value);
                    textAt += static_cast<uint32_t>(e.value.size()) + 1;
                    const uint32_t at = kIdxKeys + 20 * keyIndex;
                    W32(at + 0, hashOf(cstring(e.key)));
                    W32(at + 4, 0xFFFFFFFFu);
                    W32(at + 8, e.key);
                    W32(at + 12, value);
                    W32(at + 16, static_cast<uint32_t>(e.value.size()));
                    ++keyIndex;
                }
            }
            W32(kIdxData + 0, 1u);
            W32(kIdxData + 4, kIdxText);
            W32(kIdxData + 8, kIdxSections);
            W32(kIdxData + 12, kIdxKeys);
            W32(kIdxData + 16, static_cast<uint32_t>(secs.size()));
            W32(kIdxData + 20, keyIndex);
            W32(kReader + 0, 0x77777777u);
            W32(kReader + 4, 1u);
            W32(kReader + 8, 0x55555555u);
            W32(kReader + 12, kIdxData);
        }
        // The PS2 narrows the double of strtod to float toward zero (__truncdfsf2): the host's nearest float stepped toward zero.
        uint32_t narrowed(const char *text)
        {
            const double exact = std::strtod(text, nullptr);
            float want = static_cast<float>(exact);
            if (std::fabs(static_cast<double>(want)) > std::fabs(exact))
                want = std::nextafter(want, 0.0f);
            return bitsOf(want);
        }

        struct Spec
        {
            const uint32_t *strings;
            uint32_t words;
            bool isInt[7]; // result word i holds an int (else a float)
            const char *values[7]; // value text per key 1..7 (nullptr: the key is absent)
        };

        // Runs `native` with the strings at the program's addresses (text written here) and a reader holding the section among decoys.
        void runLoader(const Spec &spec, bool sectionPresent, const std::function<void()> &native, const std::function<void()> &check)
        {
            t40::GEnv f;
            strtodenv::seedTables();
            strtodenv::seedFreeLists(0x00900000u, 0x00910000u);
            t40::wr(kData_ReentVar, 0x00900000u);
            // the program's character class table (newlib layout: entry 0 for EOF, entry c + 1 for character c) used by strtol
            {
                uint8_t *table = mem(kData_CtypeTable - 1);
                table[0] = 0;
                for (int c = 0; c < 256; ++c)
                {
                    uint8_t flags = 0;
                    if (c < 32 || c == 127)
                        flags = 0x20;
                    if (c >= 9 && c <= 13)
                        flags = 0x28;
                    if (c == ' ')
                        flags = 0x88;
                    if ((c >= 33 && c <= 47) || (c >= 58 && c <= 64) || (c >= 91 && c <= 96) || (c >= 123 && c <= 126))
                        flags = 0x10;
                    if (c >= '0' && c <= '9')
                        flags = 0x04;
                    if (c >= 'A' && c <= 'Z')
                        flags = (c <= 'F') ? 0x41 : 0x01;
                    if (c >= 'a' && c <= 'z')
                        flags = (c <= 'f') ? 0x42 : 0x02;
                    table[1 + c] = flags;
                }
                t40::wr(kData_EmptyStringVar, kData_EmptyString);
                *mem(kData_EmptyString) = 0;
            }
            std::string names[8] = {"SecName", "kA", "kB", "kC", "kD", "kE", "kF", "kG"};
            for (int i = 0; i < 8; ++i)
                putString(spec.strings[i], names[i]);
            std::vector<Entry> mine, decoy;
            for (int k = 0; k < 7; ++k)
            {
                if (spec.values[k] != nullptr)
                    mine.push_back({spec.strings[k + 1], spec.values[k]});
                decoy.push_back({spec.strings[k + 1], "777"});
            }
            // a decoy section first and last, with the same keys and other values
            putString(0x00601000u, "Decoy");
            std::vector<Section> secs;
            secs.push_back({0x00601000u, decoy});
            if (sectionPresent)
                secs.push_back({spec.strings[0], mine});
            secs.push_back({0x00601000u, decoy});
            buildReader(secs);
            for (uint32_t i = 0; i < 7; ++i)
                W32(spec.words + 4u * i, 0xDEADBEEFu);
            W32(spec.words - 4u, 0xA1A1A1A1u);
            W32(spec.words + 28u, 0xA2A2A2A2u);
            f.enter(0u);
            native();
            check();
        }

        void checkLoaded(const Spec &spec, bool sectionPresent)
        {
            for (uint32_t i = 0; i < 7; ++i)
            {
                uint32_t want = 0; // the default: 0.0 / 0
                if (sectionPresent && spec.values[i] != nullptr)
                    want = spec.isInt[i] ? static_cast<uint32_t>(std::strtol(spec.values[i], nullptr, 0)) : narrowed(spec.values[i]);
                GA2T_CHECK(R32(spec.words + 4u * i) == want);
            }
            GA2T_CHECK(R32(spec.words - 4u) == 0xA1A1A1A1u && R32(spec.words + 28u) == 0xA2A2A2A2u);
            // CloseSection: no section selected afterwards
            GA2T_CHECK(R32(kReader + 0) == 0u && R32(kReader + 8) == 0u && R32(kReader + 4) == 1u);
        }

        void testIdxLoaders()
        {
            // the generated addresses against the listings
            const uint32_t gen81[8] = {kData_Section_C02081, kData_Key1_C02081, kData_Key2_C02081, kData_Key3_C02081, kData_Key4_C02081, kData_Key5_C02081, kData_Key6_C02081, kData_Key7_C02081};
            const uint32_t gen98[8] = {kData_Section_C02098, kData_Key1_C02098, kData_Key2_C02098, kData_Key3_C02098, kData_Key4_C02098, kData_Key5_C02098, kData_Key6_C02098, kData_Key7_C02098};
            for (int i = 0; i < 8; ++i)
            {
                GA2T_CHECK(gen81[i] == kStrings81[i]);
                GA2T_CHECK(gen98[i] == kStrings98[i]);
            }
            const uint32_t w81[7] = {kData_Word0_C02081, kData_Word1_C02081, kData_Word2_C02081, kData_Word3_C02081, kData_Word4_C02081, kData_Word5_C02081, kData_Word6_C02081};
            const uint32_t w98[7] = {kData_Word0_C02098, kData_Word1_C02098, kData_Word2_C02098, kData_Word3_C02098, kData_Word4_C02098, kData_Word5_C02098, kData_Word6_C02098};
            for (uint32_t i = 0; i < 7; ++i)
            {
                GA2T_CHECK(w81[i] == kWords81 + 4u * i);
                GA2T_CHECK(w98[i] == kWords98 + 4u * i);
            }

            // C02081: floats from keys 1-4, int key 5, float key 6, int key 7
            const Spec a{kStrings81, kWords81, {false, false, false, false, true, false, true},
                         {"1.5", nullptr, "-2.75", "100", "12", "0.125", "-9"}};
            // C02098: floats from keys 1-6, int key 7
            const Spec b{kStrings98, kWords98, {false, false, false, false, false, false, true},
                         {"3.5", "-0.25", nullptr, "2e2", "0.1", "7.75", "0x20"}};
            for (bool present : {true, false})
            {
                runLoader(a, present, [&] { Game_LoadIdxSettingsA_C02081(gptr<CIdxRead>(kReader)); }, [&] { checkLoaded(a, present); });
                runLoader(b, present, [&] { Game_LoadIdxSettingsB_C02098(gptr<CIdxRead>(kReader)); }, [&] { checkLoaded(b, present); });
            }
            // anchored: float 1.5 is 0x3fc00000; the missing key leaves 0
            runLoader(a, true, [&] { Game_LoadIdxSettingsA_C02081(gptr<CIdxRead>(kReader)); },
                      [&] { GA2T_CHECK(R32(kWords81) == 0x3FC00000u && R32(kWords81 + 4) == 0u && R32(kWords81 + 16) == 12u && R32(kWords81 + 24) == 0xFFFFFFF7u); });
        }

        // ------------------------------------------------------------------------------------------------ C01292
        void seedSinCoefs()
        {
            // the odd sine polynomial of Axl_Sin / Axl_Cos (tests/n5_d_tests.cpp)
            W32(kData_AxlSinCoefs + 0, bitsOf(2.7557319e-06f));
            W32(kData_AxlSinCoefs + 4, bitsOf(-1.984127e-04f));
            W32(kData_AxlSinCoefs + 8, bitsOf(8.3333333e-03f));
            W32(kData_AxlSinCoefs + 12, bitsOf(-1.6666667e-01f));
        }
        void resetTrig() // a fresh machine state, the memory kept
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
        }
        void beginTrig()
        {
            installArena();
            seedSinCoefs();
            resetTrig();
        }

        void testFan()
        {
            const float radiiSets[][6] = {{1, 2, 3, 4, 5, 6}, {0.5f, -1.5f, 0.0f, 2.25f, 8.0f, -0.125f}};
            for (const auto &radii : radiiSets)
            {
                beginTrig();
                const uint32_t in = 0x00800000u, out = 0x00810000u;
                for (uint32_t k = 0; k < 6; ++k)
                {
                    W32(in + 0xC + 8u * k, 0x3F3F3F3Fu);          // the first word of each pair is not used
                    W32(in + 0xC + 8u * k + 4u, bitsOf(radii[k]));
                }
                for (uint32_t o = 0; o < 0x80; o += 4)
                    W32(out + o, 0x5A5A5A5Au);
                Game_BuildFanVertices_C01292(gptr<void>(in), gptr<float>(out));
                // the centre vertex
                GA2T_CHECK(R32(out) == 0u && R32(out + 4) == 0u && R32(out + 8) == 0x600080FFu);
                // the model: angle i / 6 * 2pi from the listing's constants, Axl_Cos then Axl_Sin per vertex on a fresh machine state
                resetTrig();
                for (int32_t i = 0; i < 7; ++i)
                {
                    const float angle = (static_cast<float>(i) / 6.0f) * fromBits(0x40C90FDAu);
                    const float c = Axl_Cos(angle);
                    const float s = Axl_Sin(angle);
                    const float r = radii[i % 6];
                    const uint32_t v = out + 0xCu + 12u * static_cast<uint32_t>(i);
                    GA2T_CHECK(R32(v) == bitsOf(s * r));
                    GA2T_CHECK(R32(v + 4) == bitsOf((-c) * r));
                    GA2T_CHECK(R32(v + 8) == 0x600080FFu);
                    // the library sine is close to the real one
                    GA2T_CHECK(std::fabs(fromBits(R32(v)) - std::sin(angle) * r) < 2e-3f * (std::fabs(r) + 1.0f));
                    GA2T_CHECK(std::fabs(fromBits(R32(v + 4)) + std::cos(angle) * r) < 2e-3f * (std::fabs(r) + 1.0f));
                }
                // nothing beyond the last vertex (out + 0xc + 7 * 12 = out + 0x60)
                GA2T_CHECK(R32(out + 0x60) == 0x5A5A5A5Au);
                // vertex 6 uses radius 0 again (index i % 6) at the angle 2pi: its x is about 0, its y is -r0
                GA2T_CHECK(std::fabs(fromBits(R32(out + 0xC + 72)) - 0.0f) < 2e-3f * (std::fabs(radii[0]) + 1.0f));
            }
        }

        // ------------------------------------------------------------------------------------------------ C03522
        constexpr uint32_t kPool = 0x900000u; // allocator pool, as in tests/w_call_m1_tests.cpp

        // The runtime-backed fixture of tests/w_call_m1_tests.cpp (as in tests/w_t34_small_tests.cpp): a real memory map and scheduler
        // context, and the default heap of the disc reseeded with one free block at kPool + 0x200 by `seed`.
        template <class F>
        int withAllocator(F body)
        {
            const int before = counters().failures;
            auto *oldRam = ::ga2::g_env.rdram;
            auto *oldCtx = ::ga2::g_env.ctx;
            auto *oldArena = ::ga2::g_arena;
            auto *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime rt;
            GA2T_CHECK(rt.memory().initialize());
            if (rt.memory().getRDRAM())
            {
                auto *ram = rt.memory().getRDRAM();
                R5900Context initial{};
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                auto *ctx = rt.eeScheduler().currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.ctx = ctx;
                    ::ga2::g_env.runtime = &rt;
                    ::ga2::g_arena = ram;
                    auto seed = [&]() {
                        ::ga2::abi::setScalarReg(ctx->r[29], 0x1fc0000u);
                        ::ga2::abi::setScalarReg(ctx->r[31], 0x12345678u);
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool;
                        for (uint32_t o = 0; o < 0x70u; o += 4u) ::ga2::store<uint32_t>(h + o, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC], UINT32_MAX);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 4u, 0u);
                        ::ga2::store<uint32_t>(debug[GA2_DISC] + 8u, 0u);
                        ::ga2::store<uint32_t>(h + 0x20u, base + 0x200u);
                        ::ga2::store<uint32_t>(h + 0x24u, 0x1a0u);
                        ::ga2::store<uint32_t>(h + 0x28u, base + 0x210u);
                        ::ga2::store<uint32_t>(h + 0x2cu, 1u);
                        ::ga2::store<uint32_t>(h + 0x3cu, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x40u, 0x190u);
                        ::ga2::store<uint32_t>(h + 0x44u, 0x180u);
                        ::ga2::store<uint32_t>(h + 0x48u, 1u);
                        ::ga2::store<uint32_t>(h + 0x5cu, 0xffffu);
                        ::ga2::store<uint32_t>(h + 0x60u, 0xffffu);
                        ::ga2::store<uint32_t>(base + 0x200u, 0u);
                        ::ga2::store<uint32_t>(base + 0x204u, 0u);
                        ::ga2::store<uint32_t>(base + 0x208u, 3u);
                        ::ga2::store<uint32_t>(base + 0x20cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x210u, 0u);
                        ::ga2::store<uint32_t>(base + 0x214u, 0u);
                        ::ga2::store<uint32_t>(base + 0x218u, 0u);
                        ::ga2::store<uint32_t>(base + 0x21cu, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x390u, 0x180u);
                        ::ga2::store<uint32_t>(base + 0x398u, 1u);
                        ::ga2::store<uint32_t>(base + 0x39cu, 0u);
                    };
                    seed();
                    body(ctx, seed);
                }
            }
            ::ga2::g_env.rdram = oldRam;
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.runtime = oldRuntime;
            return counters().failures - before;
        }

        void testRecordBlock()
        {
            // the generated data addresses against the listings' lui / addiu pairs
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(kData_Heap_C03522 == pair(0x2B, 0x6420) && kData_Name_C03522 == pair(0x2E, 0x4EC0) && kData_File_C03522 == pair(0x2E, 0x4EC8));
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(kData_Heap_C03522 == pair(0x2D, 0x2920) && kData_Name_C03522 == pair(0x30, 0x2590) && kData_File_C03522 == pair(0x30, 0x2598));
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(kData_Heap_C03522 == pair(0x2B, 0x7F20) && kData_Name_C03522 == pair(0x2E, 0x6B60) && kData_File_C03522 == pair(0x2E, 0x6B68));
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(kData_Heap_C03522 == pair(0x2E, 0x9A0) && kData_Name_C03522 == pair(0x31, 0xD08) && kData_File_C03522 == pair(0x31, 0xD10));
#else
            GA2T_CHECK(kData_Heap_C03522 == pair(0x2D, 0x39A0) && kData_Name_C03522 == pair(0x30, 0x39C0) && kData_File_C03522 == pair(0x30, 0x39C8));
#endif
            constexpr uint32_t self = 0x00810000u, src = 0x00820000u;
            withAllocator([&](R5900Context *, auto &&seed) {
                for (uint32_t n : {0u, 1u, 2u, 3u})
                {
                    seed();
                    for (uint32_t off = 0; off < 0x100; off += 4)
                        ::ga2::store<uint32_t>(self + off, 0x5A5A5A5Au);
                    ::ga2::store<uint32_t>(self + 0xC0, n);
                    ::ga2::store<uint32_t>(self + 0xD4, 0x40490FDBu);
                    for (uint32_t k = 0; k < 4; ++k)
                        ::ga2::store<uint32_t>(src + 4 * k, 0x11110000u + k);
                    const gptr<void> block = Game_BuildLinkedRecordBlock_C03522(gptr<void>(self), gptr<void>(src));
                    const uint32_t b = block.addr;
                    GA2T_CHECK(b != 0u);
                    if (b == 0u)
                        continue;
                    GA2T_CHECK((b & 0xFu) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(b + 0x10) == self);
                    GA2T_CHECK(::ga2::load<uint32_t>(b + 0x14) == b + 0x40);
                    GA2T_CHECK(::ga2::load<uint32_t>(b + 0x18) == b + 0x40);
                    for (uint32_t k = 0; k < 4; ++k)
                        GA2T_CHECK(::ga2::load<uint32_t>(b + 4 * k) == 0x11110000u + k);
                    GA2T_CHECK(::ga2::load<uint32_t>(b + 0x1C) == 0u && ::ga2::load<uint32_t>(b + 0x20) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(b + 0x24) == 0x40490FDBu && ::ga2::load<uint32_t>(b + 0x28) == 0u);
                    // the elements of 0x40 bytes: the first n - 1 point at their successor, the last (index n - 1, or 0) ends the chain
                    const uint32_t last = n >= 1 ? n - 1 : 0;
                    for (uint32_t e = 0; e < last; ++e)
                    {
                        GA2T_CHECK(::ga2::load<uint32_t>(b + 0x40 + 0x40 * e) == b + 0x40 + 0x40 * (e + 1));
                        GA2T_CHECK(::ga2::load<uint32_t>(b + 0x40 + 0x40 * e + 0xC) == 0u);
                    }
                    GA2T_CHECK(::ga2::load<uint32_t>(b + 0x40 + 0x40 * last) == 0u);
                    GA2T_CHECK(::ga2::load<uint32_t>(b + 0x40 + 0x40 * last + 0xC) == 0u);
                    // self itself is untouched
                    GA2T_CHECK(::ga2::load<uint32_t>(self + 0xC0) == n && ::ga2::load<uint32_t>(self + 0xD4) == 0x40490FDBu);
                    GA2T_CHECK(::ga2::load<uint32_t>(self + 0x10) == 0x5A5A5A5Au);
                }
            });
        }
    } // namespace

    int runW48bTests()
    {
        const int before = counters().failures;
        testReplaceFromList();
        testIdxLoaders();
        testFan();
        testRecordBlock();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW48bTests);
} // namespace tests
GA2_END_DISC_NS
