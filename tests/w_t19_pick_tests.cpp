// Art-free tests of the wave t19 selection functions (compiled once per disc): the weighted record pick (C06826) and the two slot
// scans (C06810 on zettai and mugen-2, C01659 on mugen-1, eigou-1 and eigou-2). The offsets of every disc are read from the
// instruction listings of the dossiers; the expected results are derived from the listings' control flow (state word and result
// per situation) and, for the pick, from a model of the documented behaviour of the finished callee
// Game_SelectEntryRangeByThreshold; the random numbers are set through the generator state words.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t15.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kRegion = 0x00800000u;
        constexpr uint32_t kRegionSize = 0x00200000u;
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kGame = 0x00820000u;
        constexpr uint32_t kBuf = 0x00803000u;
        constexpr uint32_t kObjs = 0x00840000u; // 0x1000 apart
        constexpr uint32_t kVecs = 0x00850000u; // index vectors, 0x100 apart
        constexpr uint32_t kRec = 0x00801000u;  // the pick's records
        constexpr uint32_t kRing = 0x00831000u;
        // the grid of the hit test (the layout of tests/w_t8_tests.cpp)
        constexpr uint32_t kGrid = 0x00900000u;
        constexpr uint32_t kCols = 0x00901000u;
        constexpr uint32_t kCells = 0x00902000u;
        constexpr uint32_t kHeads = 0x00910000u;
        constexpr uint32_t kNodes = 0x00920000u;
        constexpr uint32_t kPay = 0x00930000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        struct Expect
        {
            uint32_t base;
            std::vector<uint8_t> img;
            explicit Expect(uint32_t size = 0x10000u) : base(kRegion), img(snap(kRegion, size)) {}
            void w32(uint32_t a, uint32_t v) { std::memcpy(&img[a - base], &v, 4); }
            void w8(uint32_t a, uint8_t v) { img[a - base] = v; }
            bool same() const { return std::memcmp(mem(base), img.data(), img.size()) == 0; }
        };

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        // ---------------------------------------------------------------------------------------------- the weighted pick (C06826)
        struct PRec
        {
            uint32_t w0, w4, counter;
            uint8_t weight, rank, flags;
            bool ringHit; // the ring has a record for the entry's key whose word +4 equals the entry's word 0
        };

        void setThresholds()
        {
            const int32_t table[6] = {0, 1, 1, 1, 2, 2};
            for (uint32_t i = 0; i < 6; ++i)
                W32(kData_Table6_2e0260 + i * 4u, static_cast<uint32_t>(table[i]));
        }

        void buildPick(const std::vector<PRec> &recs, uint32_t ring)
        {
            installArena();
            beginCtx();
            setThresholds();
            W32(kSelf, 0xC0DE0001u);
            W32(kSelf + 0xC, kRec);
            W32(kSelf + 0x10, kRec + static_cast<uint32_t>(recs.size()) * 0x20u);
            for (size_t i = 0; i < recs.size(); ++i)
            {
                const uint32_t a = kRec + static_cast<uint32_t>(i) * 0x20u;
                W32(a, recs[i].w0);
                W32(a + 4, recs[i].w4);
                W8(a + 0xD, recs[i].weight);
                W8(a + 0xE, recs[i].rank);
                W8(a + 0xF, recs[i].flags);
                W32(a + 0x14, recs[i].counter);
            }
            if (ring != 0)
            {
                for (uint32_t i = 0; i < 16; ++i)
                {
                    W32(ring + i * 8u, 0xFFFF0000u + i);
                    W32(ring + i * 8u + 4, 0u);
                }
                W32(ring + 0x84, 0u);
            }
            W32(kBuf, 0x5A5A5A5Au);
        }

        void setRng(uint32_t r1, uint32_t r2)
        {
            const uint32_t st = kData_RngState_7fd890;
            W32(st, 0u);
            W32(st + 8, r1 * 2u);
            W32(st + 12, r2 * 2u);
        }

        // Runs the pick and checks it against the model of the listing (see the header comment).
        void runPick(std::vector<PRec> recs, uint64_t sel, uint32_t r1, uint32_t r2, bool ringOn, const char *what)
        {
            (void)what;
            const uint32_t ring = ringOn ? kRing : 0u;
            buildPick(recs, ring);
            if (ringOn)
            {
                // entries with ringHit: a ring record with their key (word +4) whose word +4 equals their word 0; the others have none
                for (size_t i = 0; i < recs.size(); ++i)
                {
                    if (!recs[i].ringHit)
                        continue;
                    const uint32_t slot = 3u + static_cast<uint32_t>(i) * 2u;
                    W32(ring + slot * 8u, recs[i].w4);
                    W32(ring + slot * 8u + 4u, recs[i].w0);
                }
            }
            setRng(r1, r2);
            Expect e(0x4000);
            // --- the model: range selection of the callee (sel < 6 only), flags it leaves, count and weight sum
            const int32_t table[6] = {0, 1, 1, 1, 2, 2};
            int32_t first = -1, end = static_cast<int32_t>(recs.size());
            int32_t best = -1;
            const bool selOk = sel < 6u;
            if (selOk)
            {
                const int32_t T = table[sel];
                for (int32_t i = 0; i < static_cast<int32_t>(recs.size()); ++i)
                {
                    if (recs[i].rank > T)
                    {
                        end = i;
                        break;
                    }
                    if (best < static_cast<int32_t>(recs[i].rank))
                    {
                        best = recs[i].rank;
                        first = i;
                    }
                }
            }
            uint32_t drawsExpected = 0;
            uint32_t want = 0;
            if (!selOk || first < 0)
            {
                // nothing selected: no write and no draw
            }
            else
            {
                int32_t counted = 0, sum = 0;
                bool bit1 = false;
                std::vector<uint8_t> flags(recs.size());
                for (int32_t i = first; i < end; ++i)
                {
                    uint8_t f = static_cast<uint8_t>(recs[i].flags & 0xF7u);
                    bool keep = true;
                    sum += recs[i].weight;
                    if ((recs[i].flags & 1u) && (recs[i].flags & 4u))
                        keep = false;
                    else if (ringOn && recs[i].ringHit)
                    {
                        keep = false;
                        f = static_cast<uint8_t>(f | 8u);
                    }
                    if (keep)
                    {
                        if (f & 2u)
                            bit1 = true;
                        counted += recs[i].weight;
                    }
                    flags[i] = f;
                    e.w8(kRec + static_cast<uint32_t>(i) * 0x20u + 0xF, f);
                }
                const int32_t count = bit1 ? -1 : counted;
                if (count != 0)
                {
                    drawsExpected = 1;
                    int32_t t1 = -1;
                    if (count > 0 && static_cast<int32_t>(r1 % 100u) < sum)
                    {
                        drawsExpected = 2;
                        t1 = static_cast<int32_t>(r2) % count;
                    }
                    int32_t t0 = 0;
                    for (int32_t i = first; i < end; ++i)
                    {
                        const uint8_t f = flags[i];
                        if ((f & 1u) && (f & 4u))
                            continue;
                        if (f & 8u)
                            continue;
                        bool pick = (f & 2u) != 0;
                        if (!pick)
                        {
                            const int32_t w = recs[i].weight;
                            if (t1 < t0)
                            {
                                t0 += w;
                                continue;
                            }
                            if (!(t1 < t0 + w))
                            {
                                t0 += w;
                                continue;
                            }
                            pick = true;
                        }
                        if (pick)
                        {
                            want = kRec + static_cast<uint32_t>(i) * 0x20u;
                            e.w32(want + 0x14, recs[i].counter + 1u);
                            e.w32(kBuf, 0xC0DE0001u);
                            break;
                        }
                    }
                }
                if (ringOn)
                {
                    // the ring index word is left at the last record found by the callee (set by the caller's setup below)
                }
            }
            const uint32_t ringIdxBefore = ringOn ? R32(ring + 0x84) : 0u;
            const uint32_t got = Game_PickWeightedRecord6826(gptr<void>(kSelf), sel, gptr<uint32_t>(kBuf), ringOn ? ring : 0u).addr;
            GA2T_CHECK(got == want);
            // the ring index word is outside the compared image: model the callee's search (backwards from the index, 16 tries)
            if (ringOn && selOk && first >= 0)
            {
                uint32_t idx = ringIdxBefore;
                for (int32_t i = first; i < end; ++i)
                {
                    if ((recs[i].flags & 1u) && (recs[i].flags & 4u))
                        continue;
                    int32_t k = static_cast<int32_t>(idx);
                    for (int tries = 0; tries < 16; ++tries)
                    {
                        if (k < 0)
                            k = 15;
                        if (R32(ring + static_cast<uint32_t>(k) * 8u) == recs[i].w4)
                        {
                            idx = static_cast<uint32_t>(k);
                            break;
                        }
                        --k;
                    }
                }
                GA2T_CHECK(R32(ring + 0x84) == idx);
            }
            GA2T_CHECK(e.same());
            GA2T_CHECK(R32(kData_RngState_7fd890) == drawsExpected);
        }

        void testPick()
        {
            if constexpr (!kOnDisc_Game_PickWeightedRecord6826)
                return;
            const std::vector<uint32_t> r1s = {0, 7, 50, 99, 100, 12345, 0x7FFFFFFF};
            const std::vector<uint32_t> r2s = {0, 3, 17, 1000, 0x7FFFFFFF};
            const std::vector<std::vector<uint8_t>> flagSets = {{0, 0, 0, 0, 0, 0}, {1, 4, 5, 0, 2, 0}, {0x01, 0x00, 0x04, 0x08, 0x06, 0x00}, {0x03, 0, 0, 0, 0, 0}};
            const uint8_t weights[6] = {5, 10, 20, 30, 0, 40};
            for (const auto &fs : flagSets)
            {
                for (int mode = 0; mode < 2; ++mode)
                {
                    std::vector<PRec> recs;
                    const uint8_t ranks[2][6] = {{0, 0, 0, 0, 0, 0}, {1, 1, 2, 2, 3, 3}};
                    for (uint32_t i = 0; i < 6; ++i)
                        recs.push_back({0x100u + i, 0x200u + i, 7u + i, weights[i], ranks[mode][i], fs[i], false});
                    for (uint32_t r1 : r1s)
                        for (uint32_t r2 : r2s)
                            runPick(recs, mode == 0 ? 0u : 4u, r1, r2, false, "plain");
                }
            }
            // the selector is a whole 64-bit register: a value below 6 in the low half only does not select; sel 6 does not either
            std::vector<PRec> recs;
            for (uint32_t i = 0; i < 4; ++i)
                recs.push_back({0x100u + i, 0x200u + i, 1u, 10, 0, 0, false});
            runPick(recs, 6u, 5, 5, false, "sel 6");
            runPick(recs, 0x100000000ull, 5, 5, false, "sel high");
            runPick(recs, 0x100000000ull + 4, 5, 5, false, "sel high 4");
            // an empty table
            runPick({}, 0u, 5, 5, false, "empty");
            // with a ring: entry 1 matches, entry 3 has a record with a different word, entry 2 is (bit 0 and bit 2), entry 0 has none
            std::vector<PRec> ringRecs = {{0x100, 0x200, 1, 4, 0, 0x01, false},
                                         {0x101, 0x201, 2, 6, 0, 0x00, true},
                                         {0x102, 0x202, 3, 8, 0, 0x05, false},
                                         {0x103, 0x203, 4, 10, 0, 0x00, false}};
            for (uint32_t r1 : {10u, 30u})
                for (uint32_t r2 : {0u, 3u, 5u, 13u, 14u})
                {
                    runPick(ringRecs, 0u, r1, r2, true, "ring");
                    ringRecs[3].ringHit = true;
                    runPick(ringRecs, 0u, r1, r2, true, "ring both");
                    ringRecs[3].ringHit = false;
                }
        }

        // ---------------------------------------------------------------------------------------------- the slot scans
        struct Lay
        {
            uint32_t vA, vC, vD, vB, state, wordA, f1, f0, cmp, tab, flag, count, pos, tab3, grid, gridCols;
            bool countInTests; // the hit tests and stage 1 / 4 need a positive count (C01659); C06810 needs only the flag word
        };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr Lay L = {0x61C, 0x62C, 0x63C, 0x64C, 0x618, 0x5FC, 0x608, 0x604, 0x544, 0x174, 0x364, 0x1D0, 0x180, 0x2B4, 0x510, 0x14, false};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Lay L = {0xBB8, 0xBC8, 0xBD8, 0xBE8, 0xBB4, 0xB94, 0xBA0, 0xB9C, 0x5FC, 0x178, 0x3EC, 0x208, 0x190, 0x30C, 0x5C0, 0x1C, true};
