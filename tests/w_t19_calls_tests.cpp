// Art-free tests of the wave t19 natives that call finished natives (compiled once per disc): the keyed-text wrapper, the
// int-map lookup, the text set-up, the rate loops, the Cg show / hide functions and the eigou-1 mode switch. Per-disc offsets are
// read from the instruction listings of the dossiers; expected effects of the Cg calls follow the documented behaviour of
// Cg_SetVisible / Cg_Start / Cg_SetTime (tests/n1_tests.cpp), the others are checked against a run of the callees themselves.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t15.h"
#include "test_support.h"

#include <algorithm>
#include <climits>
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
        constexpr uint32_t kOther = 0x00810000u;
        constexpr uint32_t kGame = 0x00820000u;
        constexpr uint32_t kBuf = 0x00830000u;
        constexpr uint32_t kObjs = 0x00840000u; // objects, 0x2000 apart
        constexpr uint32_t kText = 0x00880000u;
        constexpr uint32_t kTree = 0x008C0000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }

        void fillPattern(uint32_t a, uint32_t n, uint32_t seed)
        {
            for (uint32_t i = 0; i < n; ++i)
                *mem(a + i) = static_cast<uint8_t>(seed + i * 7u + (i >> 8));
        }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void restore(uint32_t a, const std::vector<uint8_t> &s) { std::memcpy(mem(a), s.data(), s.size()); }

        struct Expect
        {
            uint32_t base;
            std::vector<uint8_t> img;
            Expect() : base(kRegion), img(snap(kRegion, kRegionSize)) {}
            void w32(uint32_t a, uint32_t v) { std::memcpy(&img[a - base], &v, 4); }
            void w8(uint32_t a, uint8_t v) { img[a - base] = v; }
            void wf(uint32_t a, float v) { std::memcpy(&img[a - base], &v, 4); }
            bool same() const { return std::memcmp(mem(base), img.data(), img.size()) == 0; }
        };

        // Runs `ref` and then `mine` from the same state and compares the whole region. Returns the number of bytes that `ref` changed.
        int sameAsReference(const std::function<void()> &ref, const std::function<void()> &mine, bool *equal)
        {
            const auto s0 = snap(kRegion, kRegionSize);
            ref();
            const auto s1 = snap(kRegion, kRegionSize);
            int changed = 0;
            for (uint32_t i = 0; i < kRegionSize; ++i)
                changed += s0[i] != s1[i];
            restore(kRegion, s0);
            mine();
            *equal = std::memcmp(mem(kRegion), s1.data(), kRegionSize) == 0;
            return changed;
        }

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

                // A kind 4 Cg object (description +0x28 -> a + 0x100 with the halfwords +0xc, +0xe and no parts).
        uint32_t cg4(uint32_t a, uint32_t flags, uint16_t durC, uint16_t durE)
        {
            std::memset(mem(a), 0, 0x120);
            W32(a + 8, 4u);
            W32(a + 0x10, flags);
            W32(a + 0x28, a + 0x100);
            W16(a + 0x100 + 0xC, durC);
            W16(a + 0x100 + 0xE, durE);
            return a;
        }
        float dur(uint16_t hw) { return static_cast<float>(hw) * ::ga2::floatFromBits(0x3c888888u); }

        // ---- per-disc numbers (listings of the dossiers)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kTextOff = 0xCE0; // C02896: the game object word
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTextOff = 0xECC;
#else
        constexpr uint32_t kTextOff = 0x828;
#endif
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kL_GamePtr = 0x2D0000u - 0x3594u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kL_GamePtr = 0x2F0000u - 0x7044u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kL_GamePtr = 0x2D0000u - 0x1A74u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kL_GamePtr = 0x2F0000u + 0x7070u;
#else
        constexpr uint32_t kL_GamePtr = 0x2F0000u - 0x5F94u;
#endif
        // C02805: slot object fields (flag word, count word, first float) and the slot count
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kFlagOff = 0x3BC, kCountOff = 0x204, kF = 0x1C0;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagOff = 0x3EC, kCountOff = 0x208, kF = 0x1C0;
#else
        constexpr uint32_t kFlagOff = 0x364, kCountOff = 0x1D0, kF = 0x1B0;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr int kSlots = 0x64;
#else
        constexpr int kSlots = 0x50;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTabOff = 0x174; // the table the slot objects are taken from (Game_GetTableWord174 / 178 of the listing)
#else
        constexpr uint32_t kTabOff = 0x178;
