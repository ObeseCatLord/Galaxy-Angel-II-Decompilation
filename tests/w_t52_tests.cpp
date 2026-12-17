// Art-free tests of the wave t52 natives (compiled once per disc). Each function runs from a prepared synthetic state and is compared
// with a model written from its instruction listing. The documented effects of the callees: Cg_SetBit30 sets or clears bit 30 of the
// word +0x10 of an object; Cg_SetVisible clears bit 29 of it (flag 0, kind 0); Common_SeekStream clears +0x10 of the structure the
// pointer cell names and sets +8 to its word +4 plus the offset; the selection link setters store the flag and the link word of
// the slot (+0x33c / +0x340, +0x35c / +0x360 on eigou-1); Game_SetWordIndexed71C, Game_SetPostEffectMapAttribute and ShortC3 store
// a one in the game words named below. Per-disc offsets are those of the dossier listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t52.h"
#include "ga2/ee.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kRegion = 0x00800000u;
        constexpr uint32_t kRegionSize = 0x00100000u;
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kGame = 0x00810000u;
        constexpr uint32_t kObjs = 0x00840000u; // objects, 0x2000 apart
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        void WF(uint32_t a, float f) { W32(a, fb(f)); }
        uint32_t obj(uint32_t k) { return kObjs + 0x2000u * k; }

        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
        }
        // Runs `model` on the prepared state, restores it and runs `run`; true when both leave the same bytes.
        bool sameAsModel(const std::function<void()> &model, const std::function<void()> &run, int *changed = nullptr)
        {
            const auto before = snap();
            model();
            const auto expected = snap();
            restore(before);
            run();
            const auto got = snap();
            if (changed)
            {
                *changed = 0;
                for (size_t i = 0; i < before.size(); ++i)
                    *changed += before[i] != expected[i];
            }
            return got == expected;
        }
        void bit30(uint32_t o, bool on)
        {
            if (o != 0)
                W32(o + 0x10, on ? (R32(o + 0x10) | 0x40000000u) : (R32(o + 0x10) & 0xBFFFFFFFu));
        }

        // The stream the seekers move: the cell `self` names the structure ST (word +4 base, +8 block, +0x10 position); the block
        // holds the two index bytes at +2 / +3 and the first table word at +4.
        constexpr uint32_t kCell = 0x00800200u;
        constexpr uint32_t kStream = 0x00800300u;
        constexpr uint32_t kBlock = 0x00800400u;
        void setupStream(int8_t first, int8_t second, uint32_t tableWord)
        {
            W32(kCell, kStream);
            W32(kStream + 4, 0x1000u);
            W32(kStream + 8, kBlock);
            W32(kStream + 0x10, 0x55u);
            W8(kBlock + 2, static_cast<uint8_t>(first));
            W8(kBlock + 3, static_cast<uint8_t>(second));
            W32(kBlock + 4, tableWord);
        }
        void seekModel(uint32_t tableWord)
        {
            W32(kStream + 0x10, 0u);
            W32(kStream + 8, R32(kStream + 4) + tableWord);
        }
        // R5900 signed divide (the program's quotient for a zero divisor: -1, or 1 for a negative dividend)
        int32_t quotientOf(int32_t numerator, int32_t divisor)
        {
            const int32_t dividend = static_cast<int32_t>(100u * static_cast<uint32_t>(numerator));
            if (divisor == 0)
                return dividend < 0 ? 1 : -1;
            return static_cast<int32_t>(static_cast<int64_t>(dividend) / divisor);
        }

        // ------------------------------------------------------------------------------------------------ C03635
        void testText()
        {
            begin();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kText = 0xD7u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kText = 0xFFu;
#else
            constexpr uint32_t kText = 0xD3u;
#endif
            const char *texts[] = {"", "abc", "a\nbc", "a\nb\nc", "a\nb\nc\nd"};
            const int32_t lines[] = {1, 1, 2, 3, 4};
            for (size_t k = 0; k < 5; ++k)
            {
                std::memset(mem(kRegion), 0, 0x1000);
                std::memcpy(mem(kSelf + kText), texts[k], std::strlen(texts[k]) + 1);
                GA2T_CHECK(Game_CountOwnTextLines_C03635(gptr<void>(kSelf)) == lines[k]);
            }
        }

        // ------------------------------------------------------------------------------------------------ C04159
        void testSlotPage()
        {
            begin();
            const int64_t counts[] = {0, 5, 9, 10, 11, 123456789, -1, -20, static_cast<int64_t>(0x100000003ll),
                                      static_cast<int64_t>(0xffffffff00000002ull), static_cast<int64_t>(0x8000000000000000ull)};
            for (const int64_t count : counts)
                for (const int32_t value : {3, 12, -7})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    for (uint32_t off : {0xB4u, 0xB8u, 0xBCu, 0xC4u, 0xC8u})
                        W32(kSelf + off, 0x99999999u);
                    const uint32_t flag = count < 10 ? 0u : 1u;
                    // C04153 sets bit 30 of the object word +0x68 of record `flag` (flag: +0xb8 >= 10); C04152 clears bit 29 of the object +0x4c
                    const uint32_t record = kSelf + 4u + 28u * flag;
                    W32(record + 0x68, obj(0));
                    W32(obj(0) + 0x10, 0x40000000u);
                    W32(kSelf + 0x4C, obj(1));
                    W32(obj(1) + 0x10, 0x20000000u);
                    Game_SetSlotPage_C04159(gptr<void>(kSelf), value, count);
                    GA2T_CHECK(R32(kSelf + 0xBC) == flag);
                    GA2T_CHECK(R32(kSelf + 0xB8) == static_cast<uint32_t>(value));
                    GA2T_CHECK(R32(kSelf + 0xB4) == static_cast<uint32_t>(count));
                    GA2T_CHECK(R32(kSelf + 0xC8) == 0u && R32(kSelf + 0xC4) == 0u);
                    GA2T_CHECK(R32(obj(0) + 0x10) == (value >= 10 ? 0x40000000u : 0u));
                    GA2T_CHECK(R32(obj(1) + 0x10) == 0u);
                }
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------ C06840
        void testStateRanges()
        {
            begin();
            std::vector<int32_t> states;
            for (int32_t s = -3; s < 100; ++s)
                states.push_back(s);
            for (const int32_t s : {0x7fffffff, static_cast<int32_t>(0x80000000), 0x10000001, -0x10000000, 0x168, 1000, -1000})
                states.push_back(s);
            for (const int32_t s : states)
            {
                W32(kSelf + 0x168, static_cast<uint32_t>(s));
                const bool expected = (s >= 1 && s <= 5) || (s >= 0x33 && s <= 0x38);
                GA2T_CHECK(Game_IsStateInPrimaryRanges_C06840(gptr<void>(kSelf)) == (expected ? 1 : 0));
            }
        }

        // ------------------------------------------------------------------------------------------------ C06728
        void testPairBits()
        {
            begin();
            const uint32_t tables[][4] = {{0, 1, 2, 3}, {3, 2, 1, 0}, {1, 1, 2, 1}, {4, 5, 5, 4}};
            for (const auto &t : tables)
                for (int32_t sel : {0, 1, 2, -1, 5})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    for (uint32_t k = 0; k < 4; ++k)
                        W32(kData_Tbl_C06728 + 4 * k, t[k]);
                    for (uint32_t k = 0; k < 8; ++k)
                    {
                        W32(kSelf + 0x28 + 4 * k, obj(k));
                        W32(obj(k) + 0x10, (k & 1u) ? 0x40000011u + k : 0x00000011u + k);
                    }
                    W32(kSelf + 0x20, 0x1234u);
                    W32(kSelf + 0x3C, static_cast<uint32_t>(sel));
                    const bool same = sameAsModel(
                        [&] {
                            for (int32_t i = 0; i < 2; ++i)
                            {
                                const uint32_t a = R32(kSelf + 0x28 + 4 * t[2 * i]), b = R32(kSelf + 0x28 + 4 * t[2 * i + 1]);
                                if (sel == i)
                                {
                                    bit30(b, true);
                                    bit30(a, false);
                                }
                                else
                                {
                                    bit30(a, true);
                                    bit30(b, false);
                                }
                            }
                        },
                        [&] { Game_SetPairBits_C06728(gptr<void>(kSelf)); });
                    GA2T_CHECK(same);
                }
        }

        // ------------------------------------------------------------------------------------------------ C07136
        void testSelector()
        {
            begin();
            constexpr uint32_t kTable = GA2_DISC_IS(MUGEN_2) ? 0x2E5968u : 0x2E3CC8u;
            const uint32_t selectors[4] = {6, 4, 5, 7}; // the words of the entries 0x22..0x25 (a distinct case each)
            const uint32_t others[4] = {9, 0, 8, static_cast<uint32_t>(-3)};
            const int8_t idxs[] = {0, 1, 5, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x7f, -1, -128};
            for (int variant = 0; variant < 2; ++variant)
                for (const int8_t idx : idxs)
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    // the object the index byte is read from: cell -> stream -> block (word +8) -> byte at +2
                    W32(kCell, kStream);
                    W32(kStream + 8, kBlock);
                    W8(kBlock + 2, static_cast<uint8_t>(idx));
                    W32(kData_GamePtr_C01656, kGame);
                    for (uint32_t k = 0; k < 4; ++k)
                        W32(kTable + 4 * (0x22 + k), variant == 0 ? selectors[k] : others[k]);
                    W32(kData_DeviceControllerFlagWords, 0u);
                    const bool same = sameAsModel(
                        [&] {
                            const auto setWord = [&](uint32_t off) { W32(kGame + off, 1u); };
                            if (idx < 0x22)
                                setWord(0x71C + (static_cast<uint32_t>(static_cast<int32_t>(idx)) << 2));
                            else if (idx < 0x26)
                            {
                                const uint32_t sel = R32(kTable + 4u * static_cast<uint32_t>(idx));
                                // Game_SetPostEffectMapAttribute: 6 -> 0x7b4, 7 -> 0x7b8, 4 -> 0x7bc, 5 -> 0x7c0
                                if (sel == 6)
                                    setWord(0x7b4);
                                else if (sel == 7)
                                    setWord(0x7b8);
                                else if (sel == 4)
                                    setWord(0x7bc);
                                else if (sel == 5)
                                    setWord(0x7c0);
                            }
                            else if (idx == 0x26)
                            {
                                setWord(0x7a4); // ShortC3 index 6
                                setWord(0x7a8); // index 7
                            }
                            else if (idx == 0x27)
                            {
                                setWord(0x7ac); // index 4
                                setWord(0x7b0); // index 5
                            }
                            W32(kData_DeviceControllerFlagWords, 1u);
                        },
                        [&] { GA2T_CHECK(Game_ApplySelector_C07136(gptr<void>(kCell)) == 0); });
                    GA2T_CHECK(same);
                    GA2T_CHECK(R32(kData_DeviceControllerFlagWords) == 1u);
                }
        }
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        // ------------------------------------------------------------------------------------------------ C01136
        void testSpan()
        {
            begin();
            const uint32_t table = 0x00820000u;
            const float base = 10.0f;
            // word k of the table names the object k whose halfword +0x56 is the width 7 * (k + 1) (65535 for k = 9)
            const auto setup = [&](uint32_t w0xc, uint32_t w0x10, uint32_t w0, uint32_t w0x18) {
                std::memset(mem(kRegion), 0, kRegionSize);
                W32(kData_TblPtr_C01136, table);
                for (uint32_t k = 0; k < 10; ++k)
                {
                    W32(table + 4 * k, obj(k));
                    W16(obj(k) + 0x56, k == 9 ? 0xFFFFu : static_cast<uint16_t>(7u * (k + 1)));
                }
                W32(kSelf + 0xC, w0xc);
                W32(kSelf + 0x10, w0x10);
                W32(kSelf + 0, w0);
                W32(kSelf + 0x18, w0x18);
                WF(kSelf + 0x6C, base);
            };
            struct Form
            {
                uint32_t w0xc, w0x10, w0, w0x18;
                uint32_t entry;
            };
            const Form forms[] = {{0, 0, 0, 0, 1}, {0, 0, 5, 0, 3}, {1, 0, 0, 0, 8}, {1, 0, 0, 5, 0}, {0, 1, 0, 0, 8}, {0, 1, 0, 2, 0},
                                  {2, 0, 7, 0, 2},  {0, 3, 7, 9, 2},  {0xFFFFFFFFu, 0, 0, 0, 8}, {0, 0, 0xFFFFFFFFu, 0, 3}};
            for (const Form &f : forms)
            {
                const float width = static_cast<float>(7u * (f.entry + 1u));
                const float end = base + width;
                const float aValues[] = {end - 1.0f, end, end + 1.0f, end - 0.5f, 0.0f, 100000.0f};
                const float bValues[] = {base + 1.0f, base, base - 1.0f, base + 0.25f, 1000000.0f, -5.0f};
                for (const float a : aValues)
                    for (const float b : bValues)
                    {
                        setup(f.w0xc, f.w0x10, f.w0, f.w0x18);
                        const int32_t expected = (a < end && base < b) ? 1 : 0;
                        GA2T_CHECK(Game_IsSpanInRange_C01136(gptr<void>(kSelf), a, b) == expected);
                    }
            }
            // entry 9 has the width 65535 (the largest halfword): 10 + 65535 is exact in single precision
            setup(0, 0, 0, 0);
            W32(table + 4, obj(9));
            GA2T_CHECK(Game_IsSpanInRange_C01136(gptr<void>(kSelf), 65544.0f, 11.0f) == 1);
            GA2T_CHECK(Game_IsSpanInRange_C01136(gptr<void>(kSelf), 65545.0f, 11.0f) == 0);
            GA2T_CHECK(Game_IsSpanInRange_C01136(gptr<void>(kSelf), 65546.0f, 11.0f) == 0);
            // the float words are read as stored: a negative base
            WF(kSelf + 0x6C, -3.5f);
            GA2T_CHECK(Game_IsSpanInRange_C01136(gptr<void>(kSelf), 65531.0f, -3.0f) == 1);
            GA2T_CHECK(Game_IsSpanInRange_C01136(gptr<void>(kSelf), 65531.5f, -3.0f) == 0);
            GA2T_CHECK(Game_IsSpanInRange_C01136(gptr<void>(kSelf), 65531.0f, -3.5f) == 0);
        }

        // ------------------------------------------------------------------------------------------------ C01656
        void testLinkSlots()
        {
            begin();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kAlive = 0x3EC, kHealth = 0x208, kBusy = 0x398, kLinked = 0x21C, kFlagWord = 0x35C, kLinkWord = 0x360;
            constexpr uint32_t kLast = 13;
#else
            constexpr uint32_t kAlive = 0x3BC, kHealth = 0x204, kBusy = 0x378, kLinked = 0x210, kFlagWord = 0x33C, kLinkWord = 0x340;
            constexpr uint32_t kLast = 7;
#endif
            // defects of slot i: bit 0 no slot, 1 not alive, 2 no health, 3 word +0x174, 4 busy, 5 not linked
            const auto defectsOf = [](uint32_t i, uint32_t round) { return (i * 5u + round * 3u) % 11u < 4u ? (1u << ((i + round) % 6u)) : 0u; };
            const int32_t flags[] = {1, 2, 3, 0, -1, 5};
            const int64_t targetKinds[] = {0, 1, 2}; // 0: no slot, 1: slot 3 itself, 2: slot 3 with garbage in the upper half
            uint32_t slotsCalled = 0;
            for (const int32_t flag : flags)
                for (const int64_t kind : targetKinds)
                    for (uint32_t round = 0; round < 3; ++round)
                    {
                        std::memset(mem(kRegion), 0, kRegionSize);
                        W32(kData_GamePtr_C01656, kGame);
                        const auto slotAddr = [](uint32_t i) { return obj(i); };
                        for (uint32_t i = 1; i <= kLast + 1; ++i)
                        {
                            const uint32_t d = defectsOf(i, round);
                            W32(kGame + 0x178 + 4 * i, (d & 1u) ? 0u : slotAddr(i));
                            W32(slotAddr(i) + kAlive, (d & 2u) ? 0u : 1u);
                            W32(slotAddr(i) + kHealth, (d & 4u) ? 0u : 9u);
                            W32(slotAddr(i) + 0x174, (d & 8u) ? 2u : 0u);
                            W32(slotAddr(i) + kBusy, (d & 16u) ? 1u : 0u);
                            W32(slotAddr(i) + kLinked, (d & 32u) ? 0xFFFFFFFFu : 4u);
                            W32(slotAddr(i) + kFlagWord, 0x7777u);
                            W32(slotAddr(i) + kLinkWord, 0x8888u);
                        }
                        // the slot behind index kLast + 1 is never visited; slot 1 may be the target
                        const int64_t target = kind == 0 ? 0x00AB0000 : kind == 1 ? static_cast<int64_t>(slotAddr(3))
                                                                                  : static_cast<int64_t>(0x0000000100000000ull | slotAddr(3));
                        Game_LinkSlotsToTarget_C01656(gptr<void>(0x13572468u), flag, target);
                        for (uint32_t i = 1; i <= kLast + 1; ++i)
                        {
                            const uint32_t d = defectsOf(i, round);
                            bool eligible = i <= kLast && !(d & 31u & ~32u);
                            if (flag == 3)
                                eligible = eligible && static_cast<int64_t>(slotAddr(i)) != target;
                            else if (flag == 2)
                                eligible = eligible && !(d & 32u);
                            if (d & 1u)
                                eligible = false;
                            const bool called = R32(slotAddr(i) + kFlagWord) == static_cast<uint32_t>(flag) && R32(slotAddr(i) + kFlagWord) != 0x7777u;
                            GA2T_CHECK(called == eligible);
                            GA2T_CHECK(R32(slotAddr(i) + kLinkWord) == (eligible ? static_cast<uint32_t>(target) : 0x8888u));
                            slotsCalled += eligible ? 1u : 0u;
                        }
                    }
            GA2T_CHECK(slotsCalled > 100);
        }