#else
        constexpr Lay L = {0xAAC, 0xABC, 0xACC, 0xADC, 0xAA8, 0xA88, 0xA94, 0xA90, 0x554, 0x178, 0x3BC, 0x204, 0x190, 0x2BC, 0x520, 0x1C, true};
#endif
        int32_t callScan(gptr<void> self)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return Game_ScanSlotsSetState6810(self);
#else
            return Game_ScanSlotsSetState1659(self);
#endif
        }

        uint32_t headOf(uint32_t x, uint32_t y) { return kHeads + (x * 32u + y) * 0x10u; }
        void setTri(uint32_t pay, float x0, float y0, float x1, float y1, float x2, float y2, uint32_t w0, uint32_t w1, uint32_t w2)
        {
            WF(pay + 0x00, x0); WF(pay + 0x08, y0);
            WF(pay + 0x10, x1); WF(pay + 0x18, y1);
            WF(pay + 0x20, x2); WF(pay + 0x28, y2);
            W32(pay + 0x0C, w0);
            W32(pay + 0x1C, w1);
            W32(pay + 0x2C, w2);
        }
        void setList(uint32_t x, uint32_t y, const std::vector<uint32_t> &pays)
        {
            const uint32_t head = headOf(x, y);
            W32(kCells + x * 0x200 + y * 8 + 4, head);
            uint32_t prev = head;
            for (uint32_t n = 0; n < pays.size(); ++n)
            {
                const uint32_t node = kNodes + (x * 32u + y) * 0x100u + n * 0x20u;
                W32(prev, node);
                W32(node + 8, pays[n]);
                prev = node;
            }
            W32(prev, head);
        }
        void buildGrid(uint32_t payloadWord)
        {
            W32(kGrid + 4, 16u);
            W32(kGrid + 8, 24u);
            W32(kGrid + L.gridCols, kCols);
            for (uint32_t x = 0; x < 32; ++x)
            {
                W32(kCols + x * 4, kCells + x * 0x200);
                for (uint32_t y = 0; y < 32; ++y)
                    setList(x, y, {});
            }
            setTri(kPay, 0, 0, 100, 0, 0, 100, payloadWord, 0xAu, 0xBu);
            setList(2, 2, {kPay}); // the point (10, 10)
            W32(kSelf + L.grid, kGrid);
        }

        // a slot object: the flag word, the count word, the word +0x168, and a position that hits the triangle (or misses the grid)
        void mkObj(uint32_t i, uint32_t idx, uint32_t flag, int32_t count, uint32_t w168, bool hit)
        {
            const uint32_t o = kObjs + i * 0x1000u;
            W32(o + L.flag, flag);
            W32(o + L.count, static_cast<uint32_t>(count));
            W32(o + 0x168, w168);
            WF(o + L.pos, hit ? 10000.0f : 10000000.0f);
            WF(o + L.pos + 8, hit ? 10000.0f : 10000000.0f);
            W32(kSelf + L.tab + idx * 4u, o);
        }
        void mkVec(uint32_t desc, uint32_t n, const std::vector<uint32_t> &idx)
        {
            const uint32_t a = kVecs + n * 0x100u;
            for (size_t i = 0; i < idx.size(); ++i)
                W32(a + static_cast<uint32_t>(i) * 4u, idx[i]);
            W32(kSelf + desc + 4, a);
            W32(kSelf + desc + 8, a + static_cast<uint32_t>(idx.size()) * 4u);
        }

        struct Case
        {
            const char *name;
            std::function<void()> setup;
            int wantState; // -1: the state word is not written
            int32_t wantRet;
        };

        void runCase(const Case &c, uint32_t payloadWord = 0x8000u)
        {
            installArena();
            beginCtx();
            W32(kData_GamePtr_2cca6c, kGame);
            W32(kSelf + L.cmp, 0xABCDu);
            W32(0x168u, 0u);
            for (uint32_t k : {L.vA, L.vC, L.vD, L.vB})
                mkVec(k, 0, {});
            buildGrid(payloadWord);
            c.setup();
            Expect e(0x10000);
            if (c.wantState >= 0)
                e.w32(kSelf + L.state, static_cast<uint32_t>(c.wantState));
            const int32_t ret = callScan(gptr<void>(kSelf));
            if (ret != c.wantRet || !e.same())
                std::fprintf(stderr, "scan case '%s': ret %d (want %d), image %s\n", c.name, ret, c.wantRet, e.same() ? "ok" : "differs");
            GA2T_CHECK(ret == c.wantRet);
            GA2T_CHECK(e.same());
        }

        void testScans()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr bool kNullSkips = true; // eigou-1: a missing slot object in stage 1 is skipped