#endif

        // ------------------------------------------------------------------------------------------------ keyed text, int map
        void testKeyedAndMap()
        {
            installArena();
            beginCtx();
            const gptr<void> self(kSelf);

            // C01378: Game_SetKeyedTextState(self, k1, k2, 1, 2, 1, text); the state words are those of that callee's listing
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t kBase = 0xE4C, kTxt = 0xF70;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBase = 0x10BC, kTxt = 0x11E0;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kBase = 0xE50, kTxt = 0xF74;
#else
            constexpr uint32_t kBase = 0xD10, kTxt = 0xE34;
#endif
            fillPattern(kRegion, kRegionSize, 0x17);
            std::memset(mem(kSelf + kBase), 0, 0x20);
            std::memcpy(mem(kBuf), "ab", 3);
            {
                Expect e;
                e.w32(kSelf + kBase + 4, 3u);
                e.w32(kSelf + kBase + 0xC, 7u);
                e.w32(kSelf + kBase + 0x10, 1u);
                e.w32(kSelf + kBase + 0x14, 2u);
                e.w32(kSelf + kBase + 0x18, 1u);
                for (uint32_t i = 0; i < 0x100; ++i)
                    e.w8(kSelf + kTxt + i, i == 0 ? 'a' : (i == 1 ? 'b' : 0));
                Game_SetKeyedTextStateDefault(self, 3, 7, gptr<const char>(kBuf));
                GA2T_CHECK(e.same());
                // the same key pair again: nothing changes
                std::memcpy(mem(kBuf), "zz", 3);
                Expect e2;
                Game_SetKeyedTextStateDefault(self, 3, 7, gptr<const char>(kBuf));
                GA2T_CHECK(e2.same());
                // a key with upper bits set differs from the stored 3 (whole 64-bit compare): the words are rewritten
                Expect e3;
                e3.w32(kSelf + kBase + 4, 3u);
                e3.w32(kSelf + kBase + 0xC, 9u);
                for (uint32_t i = 0; i < 0x100; ++i)
                    e3.w8(kSelf + kTxt + i, i == 0 ? 'z' : (i == 1 ? 'z' : 0));
                Game_SetKeyedTextStateDefault(self, 0x100000003LL, 9, gptr<const char>(kBuf));
                GA2T_CHECK(e3.same());
            }

            // C03236: the value at +0x14 of the node whose key (word +0x10) equals the argument, else 0
            const std::vector<int32_t> keys = {INT_MIN, -100, -5, -1, 0, 1, 7, 42, 1000, INT_MAX};
            fillPattern(kRegion, kRegionSize, 0x29);
            std::function<uint32_t(int, int)> build = [&](int lo, int hi) -> uint32_t {
                if (lo >= hi)
                    return 0;
                const int mid = (lo + hi) / 2;
                const uint32_t node = kTree + 0x100u + static_cast<uint32_t>(mid) * 0x40u;
                std::memset(mem(node), 0, 0x40);
                W32(node + 0x10, static_cast<uint32_t>(keys[mid]));
                W32(node + 0x14, 0x5000u + static_cast<uint32_t>(mid));
                W32(node + 8, build(lo, mid));
                W32(node + 0xC, build(mid + 1, hi));
                return node;
            };
            const uint32_t header = kTree + 0x1000u;
            std::memset(mem(header), 0, 0x40);
            W32(header + 0x14, 0x7777u);
            W32(header + 4, build(0, static_cast<int>(keys.size())));
            W32(kSelf + 8, header);
            for (int32_t p : {INT_MIN, -100, -5, -1, 0, 1, 7, 42, 1000, INT_MAX, -101, 2, 43, 999, INT_MIN + 1, INT_MAX - 1})
            {
                uint32_t want = 0;
                for (size_t i = 0; i < keys.size(); ++i)
                    if (keys[i] == p)
                        want = 0x5000u + static_cast<uint32_t>(i);
                Expect e;
                GA2T_CHECK(Game_FindIntMapValue3236(self, p) == want);
                GA2T_CHECK(e.same());
            }
        }

        // ------------------------------------------------------------------------------------------------ text set-up, rates
        void testTextAndRates()
        {
            installArena();
            beginCtx();
            const gptr<void> self(kSelf);
            GA2T_CHECK(kData_GamePtr_2cca6c == kL_GamePtr);

            // C02896: the source pointer is the word +4 of the object the word +0 of self names plus the table word 0
            const uint32_t holder = kGame + 0x4000u;
            const uint32_t textObj = kText;
            for (int variant = 0; variant < 2; ++variant)
            {
                fillPattern(kRegion, kRegionSize, 0x33);
                std::memset(mem(kText), 0, 0x2000);
                W32(kSelf, kBuf);                  // self word 0
                W32(kBuf + 4, kBuf + 0x400u);      // the base the sum starts from
                W32(kBuf + 8, kBuf + 0x200u);      // the table
                W32(kBuf + 0x200u + 4, variant == 0 ? 0u : 8u);
                std::memset(mem(kBuf + 0x400u), 0, 0x40);
                std::memcpy(mem(kBuf + 0x400u), "A", 2);
                std::memcpy(mem(kBuf + 0x400u + 8), "ABCDEF", 7);
                W32(kL_GamePtr, kGame);
                W32(kGame + kTextOff, holder);
                W32(holder + 0x164, textObj);
                const uint32_t src = kBuf + 0x400u + (variant == 0 ? 0u : 8u);
                const int32_t count = Game_ParseTextToScratch(gptr<const uint8_t>(src));
                bool eq = false;
                const int changed = sameAsReference([&] { Game_SetupTextEntriesOfWord164(gptr<void>(holder), gptr<const uint8_t>(src)); },
                                                    [&] { GA2T_CHECK(Game_SetupTextEntriesFromStreamTable2896(self) == 0u); }, &eq);
                GA2T_CHECK(eq && changed > 0);
                GA2T_CHECK(static_cast<int32_t>(R32(textObj + 0x1C08)) == count && count > 0);
            }

            // C03564: Game_SetRateOrClear1C08(t, obj) for the four objects +0x50, +0xf0, +0x190, +0x230
            for (float t : {2.5f, 0.0f, -1.0f, 1e-30f, 100.0f})
            {
                fillPattern(kRegion, kRegionSize, 0x44);
                for (uint32_t i = 0; i < 4; ++i)
                    W32(kSelf + 0x50u + i * 0xA0u, kObjs + 0x4000u + i * 0x2000u);
                Expect e;
                for (uint32_t i = 0; i < 4; ++i)
                {
                    const uint32_t obj = kObjs + 0x4000u + i * 0x2000u;
                    if (t > 0.0f)
                    {
                        e.wf(obj + 0x1C1C, t);
                        e.wf(obj + 0x1C20, t);
                        e.w32(obj + 0x1C04, 2u);
                    }
                    else
                    {
                        e.w32(obj + 0x1C0C, 0u);
                        e.w32(obj + 0x1C08, 0u);
                    }
                }
                Game_SetRateOrClear1C08OfFour(self, t);
                GA2T_CHECK(e.same());
            }
        }

        // ------------------------------------------------------------------------------------------------ slot rates
        void testSlotRates()
        {
            installArena();
            beginCtx();
            const gptr<void> self(kSelf);
            for (float f21 : {2.0f, 0.0f, -1.0f})
            {
                fillPattern(kRegion, kRegionSize, 0x52);
                W32(kL_GamePtr, kGame);
                W32(kSelf, kBuf);
                W32(kBuf + 8, kBuf + 0x100u);
                const float f20 = 5.0f;
                WF(kBuf + 0x100u + 4, f20);
                WF(kBuf + 0x100u + 8, f21);
                // slot objects 0x1000 apart: active, no flag, no count, negative count, huge count; the table is otherwise empty
                for (uint32_t i = 0; i < 0x80; ++i)
                    W32(kGame + kTabOff + i * 4u, 0u);
                struct Slot { uint32_t idx; uint32_t flag; int32_t count; };
                const std::vector<Slot> slots = {{0, 1, 2}, {1, 0, 2}, {2, 1, 0}, {3, 1, -1}, {5, 0x80000000u, 0x7FFFFFFF}, {kSlots - 1, 1, 1}, {kSlots, 1, 1}};
                std::vector<uint32_t> objAddr;
                for (size_t k = 0; k < slots.size(); ++k)
                {
                    const uint32_t o = kObjs + static_cast<uint32_t>(k) * 0x800u;
                    objAddr.push_back(o);
                    W32(kGame + kTabOff + slots[k].idx * 4u, o);
                    W32(o + kFlagOff, slots[k].flag);
                    W32(o + kCountOff, static_cast<uint32_t>(slots[k].count));
                    WF(o + kF, 1.25f + static_cast<float>(k));
                    WF(o + kF + 4, 9.0f);
                    WF(o + kF + 8, 7.0f);
                }
                Expect e;
                for (size_t k = 0; k < slots.size(); ++k)
                {
                    const bool active = slots[k].flag != 0 && slots[k].count > 0 && slots[k].idx < static_cast<uint32_t>(kSlots);
                    if (!active)
                        continue;
                    const uint32_t o = objAddr[k];
                    const float old = 1.25f + static_cast<float>(k);
                    if (0.0f < f21)
                    {
                        e.wf(o + kF + 4, f20);
                        e.wf(o + kF + 8, (f20 - old) / f21);
                    }
                    else
                    {
                        e.w32(o + kF + 8, 0u);
                        e.wf(o + kF + 4, f20);
                        e.wf(o + kF, f20);
                    }
                }
                GA2T_CHECK(Game_UpdateSlotRates2805(self) == 0u);
                GA2T_CHECK(e.same());
            }
        }

        // ------------------------------------------------------------------------------------------------ Cg show / hide
        void testCg()
        {
            installArena();
            beginCtx();
            const gptr<void> self(kSelf);
            const uint32_t a = kObjs, b = kObjs + 0x400u, c = kObjs + 0x800u;

            // C03670: two whole-register flags
            const int64_t nz[] = {1, -1, 0x100000000LL, INT64_MIN, 5};
            for (int64_t show : {int64_t(0), nz[0], nz[1], nz[2], nz[3], nz[4]})
            {
                for (int64_t now : {int64_t(0), nz[0], nz[1], nz[2], nz[3], nz[4]})
                {
                    for (int useNull = 0; useNull < 2; ++useNull)
                    {
                        fillPattern(kRegion, kRegionSize, 0x66);
                        cg4(a, 0x20000000u, 30, 60);
                        W32(kSelf + 0x48, 0x1234u); // the manager (unused by the Cg natives)
                        W32(kSelf + 0x4C, useNull ? 0u : a);
                        Expect e;
                        uint32_t want = 0;
                        if (!useNull)
                        {
                            if (show != 0 && now != 0)
                            {
                                e.w32(a + 0x10, 0x20000000u | 0x20000000u | 0x800u);
                                const float d = dur(30), lim = dur(60);
                                e.wf(a + 0x30, d < lim ? d : lim);
                                want = 1;
                            }
                            else if (show != 0)
                            {
                                e.w32(a + 0x10, (0x20000000u & 0xfffffffdu) | 0x20000f01u);
                                e.w32(a + 0x30, 0u);
                                e.w32(a + 0x34, 0u);
                                want = 0;
                            }
                            else if (now != 0)
                            {
                                e.w32(a + 0x10, (0x20000000u & 0xdfffffffu) & 0xfffffff8u);
                                want = 1;
                            }
                            else
                            {
                                e.w32(a + 0x10, (0x20000000u & 0xfffffdfau) | 0x502u);
                                want = 0;
                            }
                        }
                        else
                        {
                            want = (show == 0 && now == 0) || (show != 0 && now == 0) ? 0xFFFFFFFFu : 0u;
                        }
                        GA2T_CHECK(Game_ShowOrHideCg3670(self, show, now) == want);
                        GA2T_CHECK(e.same());
                    }
                }
            }
            // a longer duration than the limit is clamped to the limit
            fillPattern(kRegion, kRegionSize, 0x67);
            cg4(a, 0, 90, 60);
            W32(kSelf + 0x4C, a);
            {
                Expect e;
                e.w32(a + 0x10, 0x20000000u | 0x800u);
                e.wf(a + 0x30, dur(60));
                GA2T_CHECK(Game_ShowOrHideCg3670(self, 1, 1) == 1u);
                GA2T_CHECK(e.same());
            }

            // C04152: with +0xc0 set the object +0x4c + 4 * (+0xbc) gets the time +0xc8, then the objects +0x4c, +0x50 are shown
            // for the one the word +0xbc selects and hidden for the other; with +0xc0 clear both are hidden
            for (uint32_t flag : {0u, 1u, 0x80000000u})
            {
                for (uint32_t sel : {0u, 1u, 2u, 3u})
                {
                    for (int nullFirst = 0; nullFirst < 2; ++nullFirst)
                    {
                        fillPattern(kRegion, kRegionSize, 0x71);
                        cg4(a, 0x40000010u, 30, 60);
                        cg4(b, 0x20000007u, 30, 60);
                        cg4(c, 0x00000000u, 30, 60);
                        W32(kSelf + 0x48, 0x1234u);
                        W32(kSelf + 0x4C, nullFirst ? 0u : a);
                        W32(kSelf + 0x50, b);
                        W32(kSelf + 0x54, c);
                        W32(kSelf + 0x58, a);
                        W32(kSelf + 0xBC, sel);
                        W32(kSelf + 0xC0, flag);
                        WF(kSelf + 0xC8, 0.25f);
                        Expect e;
                        const uint32_t words[4] = {nullFirst ? 0u : a, b, c, a}; // the words +0x4c, +0x50, +0x54, +0x58
                        const uint32_t want = 1u;                                // the last Cg_SetVisible is for the object +0x50
                        if (flag != 0)
                        {
                            const uint32_t o = words[sel];
                            if (o != 0)
                            {
                                const float t = 0.25f, lim = dur(60);
                                e.w32(o + 0x10, R32(o + 0x10) | 0x800u);
                                e.wf(o + 0x30, t < lim ? t : lim);
                            }
                            for (uint32_t i = 0; i < 2; ++i)
                            {
                                const uint32_t ob = words[i];
                                if (ob == 0)
                                    continue;
                                uint32_t f = R32(ob + 0x10);
                                if (ob == o)
                                    f |= 0x800u;
                                if (i == sel)
                                    f = (f | 0x20000000u) | 0x800u;
                                else
                                    f = (f & 0xdfffffffu) & 0xfffffff8u;
                                e.w32(ob + 0x10, f);
                            }
                        }
                        else
                        {
                            for (uint32_t i = 0; i < 2; ++i)
                            {
                                const uint32_t ob = words[i];
                                if (ob != 0)
                                    e.w32(ob + 0x10, (R32(ob + 0x10) & 0xdfffffffu) & 0xfffffff8u);
                            }
                        }
                        GA2T_CHECK(Game_ShowSelectedCg4152(self) == want);
                        GA2T_CHECK(e.same());
                    }
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ eigou-1 mode switch
        void testMode()
        {
            installArena();
            beginCtx();
            const gptr<void> self(kSelf), other(kOther);
            if constexpr (kOnDisc_Game_ApplyMode1B0)
            {
                // Game_GetWord1F0 of eigou-1 reads +0x258
                const int64_t modes[] = {0, 1, 2, -1, 3, 0x100000000LL, -0x100000000LL, 0x100000001LL, INT64_MIN, INT64_MAX};
                for (int64_t mode : modes)
                {
                    for (uint32_t w : {0u, 1u, 0x80000000u})
                    {
                        fillPattern(kRegion, kRegionSize, 0x88);
                        const uint32_t obj = kObjs;
                        W32(obj + 0x10, 0x00000010u);
                        W32(kSelf + 0x48, 0x4321u);
                        W32(kSelf + 0x5C, obj);
                        W32(kSelf + 0x1B0, 0x77u);
                        W32(kSelf + 0x96C, kText);
                        // the table indices Game_SetupAxisScalesFromTables walks: entry 0, a = 3
                        W32(kSelf + 0x1AC, 0u);
                        W32(kSelf + 0x100, 1u);
                        W32(kSelf + 0x118, 0u);
                        W32(kSelf + 0x130, 3u);
                        std::memset(mem(kText), 0, 0x2000);
                        W32(kOther + 0x258, w);
                        const bool full = mode == 1 || (mode == 0 && w != 0);
                        if (!full)
                        {
                            Expect e;
                            if (mode == 0)
                                e.w32(kSelf + 0x1B0, 2u);
                            Game_ApplyMode1B0(self, other, mode);
                            GA2T_CHECK(e.same());
                        }
                        else
                        {
                            bool eq = false;
                            const int changed = sameAsReference(
                                [&] {
                                    W32(obj + 0x10, R32(obj + 0x10) | 0x40000000u);
                                    Game_SetupAxisScalesFromTables(self, 0);
                                    W32(kSelf + 0x1B0, 0u);
                                },
                                [&] { Game_ApplyMode1B0(self, other, mode); }, &eq);
                            GA2T_CHECK(eq && changed >= 5);
                            GA2T_CHECK(R32(obj + 0x10) == 0x40000010u && R32(kSelf + 0x1B0) == 0u);
                        }
                    }
                }
            }
        }
    } // namespace

    int runWt19Calls()
    {
        installArena();
        const int before = counters().failures;
        testKeyedAndMap();
        testTextAndRates();
        testSlotRates();
        testCg();
        testMode();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt19Calls);
} // namespace tests
GA2_END_DISC_NS