#endif

#if GA2_DISC_IS(EIGOU_1)
        // ------------------------------------------------------------------------------------------------ C02817, C02820
        void testStreamSeekers()
        {
            begin();
            const int32_t numerators[] = {3, 50, 0x20000000, -3, 77};
            const int32_t divisors[] = {4, 100, -1, 0, -5};
            const uint32_t tableWord = 0x24u;
            const auto small = [&](const std::function<void()> &model, const std::function<void()> &run) {
                std::vector<uint8_t> before(mem(kRegion), mem(kRegion) + 0x1000);
                model();
                const std::vector<uint8_t> expected(mem(kRegion), mem(kRegion) + 0x1000);
                std::memcpy(mem(kRegion), before.data(), before.size());
                run();
                return std::memcmp(mem(kRegion), expected.data(), expected.size()) == 0;
            };
            int seeks = 0, skips = 0;
            for (int which = 0; which < 2; ++which)
                for (const int8_t firstByte : {2, 0, -1, -77})
                    for (const int32_t gameIndex : {5, 0, -3})
                    {
                        if (firstByte >= 0 && gameIndex != 5)
                            continue;
                        for (const int32_t numerator : numerators)
                            for (const int32_t divisor : divisors)
                            {
                                const int32_t q = quotientOf(numerator, divisor);
                                const int32_t q8 = which == 0 ? q : static_cast<int32_t>(static_cast<int8_t>(q));
                                int32_t limits[] = {-128, -1, 0, 1, 127, q8 - 1, q8, q8 + 1};
                                for (int32_t limit : limits)
                                {
                                    if (limit < -128 || limit > 127)
                                        continue;
                                    // variants: 0 all fine, 1 not alive, 2 no health, 3 no slot
                                    for (int variant = 0; variant < 4; ++variant)
                                    {
                                        std::memset(mem(kRegion), 0, 0x1000);
                                        std::memset(mem(kGame), 0, 0x1000);
                                        std::memset(mem(obj(7)), 0, 0x1000);
                                        setupStream(firstByte, static_cast<int8_t>(limit), tableWord);
                                        W32(kData_GamePtr_C01656, kGame);
                                        const int32_t slotIndex = firstByte < 0 ? gameIndex : firstByte;
                                        W32(kGame + (which == 0 ? 0x5FCu : 0x5F4u), static_cast<uint32_t>(gameIndex));
                                        const bool idxOk = firstByte >= 0 || gameIndex > 0;
                                        const uint32_t slot = obj(7);
                                        if (idxOk && variant != 3)
                                            W32(kGame + 0x178u + 4u * static_cast<uint32_t>(slotIndex), slot);
                                        W32(slot + 0x3EC, variant == 1 ? 0u : 1u);
                                        if (which == 0)
                                        {
                                            W32(slot + 0x208, variant == 2 ? 0u : 5u);
                                            W32(slot + 0x228, static_cast<uint32_t>(numerator));
                                            W32(slot + 0x224, static_cast<uint32_t>(divisor));
                                        }
                                        else
                                        {
                                            // C02820: the numerator is the word +0x208 (it must be positive), the divisor +0x200
                                            W32(slot + 0x208, variant == 2 ? 0u : static_cast<uint32_t>(numerator));
                                            W32(slot + 0x200, static_cast<uint32_t>(divisor));
                                        }
                                        bool seek = idxOk && variant == 0;
                                        if (which == 0)
                                            seek = seek && !(q < limit);
                                        else
                                            seek = seek && numerator > 0 && !(limit < q8);
                                        seeks += seek ? 1 : 0;
                                        skips += seek ? 0 : 1;
                                        const bool same = small(
                                            [&] {
                                                if (seek)
                                                    seekModel(tableWord);
                                            },
                                            [&] {
                                                const int32_t r = which == 0 ? Game_SeekStreamIfSlotPercentReached_C02817(gptr<void>(kCell))
                                                                             : Game_SeekStreamIfSlotPercentBelow_C02820(gptr<void>(kCell));
                                                GA2T_CHECK(r == 0);
                                            });
                                        GA2T_CHECK(same);
                                    }
                                }
                            }
                    }
            GA2T_CHECK(seeks > 100 && skips > 100);
        }
#endif
    } // namespace

    int runWT52Small()
    {
        installArena();
        const int before = counters().failures;
        testText();
        testSlotPage();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testStateRanges();
        testPairBits();
        testSelector();
#endif
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        testSpan();
        testLinkSlots();
#endif
#if GA2_DISC_IS(EIGOU_1)
        testStreamSeekers();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT52Small);
} // namespace tests
GA2_END_DISC_NS