#else
            constexpr bool kNullSkips = false;
#endif
            // by mkVec the vectors A, C, D, B are numbered 0 .. 3 in the memory used for their entries
            auto vecA = [](const std::vector<uint32_t> &v) { mkVec(L.vA, 1, v); };
            auto vecC = [](const std::vector<uint32_t> &v) { mkVec(L.vC, 2, v); };
            auto vecD = [](const std::vector<uint32_t> &v) { mkVec(L.vD, 3, v); };
            auto vecB = [](const std::vector<uint32_t> &v) { mkVec(L.vB, 4, v); };
            // the vector C ends without a state (its entry 5 has no slot object and a non-zero table word)
            auto cExit = [&] { vecC({5}); W32(kSelf + L.tab3 + 20, 5u); };
            // the default end of every scan with all vectors empty: the vector C is empty and Game_Count... gives 0: state 2, flag 1
            const std::vector<Case> cases = {
                {"empty", [] {}, 2, 1},
                // ---- stage 1: the vector A
                {"A null, 0x168 word == cmp", [&] { vecA({0}); W32(0x168u, 0x77u); W32(kSelf + L.cmp, 0x77u); }, kNullSkips ? 2 : 4, kNullSkips ? 1 : 2},
                {"A null, 0x168 word != 0", [&] { vecA({0}); W32(0x168u, 0x77u); }, kNullSkips ? 2 : 6, kNullSkips ? 1 : 2},
                {"A null, 0x168 word == 0", [&] { vecA({0}); }, kNullSkips ? 2 : 5, kNullSkips ? 1 : 2},
                {"A flag 0, word == cmp", [&] { vecA({0}); mkObj(0, 0, 0, 5, 0xABCDu, false); }, 4, 2},
                {"A flag 0, word 5", [&] { vecA({0}); mkObj(0, 0, 0, 5, 5, false); }, 6, 2},
                {"A flag 0, word 0", [&] { vecA({0}); mkObj(0, 0, 0, 5, 0, false); }, 5, 2},
                {"A flag 1 count 0, word == cmp", [&] { vecA({0}); mkObj(0, 0, 1, 0, 0xABCDu, false); }, 4, 2},
                {"A flag 1 count 0, word 3", [&] { vecA({0}); mkObj(0, 0, 1, 0, 3, false); }, L.countInTests ? 6 : 2, L.countInTests ? 2 : 1},
                {"A flag 1 count 0, word 0", [&] { vecA({0}); mkObj(0, 0, 1, 0, 0, false); }, L.countInTests ? 5 : 2, L.countInTests ? 2 : 1},
                {"A flag 1 count -1, word 3", [&] { vecA({0}); mkObj(0, 0, 1, -1, 3, false); }, L.countInTests ? 6 : 2, L.countInTests ? 2 : 1},
                {"A active, word == cmp: goes on", [&] { vecA({0}); mkObj(0, 0, 1, 1, 0xABCDu, false); }, 2, 1},
                {"A two: active then flag 0 == cmp", [&] { vecA({0, 1}); mkObj(0, 0, 1, 1, 3, false); mkObj(1, 1, 0, 1, 0xABCDu, false); }, 4, 2},
                {"A two: flag1/count0 then flag 0 word 0", [&] { vecA({0, 1}); mkObj(0, 0, 1, 0, 3, false); mkObj(1, 1, 0, 1, 0, false); }, L.countInTests ? 6 : 5, 2},
                {"A two: active then flag1/count0", [&] { vecA({0, 1}); mkObj(0, 0, 1, 1, 3, false); mkObj(1, 1, 1, 0, 3, false); }, L.countInTests ? 6 : 2, L.countInTests ? 2 : 1},
                {"A two: both active", [&] { vecA({0, 1}); mkObj(0, 0, 1, 1, 3, false); mkObj(1, 1, 1, 1, 3, false); }, 2, 1},
                // ---- stage 2: the word, the float difference and the stage 1 flag
                {"word set, diff 0: state 7", [&] { W32(kSelf + L.wordA, 1u); WF(kSelf + L.f1, 2.0f); WF(kSelf + L.f0, 2.0f); }, 7, 2},
                {"word set, diff negative: state 7", [&] { W32(kSelf + L.wordA, 1u); WF(kSelf + L.f1, 1.0f); WF(kSelf + L.f0, 2.0f); }, 7, 2},
                {"word set, diff positive: goes on", [&] { W32(kSelf + L.wordA, 1u); WF(kSelf + L.f1, 3.0f); WF(kSelf + L.f0, 2.0f); }, 2, 1},
                {"word clear, diff 0: goes on", [&] { WF(kSelf + L.f1, 2.0f); WF(kSelf + L.f0, 2.0f); }, 2, 1},
                {"word set, diff 0, A inactive seen: goes on (t0 = 1)", [&] { W32(kSelf + L.wordA, 1u); WF(kSelf + L.f1, 2.0f); WF(kSelf + L.f0, 2.0f); vecA({0}); mkObj(0, 0, 1, 0, 3, false); }, L.countInTests ? 6 : 2, L.countInTests ? 2 : 1},
                {"word set, diff 0, A active only: state 7", [&] { W32(kSelf + L.wordA, 1u); WF(kSelf + L.f1, 2.0f); WF(kSelf + L.f0, 2.0f); vecA({0}); mkObj(0, 0, 1, 1, 3, false); }, 7, 2},
                // ---- stage 3: the vector B (hit test 0x8000 gives state 8)
                {"B hit, active", [&] { vecB({0}); mkObj(0, 0, 1, 1, 0, true); }, 8, 2},
                {"B miss, active: goes on", [&] { vecB({0}); mkObj(0, 0, 1, 1, 0, false); }, 2, 1},
                {"B hit, flag 0: goes on", [&] { vecB({0}); mkObj(0, 0, 0, 1, 0, true); }, 2, 1},
                {"B null: goes on", [&] { vecB({0}); }, 2, 1},
                {"B second hits", [&] { vecB({0, 1}); mkObj(0, 0, 1, 1, 0, false); mkObj(1, 1, 1, 1, 0, true); }, 8, 2},
                {"B hit, flag 1 count 0", [&] { vecB({0}); mkObj(0, 0, 1, 0, 0, true); }, L.countInTests ? 2 : 8, L.countInTests ? 1 : 2},
                {"B hit, flag 1 count -1", [&] { vecB({0}); mkObj(0, 0, 1, -1, 0, true); }, L.countInTests ? 2 : 8, L.countInTests ? 1 : 2},
                // ---- stage 4: the vector C
                {"C null, table word 0: state 1", [&] { vecC({0}); }, 1, 1},
                {"C null, table word set: exits", [&] { vecC({0}); W32(kSelf + L.tab3, 5u); }, -1, 0},
                {"C flag 0, table word 0: state 1", [&] { vecC({0}); mkObj(0, 0, 0, 1, 0, false); }, 1, 1},
                {"C flag 0, table word set: exits", [&] { vecC({0}); mkObj(0, 0, 0, 1, 0, false); W32(kSelf + L.tab3, 5u); }, -1, 0},
                {"C active: exits", [&] { vecC({0}); mkObj(0, 0, 1, 1, 0, false); }, -1, 0},
                {"C flag 1 count 0, table word 0", [&] { vecC({0}); mkObj(0, 0, 1, 0, 0, false); }, L.countInTests ? 1 : -1, L.countInTests ? 1 : 0},
                {"C flag 1 count 0, table word set: exits", [&] { vecC({0}); mkObj(0, 0, 1, 0, 0, false); W32(kSelf + L.tab3, 5u); }, -1, 0},
                {"C two: second exits", [&] { vecC({0, 1}); W32(kSelf + L.tab3 + 4, 7u); }, -1, 0},
                {"C two: both pass", [&] { vecC({0, 1}); }, 1, 1},
                {"C table word by index 3", [&] { vecC({3}); W32(kSelf + L.tab3 + 12, 1u); }, -1, 0},
                // ---- stage 5: the vector D
                {"D hit: state 3", [&] { vecD({0}); mkObj(0, 0, 1, 1, 0, true); }, 3, 1},
                {"D hit after C exit: state 3", [&] { cExit(); vecD({0}); mkObj(0, 0, 1, 1, 0, true); }, 3, 1},
                {"D miss after C exit", [&] { cExit(); vecD({0}); mkObj(0, 0, 1, 1, 0, false); }, -1, 0},
                {"D hit, flag 0", [&] { cExit(); vecD({0}); mkObj(0, 0, 0, 1, 0, true); }, -1, 0},
                {"D second hits", [&] { cExit(); vecD({0, 1}); mkObj(0, 0, 1, 1, 0, false); mkObj(1, 1, 1, 1, 0, true); }, 3, 1},
                {"D hit, flag 1 count 0", [&] { cExit(); vecD({0}); mkObj(0, 0, 1, 0, 0, true); }, L.countInTests ? -1 : 3, L.countInTests ? 0 : 1},
                {"D hit after state 1: state 3 and result 1", [&] { vecC({5}); vecD({0}); mkObj(0, 0, 1, 1, 0, true); }, 3, 1},
                {"D miss after state 1: state 1, result 1", [&] { vecC({5}); vecD({0}); mkObj(0, 0, 1, 1, 0, false); }, 1, 1},
            };
            for (const Case &c : cases)
                runCase(c);
            // a hit test result other than 0x8000 is no hit
            runCase({"B payload 0x1234", [&] { vecB({0}); mkObj(0, 0, 1, 1, 0, true); }, 2, 1}, 0x1234u);
            runCase({"D payload 0x808080", [&] { cExit(); vecD({0}); mkObj(0, 0, 1, 1, 0, true); }, -1, 0}, 0x808080u);
            // the vector C empty with a positive count from the callee: no state 2
            runCase({"C empty, callee count positive",
                     [&] {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                         // Game_CountEntriesOfRange: an entry of the game object's table with the flag word and the range base 10 in the word +0x168
                         W32(kGame + 0x174, kObjs + 0x20000);
                         W32(kObjs + 0x20000 + 0x364, 1u);
                         W32(kObjs + 0x20000 + 0x168, 10u);
#else
                         // Game_CountActiveSlots: a record of the game object's table with the check word, a positive +0x204 / +0x208 and a
                         // non-zero word in the table of self (+0x6A8, or +0x76C on eigou-1) indexed by the record's word +0x174
                         W32(kGame + 0x178, kObjs + 0x20000);
                         W32(kObjs + 0x20000 + L.flag, 1u);
                         W32(kObjs + 0x20000 + L.count, 1u);
                         W32(kObjs + 0x20000 + 0x174, 3u);
#if GA2_DISC_IS(EIGOU_1)
                         W32(kSelf + 0xC + 0x760 + 12, 1u);
#else
                         W32(kSelf + 0x8 + 0x6A0 + 12, 1u);
#endif
#endif
                     },
                     -1, 0});
        }
    } // namespace

    int runWt19Pick()
    {
        installArena();
        const int before = counters().failures;
        testPick();
        testScans();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt19Pick);
} // namespace tests
GA2_END_DISC_NS
