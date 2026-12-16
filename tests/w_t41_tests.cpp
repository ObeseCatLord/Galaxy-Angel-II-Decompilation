// Art-free tests of the wave t41 natives (compiled once per disc). Every function is run from a prepared state and compared with a
// model written from its instruction listing (the callees' documented effects: Common_ReplaceReference_C00617 stores the value at
// +0x28 of an object whose word +8 is zero and adds one to the word +0x18 of the value, Cg_SetBit30 sets or clears bit 30 of the
// word +0x10, Cg_SetColorBytes stores the colour word at +0x38). Per-disc offsets are those of the dossier listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t41.h"
#include "ga2/ee.h"
#include "ga2/types/CIdxRead.h"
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
        constexpr uint32_t kObjs = 0x00840000u; // objects, 0x100 apart
        constexpr uint32_t kVals = 0x00860000u; // referenced values, 0x100 apart
        constexpr uint32_t kOther = 0x008A0000u;
        constexpr uint32_t kText = 0x00890000u;
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t obj(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t val(uint32_t k) { return kVals + 0x100u * k; }

        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
        }
        // 32 objects (kind 0, no reference held, a marker in the flag word) and 32 referenced values (counter word +0x18).
        void fillObjects()
        {
            for (uint32_t k = 0; k < 32; ++k)
            {
                W32(obj(k) + 0x10, 0x00000010u + k);
                W32(val(k) + 0x18, 5u + k);
            }
        }
        // Runs `model` on the prepared state, restores it and runs `run`; true when both leave the same bytes. `changed` receives
        // the number of bytes the model changed.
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
        // The documented effects of the callees.
        void repl(uint32_t o, uint32_t v)
        {
            if (o == 0 || R32(o + 8) != 0)
                return;
            W32(o + 0x28, v);
            if (v != 0)
                W32(v + 0x18, R32(v + 0x18) + 1u);
        }
        void bit30(uint32_t o, bool on)
        {
            if (o == 0)
                return;
            W32(o + 0x10, on ? (R32(o + 0x10) | 0x40000000u) : (R32(o + 0x10) & 0xBFFFFFFFu));
        }

        // ------------------------------------------------------------------------------------------------ C01528
        void testModeRefs()
        {
            if constexpr (kOnDisc_Game_ReplaceReferencesByMode_C01528)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kMode = 0x258;
#else
                constexpr uint32_t kMode = 0x1F8;
#endif
                begin();
                for (int32_t mode : {0, 1, 2, 3, -1, 0x7FFFFFFF})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    fillObjects();
                    W32(kSelf + 0x48, 0x1234u);
                    W32(kSelf + 0x50, obj(0));
                    W32(kSelf + 0x54, obj(1));
                    W32(kSelf + 0x5C, obj(2));
                    W32(kSelf + 0x60, val(0));
                    W32(kSelf + 0x64, val(1));
                    W32(kSelf + kMode, static_cast<uint32_t>(mode));
                    int changed = 0;
                    const bool same = sameAsModel(
                        [&] {
                            const uint32_t v[3][3] = {{val(1), val(0), val(0)}, {val(0), val(1), val(0)}, {val(0), val(0), val(1)}};
                            if (mode >= 0 && mode <= 2)
                            {
                                repl(obj(0), v[mode][0]);
                                repl(obj(1), v[mode][1]);
                                repl(obj(2), v[mode][2]);
                            }
                        },
                        [&] { Game_ReplaceReferencesByMode_C01528(gptr<void>(kSelf)); }, &changed);
                    GA2T_CHECK(same);
                    GA2T_CHECK((changed > 0) == (mode >= 0 && mode <= 2));
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ C01037, C01042
        void groupCase(uint32_t groups, uint32_t selOff, uint32_t matchOff, uint32_t valueOff, uint32_t tables, uint32_t selector,
                       const std::function<void()> &run)
        {
            static const uint32_t counts[6] = {2, 0, 1, 3, 0, 2};
            static const uint32_t firsts[6] = {0, 3, 1, 2, 5, 4};
            static const uint32_t starts[6] = {6, 8, 8, 9, 12, 12};
            static const uint32_t pairs[12] = {0, 1, 2, 3, 1, 0, 3, 2, 1, 1, 2, 0};
            std::memset(mem(kRegion), 0, kRegionSize);
            fillObjects();
            for (uint32_t g = 0; g < 6; ++g)
            {
                W32(tables + 4 * g, counts[g]);
                W32(tables + 0x18 + 4 * g, firsts[g]);
                W32(tables + 0x30 + 4 * g, starts[g]);
            }
            for (uint32_t i = 0; i < 12; ++i)
                W32(tables + 0x48 + 4 * i, pairs[i]);
            W32(kSelf + 0x20, 0x1111u);
            for (uint32_t k = 0; k < 16; ++k)
                W32(kSelf + 0x28 + 4 * k, obj(k));
            for (uint32_t x = 0; x < 5; ++x)
                W32(kSelf + valueOff + 4 * x, val(x));
            W32(kSelf + selOff, selector);
            for (uint32_t g = 0; g < 6; ++g)
                W32(kSelf + matchOff + 4 * g, g % 2u);
            int changed = 0;
            const bool same = sameAsModel(
                [&] {
                    for (uint32_t g = 0; g < groups; ++g)
                    {
                        for (uint32_t i = 0; i < 3; ++i)
                            bit30(R32(kSelf + 0x28 + 4 * (firsts[g] + i)), R32(kSelf + selOff) == g);
                        for (uint32_t j = 0; j < counts[g]; ++j)
                        {
                            const uint32_t pick = pairs[2 * g + (j != 0 ? 1 : 0)] + (R32(kSelf + matchOff + 4 * g) == j ? 1u : 0u);
                            repl(R32(kSelf + 0x28 + 4 * (starts[g] + j)), R32(kSelf + valueOff + 4 * pick));
                        }
                    }
                },
                run, &changed);
            GA2T_CHECK(same);
            GA2T_CHECK(changed > 4);
        }
        void testGroups()
        {
            begin();
            if constexpr (kOnDisc_Game_UpdateGroupReferences6_C01037)
                for (uint32_t sel : {2u, 4u, 9u})
                    groupCase(6, 0xF8, 0xFC, 0xE0, kData_Words_2f9e80, sel, [&] { Game_UpdateGroupReferences6_C01037(gptr<void>(kSelf)); });
            if constexpr (kOnDisc_Game_UpdateGroupReferences5_C01042)
                for (uint32_t sel : {0u, 3u, 7u})
                    groupCase(5, 0xD4, 0xD8, 0xBC, kData_Words_2f9fc0, sel, [&] { Game_UpdateGroupReferences5_C01042(gptr<void>(kSelf)); });
        }

        // ------------------------------------------------------------------------------------------------ C01109 (eigou-1)
        void testRefsAndColors()
        {
            if constexpr (kOnDisc_Game_UpdateReferencesAndColors_C01109)
            {
                begin();
                for (uint32_t flag : {0u, 5u})
                    for (uint32_t sel : {1u, 3u})
                    {
                        std::memset(mem(kRegion), 0, kRegionSize);
                        fillObjects();
                        W32(kSelf + 4, 0x2222u);
                        W32(kSelf + 0x98, 1u);
                        W32(kSelf + 0x9C, 0u);
                        W32(kSelf + 0x94, sel);
                        W32(kSelf + 0x28, obj(0));
                        W32(kSelf + 0x2C, obj(1));
                        W32(kSelf + 0x30, obj(2));
                        W32(kSelf + 0x40, obj(3));
                        W32(kSelf + 0x44, obj(4));
                        for (uint32_t k = 0; k < 3; ++k)
                            W32(kSelf + 0x1C + 4 * k, obj(8 + k));
                        for (uint32_t k = 0; k < 6; ++k)
                            W32(kSelf + 0x4C + 4 * k, val(k));
                        W32(kSelf + 0x64, val(6));
                        W32(kSelf + 0x68, val(7));
                        W32(kSelf + 0x7C, val(8));
                        W32(kSelf + 0x80, val(9));
                        W32(kSelf + 0xB64, flag);
                        W32(kSelf + 0xB68, obj(12));
                        W32(kSelf + 0xB6C, obj(13));
                        W32(kSelf + 0xB70, val(10));
                        W32(kSelf + 0xB74, val(11));
                        int changed = 0;
                        const bool same = sameAsModel(
                            [&] {
                                for (uint32_t pass = 0; pass < 2; ++pass)
                                {
                                    repl(R32(kSelf + 0x28 + 0x18 * pass), R32(kSelf + 0x64 + 4 * R32(kSelf + 0x98)));
                                    repl(R32(kSelf + 0x2C + 0x18 * pass), R32(kSelf + 0x7C + 4 * R32(kSelf + 0x9C)));
                                }
                                for (uint32_t j = 0; j < 3; ++j)
                                {
                                    const uint32_t hit = R32(kSelf + 0x94) == j ? 1u : 0u;
                                    repl(R32(kSelf + 0x1C + 4 * j), R32(kSelf + 0x4C + 4 * (2 * j + hit)));
                                    const uint32_t color = ((hit != 0 ? 0xFFu : 0xC0u) << 24) | 0x00FFFFFFu;
                                    const uint32_t o = R32(kSelf + 0x28 + 4 * j);
                                    if (R32(o + 8) <= 2)
                                        W32(o + 0x38, color);
                                }
                                if (R32(kSelf + 0xB64) != 0)
                                {
                                    repl(R32(kSelf + 0xB68), R32(kSelf + 0xB74));
                                    repl(R32(kSelf + 0xB6C), R32(kSelf + 0xB70));
                                }
                                else
                                {
                                    repl(R32(kSelf + 0xB68), R32(kSelf + 0xB70));
                                    repl(R32(kSelf + 0xB6C), R32(kSelf + 0xB74));
                                }
                            },
                            [&] { Game_UpdateReferencesAndColors_C01109(gptr<void>(kSelf)); }, &changed);
                        GA2T_CHECK(same);
                        GA2T_CHECK(changed > 10);
                    }
            }
        }

        // ------------------------------------------------------------------------------------------------ C01279 (eigou-1)
        void testEntryReference()
        {
            if constexpr (kOnDisc_Game_RefreshEntryReference_C01279)
            {
                begin();
                for (uint32_t record : {0u, 0x7777u})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    std::memset(mem(kText), 0, 0x2000);
                    std::memset(mem(kOther), 0, 0x100);
                    fillObjects();
                    W32(kSelf + 0x48, 0x2222u);
                    W32(kSelf + 0x58, obj(0));
                    W32(kSelf + 0x1AC, 0u);
                    W32(kSelf + 0x100, 1u);
                    W32(kSelf + 0x118, 0u);
                    W32(kSelf + 0x130, 3u);
                    W32(kSelf + 0x264, val(0));
                    W32(kSelf + 0x7C, record);
                    W32(kSelf + 0x96C, kText);
                    W32(kSelf + 0x970, kOther);
                    for (uint32_t k = 0; k < 4; ++k)
                        W32(kSelf + 0xA0 + 4 * k, 0xC0DE0000u + k);
                    int changed = 0;
                    const bool same = sameAsModel(
                        [&] {
                            repl(obj(0), val(0));
                            Game_SetupAxisScalesFromTables(gptr<void>(kSelf), 0);
                            if (record != 0)
                            {
                                W32(kOther + 4, record);
                                for (uint32_t k = 0; k < 4; ++k)
                                    W32(kOther + 0x20 + 4 * k, 0xC0DE0000u + k);
                            }
                        },
                        [&] { Game_RefreshEntryReference_C01279(gptr<void>(kSelf)); }, &changed);
                    GA2T_CHECK(same);
                    GA2T_CHECK(changed > 0);
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ C01948, C06850, C02131, C03530
        void testSmall()
        {
            begin();
            const uint32_t stackWord = kSp - 0x30u + 0xCu; // the word of the frame the original copies along
            if constexpr (kOnDisc_Game_CommonWeaponVectorPush_C01948)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kVec = 0x3D8;
#else
                constexpr uint32_t kVec = 0x3A8;
#endif
                // room left: the record goes to the finish, the finish moves by 0x18
                std::memset(mem(kRegion), 0, kRegionSize);
                W32(stackWord, 0xA5A5A5A5u);
                W32(kSelf + kVec + 8, kOther);
                W32(kSelf + kVec + 0xC, kOther + 0x100);
                Game_CommonWeaponVectorPush_C01948(gptr<void>(kSelf), 0x11223344u, 0x55667788u);
                GA2T_CHECK(R32(kSelf + kVec + 8) == kOther + 0x18);
                GA2T_CHECK(R32(kOther) == 0x11223344u && R32(kOther + 4) == 0 && R32(kOther + 8) == 0x55667788u);
                GA2T_CHECK(R32(kOther + 0xC) == 0xA5A5A5A5u && R32(kOther + 0x10) == 0 && R32(kOther + 0x14) == 0);
                GA2T_CHECK(R32(kOther + 0x18) == 0);
                // a null finish is not written to, the word becomes 0x18
                W32(kSelf + kVec + 8, 0u);
                Game_CommonWeaponVectorPush_C01948(gptr<void>(kSelf), 1u, 2u);
                GA2T_CHECK(R32(kSelf + kVec + 8) == 0x18u && R32(kOther + 0x18) == 0);
                // UNVERIFIED: the full vector (finish == capacity end) calls Game_CommonWeaponVectorInsert_C06440 and needs a heap
            }
            if constexpr (kOnDisc_Game_CommonWeaponVectorPush_C06850)
            {
                std::memset(mem(kRegion), 0, kRegionSize);
                W32(stackWord, 0x5A5A5A5Au);
                W32(kSelf + 0x354 + 8, kOther);
                W32(kSelf + 0x354 + 0xC, kOther + 0x100);
                Game_CommonWeaponVectorPush_C06850(gptr<void>(kSelf), 0x01020304u, 0x0A0B0C0Du);
                GA2T_CHECK(R32(kSelf + 0x354 + 8) == kOther + 0x14);
                GA2T_CHECK(R32(kOther) == 0x01020304u && R32(kOther + 4) == 0 && R32(kOther + 8) == 0x0A0B0C0Du);
                GA2T_CHECK(R32(kOther + 0xC) == 0x5A5A5A5Au && R32(kOther + 0x10) == 0 && R32(kOther + 0x14) == 0);
                W32(kSelf + 0x354 + 8, 0u);
                Game_CommonWeaponVectorPush_C06850(gptr<void>(kSelf), 1u, 2u);
                GA2T_CHECK(R32(kSelf + 0x354 + 8) == 0x14u);
            }
            if constexpr (kOnDisc_Game_ResetLargeObjectAndClear_C02131)
            {
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t kVector = 0xC60, kWord = 0xB54;
#else
                constexpr uint32_t kVector = 0xB60, kWord = 0xA54;
#endif
                std::memset(mem(kRegion), 0, kRegionSize);
                for (uint32_t k = 0; k < 4; ++k)
                    W32(kSelf + kVector + 4 * k, 0x12345670u + k);
                W32(kSelf + kWord, 0x9999u);
                int changed = 0;
                const bool same = sameAsModel(
                    [&] {
                        Game_ResetLargeObject_C01917(gptr<void>(kSelf));
                        W32(kSelf + kVector, 0u);
                        W32(kSelf + kVector + 4, 0u);
                        W32(kSelf + kVector + 8, 0u);
                        W32(kSelf + kVector + 12, 0x3F800000u); // vf0 = (0, 0, 0, 1)
                        W32(kSelf + kWord, 0u);
                    },
                    [&] { Game_ResetLargeObjectAndClear_C02131(gptr<void>(kSelf)); }, &changed);
                GA2T_CHECK(same);
                GA2T_CHECK(R32(kSelf + kVector + 12) == 0x3F800000u && R32(kSelf + kWord) == 0u);
            }
            if constexpr (kOnDisc_Game_ReleasePoolNodeAtAC_C03530)
            {
                const uint32_t pool = ((GA2_DISC) == 0 ? 0x2b6490u : (GA2_DISC) == 1 ? 0x2d2990u : (GA2_DISC) == 2 ? 0x2b7f90u : (GA2_DISC) == 3 ? 0x2e0a10u : 0x2d3a10u);
                const uint32_t tag = ((GA2_DISC) == 0 ? 0x10b888u : (GA2_DISC) == 2 ? 0x10b908u : 0x10b8f0u);
                const uint32_t n0 = 0xc02000u, n1 = 0xc02100u, node = 0xc03000u;
                W32(pool + 8, n0);
                W32(n0 + 0x10, n1);
                W32(pool + 0xc, 0x5555u);
                W32(pool + 0x10, 1u);
                W32(pool + 0x14, 1u);
                W32(kSelf + 0xAC, 0u);
                Game_ReleasePoolNodeAtAC_C03530(gptr<void>(kSelf));
                GA2T_CHECK(R32(pool + 8) == n0 && R32(pool + 0x10) == 1u && R32(kSelf + 0xAC) == 0u);
                W32(kSelf + 0xAC, node);
                Game_ReleasePoolNodeAtAC_C03530(gptr<void>(kSelf));
                GA2T_CHECK(R32(kSelf + 0xAC) == 0u);
                GA2T_CHECK(R32(n0 + 4) == tag && R32(n0 + 8) == node && R32(n0 + 0xC) == 2u);
                GA2T_CHECK(R32(pool + 8) == n1 && R32(pool + 0xC) == n0 && R32(pool + 0x10) == 2u);
            }
            if constexpr (kOnDisc_Game_DestroyRecordVector_C03887)
            {
                // empty list object (word +0x1640 zero): only the walk and the releases of C00024 / C00060 are left; null buffer
                // and bit 0 clear leave the object untouched
                for (uint32_t flags : {0u, 2u, 0xFFFFFFFEu})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    W32(kSelf + 0x1614, 0u);
                    W32(kSelf + 0x1618, 0x180u);
                    const auto before = snap();
                    Game_DestroyRecordVector_C03887(gptr<void>(kSelf), flags);
                    GA2T_CHECK(snap() == before);
                }
                // UNVERIFIED: a non-null buffer (C00024) and bit 0 (C00060) need the heap
            }
            if constexpr (kOnDisc_Game_DestroyNestedVector_C04191)
            {
                // no records and no buffer: nothing is released (bit 0 clear)
                for (uint32_t flags : {0u, 2u, 0xFFFFFFFEu})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    const auto before = snap();
                    Game_DestroyNestedVector_C04191(gptr<void>(kSelf), flags);
                    GA2T_CHECK(snap() == before);
                }
                // UNVERIFIED: records with inner buffers, the outer buffer (C00024) and bit 0 (C00060) need the heap
            }
        }

        // ------------------------------------------------------------------------------------------------ C03210, C06762
        void testIdx()
        {
            begin();
            if constexpr (kOnDisc_Game_LoadIdPairsFromIdx_C03210)
            {
                // a reader without a selected section has no keys: a longer vector is cut to nothing, an empty one goes to the filler
                for (uint32_t pairs : {3u, 0u})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    W32(kSelf + 4, kOther);
                    W32(kSelf + 8, kOther + 8 * pairs);
                    for (uint32_t i = 0; i < 6; ++i)
                        W32(kOther + 4 * i, 0x70000000u + i);
                    int changed = 0;
                    const bool same = sameAsModel(
                        [&] {
                            if (pairs != 0)
                                W32(kSelf + 8, kOther);
                            else
                                Game_Id2IdVecFillInsert_C06521(gptr<void>(kSelf), gptr<void>(kOther), 0, gptr<const void>(kText));
                        },
                        [&] { GA2T_CHECK(Game_LoadIdPairsFromIdx_C03210(gptr<void>(kSelf), gptr<::ga2::types::CIdxRead>(kText)) == 1); },
                        &changed);
                    GA2T_CHECK(same);
                }
                // UNVERIFIED: a reader with keys (the EnumEntryInt loop and the growing path) needs a built index
            }
            if constexpr (kOnDisc_Game_RefreshSlotDisplay_C06762)
            {
                std::memset(mem(kRegion), 0, kRegionSize);
                fillObjects();
                const uint32_t idx = 1, n = 3, m = 2, p = 1, entry = n - 1;
                const uint32_t o = 0x00880000u; // the display object (word +0xe34)
                std::memset(mem(o), 0x77, 0x200);
                W32(kSelf + 0x174, idx);
                W32(kSelf + 0xE0 + 4 * idx, n);
                W32(kSelf + 0xF8 + 4 * idx, m);
                W32(kSelf + 0x110 + 4 * idx, p);
                W32(kSelf + 0x48, 0x3333u);
                W32(kSelf + 0x58, obj(0));
                W32(kSelf + 0x2B0 + 4 * (2 * entry + m), val(0));
                W32(kSelf + 0xE34, o);
                W32(kSelf + 0xE38, kOther);
                W32(kSelf + 0x64 + 4 * entry, 0x4444u);
                W32(obj(0) + 8, 0u);
                const uint32_t source1 = kSelf + 144 * m + 256 * entry + 0x460 + 24 * p + 32 * entry;
                const uint32_t source2 = kSelf + 144 * m + 32 * entry + 0x490 + 256 * entry;
                static const int32_t a[6] = {5, -3, 100000, 0, 0x01000003, -0x7FFFFFFF};
                static const int32_t b[6] = {-1, 7, 0x7FFFFFFF, 12345, -65536, 2};
                for (uint32_t k = 0; k < 6; ++k)
                {
                    W32(source1 + 4 * k, static_cast<uint32_t>(a[k]));
                    W32(source2 + 4 * k, static_cast<uint32_t>(b[k]));
                }
                for (uint32_t k = 0; k < 12; ++k)
                    W32(o + 0xC + 4 * k, 0xE0000000u + k);
                for (uint32_t k = 0; k < 4; ++k)
                    W32(kSelf + 0x80 + 0x10 * entry + 4 * k, 0xAB000000u + k);
                int changed = 0;
                const bool same = sameAsModel(
                    [&] {
                        repl(obj(0), val(0));
                        for (uint32_t k = 0; k < 6; ++k)
                        {
                            const uint32_t cell = o + 0xC + 8 * k;
                            W32(cell + 0x60, R32(cell));
                            W32(cell + 0x64, R32(cell + 4));
                            const float fb = static_cast<float>(b[k]) * 8.0f;
                            const float fa = static_cast<float>(a[k]) * 8.0f;
                            uint32_t bb, ba;
                            std::memcpy(&bb, &fb, 4);
                            std::memcpy(&ba, &fa, 4);
                            W32(cell + 0x30, bb);
                            W32(cell + 0x34, ba);
                        }
                        W32(o + 0x9C, 0u);
                        W32(kOther + 4, 0x4444u);
                        for (uint32_t k = 0; k < 4; ++k)
                            W32(kOther + 0x20 + 4 * k, 0xAB000000u + k);
                    },
                    [&] { Game_RefreshSlotDisplay_C06762(gptr<void>(kSelf)); }, &changed);
                GA2T_CHECK(same);
                GA2T_CHECK(changed > 60);
                // known bit patterns: float(0x01000003) * 8 = 134217760.0, float(-3) * 8 = -24.0
                GA2T_CHECK(R32(o + 0xC + 8 * 1 + 0x34) == 0xC1C00000u);
                GA2T_CHECK(R32(o + 0xC + 8 * 4 + 0x34) == 0x4D000002u);
            }
        }

        // ------------------------------------------------------------------------------------------------ C03999, C03894
        void testList()
        {
            begin();
            if constexpr (kOnDisc_Game_FindListNodeAtPosition_C03999)
            {
                // an empty list (Game_GetWord18 of the list at +4 is zero) and a target not below the total end the search early
                std::memset(mem(kRegion), 0, kRegionSize);
                W32(kSelf + 4, kOther);
                W32(kSelf + 0x10, 2u);
                W32(kOther + 0x18, 0u);
                GA2T_CHECK(Game_FindListNodeAtPosition_C03999(gptr<void>(kSelf), 0, gptr<int32_t>(kText), gptr<int32_t>(kText + 4)).addr == 0u);
                W32(kOther + 0x18, 5u); // total = 2 + 5 - 1 = 6
                W32(kText, 0x1234u);
                GA2T_CHECK(Game_FindListNodeAtPosition_C03999(gptr<void>(kSelf), 6, gptr<int32_t>(kText), gptr<int32_t>(kText + 4)).addr == 0u);
                GA2T_CHECK(Game_FindListNodeAtPosition_C03999(gptr<void>(kSelf), 0x100000000ll, gptr<int32_t>(kText), gptr<int32_t>(kText + 4)).addr == 0u);
                GA2T_CHECK(R32(kText) == 0x1234u);
                // UNVERIFIED: the forward and backward node walks (Common_ListNodeAt and the list steps) need a built list
            }
            if constexpr (kOnDisc_Game_UpdateRecordFlags_C03894)
            {
                // four groups of records; key 7 sits in two of them, the source word decides the flag bits
                for (uint32_t srcWord : {0x00000003u, 0x00000008u, 0x00000005u, 0x0000000Fu, 0x00000000u})
                    for (uint64_t source : {static_cast<uint64_t>(kOther), uint64_t{0}, static_cast<uint64_t>(0x100000000ull + kOther)})
                    {
                        std::memset(mem(kRegion), 0, kRegionSize);
                        W32(kOther, srcWord);
                        const uint32_t counts[4] = {3, 0, 2, 1};
                        for (uint32_t g = 0; g < 4; ++g)
                        {
                            W32(kSelf + 4 * g, counts[g]);
                            for (uint32_t i = 0; i < 16; ++i)
                            {
                                const uint32_t rec = kSelf + 0x10 + 0x580 * g + 0x58 * i;
                                W32(rec, 0xFFFFFFFFu);
                                W32(rec + 4, (i == 1 || (g == 2 && i == 0)) ? 7u : i + 100u);
                                W32(rec + 0x54, 0xDEADu);
                            }
                        }
                        int changed = 0;
                        const bool same = sameAsModel(
                            [&] {
                                for (uint32_t g = 0; g < 4; ++g)
                                    for (uint32_t i = 0; i < counts[g]; ++i)
                                    {
                                        const uint32_t rec = kSelf + 0x10 + 0x580 * g + 0x58 * i;
                                        if (R32(rec + 4) != 7u)
                                            continue;
                                        uint32_t f = R32(rec) & 0xFFFFFFF1u;
                                        W32(rec + 0x54, static_cast<uint32_t>(source));
                                        if (source != 0)
                                        {
                                            if ((srcWord & 3u) == 3u)
                                                f |= 2u;
                                            else if ((srcWord & 8u) != 0)
                                                f |= 4u;
                                            if ((srcWord & 5u) == 5u)
                                                f |= 8u;
                                        }
                                        W32(rec, f);
                                    }
                            },
                            [&] { Game_UpdateRecordFlags_C03894(gptr<void>(kSelf), 7, source); }, &changed);
                        GA2T_CHECK(same);
                        GA2T_CHECK(changed > 0);
                    }
                // the key is compared as a whole 64-bit register
                std::memset(mem(kRegion), 0, kRegionSize);
                W32(kSelf, 1u);
                W32(kSelf + 0x14, 7u);
                const auto before = snap();
                Game_UpdateRecordFlags_C03894(gptr<void>(kSelf), 0x100000007ll, 0);
                GA2T_CHECK(snap() == before);
            }
        }
    } // namespace

    int runWt41()
    {
        installArena();
        const int before = counters().failures;
        testModeRefs();
        testGroups();
        testRefsAndColors();
        testEntryReference();
        testSmall();
        testIdx();
        testList();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt41);
} // namespace tests
GA2_END_DISC_NS
