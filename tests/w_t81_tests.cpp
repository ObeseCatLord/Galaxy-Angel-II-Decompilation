// Art-free tests of the wave t81 natives (compiled once per disc): the text entry reset of a child C01896, the row slot layout
// C01220, the entry matrix transform C02352, the phase setter C06900 (zettai, mugen-2), the int tree find C06483, the 0x2a byte
// record copy C06647, the tree release C06334, the chain counting C06108 and sceSifAddCmdHandler C05854
// (src/game/w_t81_small.cpp, src/common/w_t81_small.cpp, src/sdk/w_t81_sif.cpp). Expected values are worked out from the
// instruction listings (dossiers) with models written in a different shape from the natives; callees run for real.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t81.h"
#include "ga2/field.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CtxGuard81
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard81()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t FB(float v) { return ::ga2::bitsOfFloat(v); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint64_t sext64(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
        R5900Context &beginCtx()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            c.r[31] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00123450u));
            return c;
        }
    }

    // ------------------------------------------------------------------------------------------------ C01896
    int runW81ResetTextOfChild()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kChild = 0x00810000u;
        beginCtx();
        // count 3: every entry (8 bytes from +0, flags at +4) keeps bits 24..30 only with bit 31 set; the scale float at
        // +0x1c10 goes to the word array at +0x1000; the count is copied to +0x1c0c
        for (int32_t count : {3, 0, -2})
        {
            std::memset(mem(kSelf), 0x31, 0x400);
            std::memset(mem(kChild), 0x5c, 0x2000);
            W32(kSelf + 0x164, kChild);
            W32(kChild + 0x1c08, static_cast<uint32_t>(count));
            W32(kChild + 0x1c10, 0x40490fdbu);
            const uint32_t flags[4] = {0x00000000u, 0x7fffffffu, 0x80123456u, 0x01020304u};
            for (uint32_t i = 0; i < 4; ++i)
                W32(kChild + i * 8u + 4u, flags[i]);
            const auto selfImage = snap(kSelf, 0x400);
            auto childImage = snap(kChild, 0x2000);
            Game_ResetTextEntriesOfChild_C01896(gptr<void>(kSelf));
            childImage[0x1c0c] = static_cast<uint8_t>(count);
            childImage[0x1c0d] = static_cast<uint8_t>(count >> 8);
            childImage[0x1c0e] = static_cast<uint8_t>(count >> 16);
            childImage[0x1c0f] = static_cast<uint8_t>(count >> 24);
            for (int32_t i = 0; i < count && i < 3; ++i)
            {
                const uint32_t f = (flags[i] & 0x00ffffffu) | 0x80000000u;
                std::memcpy(&childImage[static_cast<size_t>(i) * 8u + 4u], &f, 4);
                const uint32_t scale = 0x40490fdbu;
                std::memcpy(&childImage[0x1000u + static_cast<size_t>(i) * 4u], &scale, 4);
            }
            GA2T_CHECK(snap(kChild, 0x2000) == childImage);
            GA2T_CHECK(snap(kSelf, 0x400) == selfImage);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81ResetTextOfChild);

    // ------------------------------------------------------------------------------------------------ C01220
    int runW81LayoutRowSlots()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        // the listings: count word, float, array pointer offsets; record stride; the Y and X word offsets; the start, constant and
        // step floats
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 0x40u, kFloat = 0x48u, kArray = 0x58u, kStride = 0x7Cu, kY = 0x5Cu, kX = 0x58u;
        constexpr uint32_t kStartBits = 0x42CE0000u, kConstBits = 0x41B00000u, kStepBits = 0x42480000u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 0xE0u, kFloat = 0xE8u, kArray = 0xF8u, kStride = 0x8Cu, kY = 0x6Cu, kX = 0x68u;
        constexpr uint32_t kStartBits = 0x42BE0000u, kConstBits = 0x41700000u, kStepBits = 0x42380000u;
#else
        constexpr uint32_t kCount = 0xC0u, kFloat = 0xC8u, kArray = 0xD8u, kStride = 0x8Cu, kY = 0x6Cu, kX = 0x68u;
        constexpr uint32_t kStartBits = 0x42BE0000u, kConstBits = 0x41700000u, kStepBits = 0x42380000u;
#endif
        constexpr uint32_t kSelf = 0x00800000u, kRecords = 0x00810000u;
        beginCtx();
        const float offsets[] = {0.0f, 7.25f, -3.5f, 103.0f, 0.001f, 1.0e7f};
        const int32_t counts[] = {5, 1, 0, -1, INT32_MIN, 2};
        for (float offset : offsets)
            for (int32_t count : counts)
            {
                std::memset(mem(kSelf), 0x31, 0x400);
                std::memset(mem(kRecords), 0x6e, 0x1000);
                W32(kSelf + kCount, static_cast<uint32_t>(count));
                WF(kSelf + kFloat, offset);
                W32(kSelf + kArray, kRecords);
                auto records = snap(kRecords, 0x1000);
                const auto selfImage = snap(kSelf, 0x400);
                Game_LayoutRowSlots_C01220(gptr<void>(kSelf));
                float v = ::ga2::floatFromBits(kStartBits) - offset;
                for (int32_t i = 0; i < count && i < 5; ++i)
                {
                    const uint32_t y = FB(v);
                    std::memcpy(&records[static_cast<size_t>(i) * kStride + kY], &y, 4);
                    std::memcpy(&records[static_cast<size_t>(i) * kStride + kX], &kConstBits, 4);
                    v = v + ::ga2::floatFromBits(kStepBits);
                }
                GA2T_CHECK(snap(kRecords, 0x1000) == records);
                GA2T_CHECK(snap(kSelf, 0x400) == selfImage);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81LayoutRowSlots);

    // ------------------------------------------------------------------------------------------------ C02352
    int runW81TransformByEntryMatrix()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kOut = 0x00830000u;
        constexpr uint32_t kEntries = 0x00840000u, kMatrices = 0x00850000u;
        constexpr int kN = 6;
        R5900Context &cpu = beginCtx();
        Rng rng(0x81c0ffeeu);
        auto rnd = [&]() { return static_cast<float>(static_cast<int32_t>(rng.next() % 2001u) - 1000) / 8.0f; };
        float m[kN][16];
        float vec[kN][4];
        // entry i: count word +0x8c, matrix pointer +8 (matrix quadwords at +0x90.. of what it points at), vector at +0xd0
        const int32_t counts[kN] = {4, 0, 7, -3, 0, 0};
        auto build = [&]() {
            installArena();
            W32(kSelf + 8, kTable);
            for (int i = 0; i < kN; ++i)
            {
                const uint32_t entry = kEntries + 0x200u * static_cast<uint32_t>(i);
                const uint32_t matrix = kMatrices + 0x100u * static_cast<uint32_t>(i);
                W32(kTable + 4u * static_cast<uint32_t>(i), entry);
                W32(entry + 0x8c, static_cast<uint32_t>(counts[i]));
                W32(entry + 8, matrix);
                for (int k = 0; k < 16; ++k)
                    WF(matrix + 0x90u + 4u * static_cast<uint32_t>(k), m[i][k]);
                for (int k = 0; k < 4; ++k)
                    WF(entry + 0xd0u + 4u * static_cast<uint32_t>(k), vec[i][k]);
            }
            // the word before the table (index -1 as a positive 32 bit index): an entry with no count
            W32(kTable - 4u, kEntries + 0x200u * 8u);
            W32(kEntries + 0x200u * 8u + 0x8c, 0u);
        };
        for (int i = 0; i < kN; ++i)
        {
            for (int k = 0; k < 16; ++k)
                m[i][k] = rnd();
            for (int k = 0; k < 4; ++k)
                vec[i][k] = rnd();
        }
        struct Case
        {
            int64_t index;
            int expectEntry; // -1: not found
            int64_t expectResult;
        };
        const Case cases[] = {
            {5, 2, 2},                      // entries 5, 4 (zero counts), 3 (negative) skipped, 2 found
            {2, 2, 2},
            {3, 2, 2},
            {0, 0, 0},
            {1, 0, 0},                      // entry 1 is empty: on to entry 0
            {static_cast<int64_t>(0x100000000ll | 2), 2, 0x100000002ll},   // the low word picks the entry, the whole register returns
            {static_cast<int64_t>(0x100000000ll | 1), 0, 0},               // the next turn counts from the low word: 0
            {-1, -1, -1},
            {INT64_MIN, -1, -1},
            {0x00000000ffffffffll, -1, -1}, // positive 64 bit, low word -1: entry at table-4 is empty, then the index is negative
        };
        for (const Case &c : cases)
        {
            build();
            for (unsigned n = 4; n <= 9; ++n)
                cpu.vu0_vf[n] = _mm_set1_ps(static_cast<float>(n) + 0.25f);
            cpu.vu0_acc = _mm_set1_ps(77.5f);
            std::memset(mem(kOut - 0x20u), 0xee, 0x60);
            const auto outImage = snap(kOut - 0x20u, 0x60);
            const int64_t got = Game_TransformByEntryMatrix_C02352(gptr<void>(kSelf), gptr<void>(kOut), c.index);
            GA2T_CHECK(got == c.expectResult);
            auto lanes = [](__m128 v, const float f[4]) {
                uint32_t l[4];
                std::memcpy(l, &v, 16);
                return l[0] == FB(f[0]) && l[1] == FB(f[1]) && l[2] == FB(f[2]) && l[3] == FB(f[3]);
            };
            if (c.expectEntry < 0)
            {
                GA2T_CHECK(snap(kOut - 0x20u, 0x60) == outImage);
                for (unsigned n = 4; n <= 9; ++n)
                {
                    const float same[4] = {static_cast<float>(n) + 0.25f, static_cast<float>(n) + 0.25f,
                                           static_cast<float>(n) + 0.25f, static_cast<float>(n) + 0.25f};
                    GA2T_CHECK(lanes(cpu.vu0_vf[n], same));
                }
                const float accSame[4] = {77.5f, 77.5f, 77.5f, 77.5f};
                GA2T_CHECK(lanes(cpu.vu0_acc, accSame));
                continue;
            }
            const int e = c.expectEntry;
            // the listing's VU0 steps per lane: ACC = col0 * x, + col1 * y, + col2 * z, result = ACC + col3 * w
            float acc[4], res[4];
            for (int l = 0; l < 4; ++l)
            {
                float a = m[e][l] * vec[e][0];
                float t = m[e][4 + l] * vec[e][1];
                a = a + t;
                t = m[e][8 + l] * vec[e][2];
                a = a + t;
                acc[l] = a;
                t = m[e][12 + l] * vec[e][3];
                res[l] = a + t;
            }
            GA2T_CHECK(lanes(_mm_castsi128_ps(_mm_loadu_si128(reinterpret_cast<const __m128i *>(mem(kOut)))), res));
            GA2T_CHECK(snap(kOut - 0x20u, 0x20u) == std::vector<uint8_t>(outImage.begin(), outImage.begin() + 0x20));
            GA2T_CHECK(snap(kOut + 0x10u, 0x30u) == std::vector<uint8_t>(outImage.begin() + 0x30, outImage.end()));
            GA2T_CHECK(lanes(cpu.vu0_acc, acc));
            GA2T_CHECK(lanes(cpu.vu0_vf[9], res));
            for (int k = 0; k < 4; ++k)
                GA2T_CHECK(lanes(cpu.vu0_vf[4 + k], &m[e][4 * k]));
            GA2T_CHECK(lanes(cpu.vu0_vf[8], vec[e]));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81TransformByEntryMatrix);

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C06900
    int runW81SetPhaseAndVector()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kGame = 0x00810000u, kRecord = 0x00820000u;
        beginCtx();
        struct Case
        {
            uint32_t kind;
            uint32_t record; // the table word the listing's callee returns
            bool cleared;
        };
        const Case cases[] = {{3u, kRecord, true}, {3u, 0u, true}, {2u, kRecord, false}, {0x37u, kRecord, false}};
        for (const Case &c : cases)
            for (uint32_t phase : {1u, 0x80000001u})
            {
                installArena();
                ::ga2::at<uint32_t>(kData_Game_Ptr_C06900_t81) = kGame;
                std::memset(mem(kSelf), 0x77, 0x800);
                std::memset(mem(kRecord), 0x88, 0x1000);
                std::memset(mem(0), 0x99, 0x1000);
                W32(kSelf + 0x168, c.kind);
                W32(kGame + 0x544, 5u);
                W32(kGame + 0x174u + 5u * 4u, c.record);
                auto selfImage = snap(kSelf, 0x800);
                const auto recordImage = snap(kRecord, 0x1000);
                const auto lowImage = snap(0, 0x1000);
                Game_SetPhaseAndVector_C06900(gptr<void>(kSelf), phase, 1.5f, -2.25f, 3.125f);
                // the listing's stores; then Game_StepSceneState_C06889 (phase 1: state word +0x2f4 = 1, nothing else of self;
                // any other phase value selects no state and leaves it)
                auto put = [&](uint32_t off, uint32_t v) { std::memcpy(&selfImage[off], &v, 4); };
                put(0x2F8, phase);
                put(0x310, FB(1.5f));
                put(0x314, FB(-2.25f));
                put(0x318, FB(3.125f));
                put(0x5EC, 0u);
                put(0x1FC, 0u);
                put(0x304, 0u);
                put(0x2FC, 0u);
                if (phase == 1u)
                    put(0x2F4, 1u);
                GA2T_CHECK(snap(kSelf, 0x800) == selfImage);
                // the record's word +0x9b4 is cleared whether or not the record exists (record 0: the word at 0x9b4)
                auto recordExpect = recordImage;
                auto lowExpect = lowImage;
                if (c.cleared && c.record == kRecord)
                    std::memset(&recordExpect[0x9B4], 0, 4);
                if (c.cleared && c.record == 0u)
                    std::memset(&lowExpect[0x9B4], 0, 4);
                GA2T_CHECK(snap(kRecord, 0x1000) == recordExpect);
                GA2T_CHECK(snap(0, 0x1000) == lowExpect);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81SetPhaseAndVector);
#endif

    // ------------------------------------------------------------------------------------------------ C06483
    namespace
    {
        constexpr uint32_t kMapNodes = 0x00830000u, kMapHeader = 0x00820100u, kMapTree = 0x00820000u;
        uint32_t buildMap(const std::vector<int32_t> &keys, int lo, int hi)
        {
            if (lo >= hi)
                return 0;
            const int mid = (lo + hi) / 2;
            const uint32_t node = kMapNodes + static_cast<uint32_t>(mid) * 0x40u;
            std::memset(mem(node), 0, 0x40);
            W32(node + 0x10, static_cast<uint32_t>(keys[static_cast<size_t>(mid)]));
            W32(node + 8, buildMap(keys, lo, mid));
            W32(node + 0xC, buildMap(keys, mid + 1, hi));
            return node;
        }
    }
    int runW81IntMapFind()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        constexpr uint32_t kOut = 0x00840000u, kKey = 0x00840100u;
        beginCtx();
        std::vector<int32_t> keys = {-100, -5, 0, 7, 42, 1000, INT32_MIN, INT32_MAX, -1, 1, 13};
        std::sort(keys.begin(), keys.end());
        std::memset(mem(kMapTree), 0, 0x20);
        std::memset(mem(kMapHeader), 0, 0x20);
        W32(kMapTree + 4, kMapHeader);
        W32(kMapHeader + 4, buildMap(keys, 0, static_cast<int>(keys.size())));
        std::vector<int32_t> probes = keys;
        for (int32_t p : {-101, -6, -2, 2, 8, 43, 999, 1001, INT32_MIN + 1, INT32_MAX - 1, 12, 14})
            probes.push_back(p);
        for (int32_t p : probes)
        {
            W32(kKey, static_cast<uint32_t>(p));
            uint32_t want = kMapHeader;
            for (size_t i = 0; i < keys.size(); ++i)
                if (keys[i] == p)
                    want = kMapNodes + static_cast<uint32_t>(i) * 0x40u;
            for (uint64_t out : {uint64_t{kOut}, uint64_t{0x1234567800000000ull | kOut}})
            {
                W32(kOut, 0xDEADBEEFu);
                W32(kOut + 4, 0xCAFEF00Du);
                GA2T_CHECK(Game_IntMapFindNode_C06483(out, gptr<void>(kMapTree), gptr<const int32_t>(kKey)) == out);
                GA2T_CHECK(R32(kOut) == want);
                GA2T_CHECK(R32(kOut + 4) == 0xCAFEF00Du);
            }
        }
        // an empty tree: the header
        W32(kMapHeader + 4, 0u);
        W32(kOut, 0xDEADBEEFu);
        GA2T_CHECK(Game_IntMapFindNode_C06483(kOut, gptr<void>(kMapTree), gptr<const int32_t>(kKey)) == kOut);
        GA2T_CHECK(R32(kOut) == kMapHeader);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81IntMapFind);

    // ------------------------------------------------------------------------------------------------ C06647
    int runW81UninitCopyRecords42()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        constexpr uint32_t kBase = 0x00800000u, kSize = 0x1000u;
        beginCtx();
        struct Case
        {
            uint64_t first;
            uint32_t count;
            uint64_t dest;
        };
        const Case cases[] = {
            {kBase + 0x100u, 3, kBase + 0x400u},
            {kBase + 0x100u, 2, kBase + 0x110u},          // the destination overlaps the source bytes read in the second phase
            {kBase + 0x100u, 2, kBase + 0x0F0u},
            {kBase + 0x101u, 2, kBase + 0x503u},          // unaligned
            {kBase + 0x100u, 0, kBase + 0x400u},          // nothing to copy
            {kBase + 0x100u, 0, 0xAAAABBBB00800400ull},   // ... the destination register comes back unchanged
            {kBase + 0x100u, 0, 0u},
            {kBase + 0x100u, 1, 0u},                      // a destination of exactly 0 is skipped but still advances
            {kBase + 0x100u, 1, 0x100800400ull},          // upper bits only: not null, the low word addresses, the cursor is canonical
        };
        for (const Case &c : cases)
        {
            installArena();
            Rng rng(0x6647u + c.count);
            for (uint32_t i = 0; i < kSize; ++i)
                *mem(kBase + i) = static_cast<uint8_t>(rng.next());
            std::vector<uint8_t> ref = snap(kBase, kSize);
            const auto low = snap(0, 0x200);
            // the reference: per record 32 bytes read, then written; then 8 + 2 bytes read, then written
            uint64_t cursor = c.dest;
            uint32_t src = static_cast<uint32_t>(c.first);
            for (uint32_t i = 0; i < c.count; ++i)
            {
                if (cursor != 0)
                {
                    const uint32_t to = static_cast<uint32_t>(cursor);
                    std::vector<uint8_t> head(ref.begin() + (src - kBase), ref.begin() + (src - kBase) + 0x20);
                    std::copy(head.begin(), head.end(), ref.begin() + (to - kBase));
                    std::vector<uint8_t> tail(ref.begin() + (src - kBase) + 0x20, ref.begin() + (src - kBase) + 0x2A);
                    std::copy(tail.begin(), tail.end(), ref.begin() + (to - kBase) + 0x20);
                }
                cursor = sext64(static_cast<uint32_t>(cursor) + 0x2Au);
                src += 0x2Au;
            }
            const uint64_t expectedReturn = c.count == 0 ? c.dest : cursor;
            const uint64_t last = c.first + 0x2Au * c.count;
            const uint64_t got = Common_UninitCopyRecords42_C06647(c.first, last, c.dest);
            GA2T_CHECK(got == expectedReturn);
            GA2T_CHECK(snap(kBase, kSize) == ref);
            GA2T_CHECK(snap(0, 0x200) == low);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81UninitCopyRecords42);

    // ------------------------------------------------------------------------------------------------ C06334
    int runW81ReleaseTreeNodes()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr int kNodes = 9;
        // shape: node i has left / right child indices (-1 = none); node 0 is the root
        // 0: left 1, right 2; 1: left 3, right 4; 2: right 6; 3: right 7; 4: left 5, right 8
        const int left[kNodes] = {1, 3, -1, -1, 5, -1, -1, -1, -1};
        const int rightFixed[kNodes] = {2, 4, 6, 7, 8, -1, -1, -1, -1};
        uint32_t nodes[kNodes];
        auto build = [&]() {
            env.reseed();
            for (int i = 0; i < kNodes; ++i)
                nodes[i] = t57env::allocate57(0x60u + 0x10u * static_cast<uint32_t>(i)).addr;
            for (int i = 0; i < kNodes; ++i)
            {
                std::memset(mem(nodes[i]), 0x77, 0x60);
                W32(nodes[i] + 8, left[i] < 0 ? 0u : nodes[left[i]]);
                W32(nodes[i] + 0xC, rightFixed[i] < 0 ? 0u : nodes[rightFixed[i]]);
            }
        };
        for (uint64_t heapWord : {uint64_t{0}, uint64_t{0xFEDCBA9876543210ull}})
        {
            for (int mode = 0; mode < 2; ++mode)
            {
                build();
                const uint64_t rootArg = mode == 0 ? uint64_t{nodes[0]} : (0x5500000000000000ull | nodes[0]);
                Common_ReleaseTreeNodes_C06334(heapWord, rootArg);
                const auto gotHeap = t57env::heapImage57();
                // the oracle: reverse in-order (right subtree, node, left subtree) with an explicit stack; each node's bytes +0x51
                // and +0x10 are cleared and the node released on the default heap (repalloc.h, line 0x86)
                build();
                std::vector<uint32_t> stack;
                uint32_t cursor = nodes[0];
                while (cursor != 0u || !stack.empty())
                {
                    while (cursor != 0u)
                    {
                        stack.push_back(cursor);
                        cursor = R32(cursor + 0xC);
                    }
                    cursor = stack.back();
                    stack.pop_back();
                    const uint32_t next = R32(cursor + 8);
                    *mem(cursor + 0x51) = 0;
                    *mem(cursor + 0x10) = 0;
                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(cursor), kData_File_Repalloc_2dee68, 0x86u);
                    cursor = next;
                }
                GA2T_CHECK(t57env::heapImage57() == gotHeap);
            }
        }
        // no tree: nothing is touched
        {
            env.reseed();
            const auto image = t57env::heapImage57();
            Common_ReleaseTreeNodes_C06334(0x1234u, 0u);
            GA2T_CHECK(t57env::heapImage57() == image);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81ReleaseTreeNodes);

    // ------------------------------------------------------------------------------------------------ C06108
    int runW81CountChainObjects()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kCounter = 0x00800F00u, kObjects = 0x00810000u;
        beginCtx();
        // entry idx (0xc bytes from +0x30) holds the link of the first object (its word +0x1c); an object's word +0x1c holds the
        // link of the next one (0 ends the chain). Entries -1 .. 5 have chains of 2, 3, 0 (null link), 1, 4, 0, 2 objects.
        const int lengths[7] = {2, 3, 0, 1, 4, 0, 2};
        auto build = [&]() {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            c.r[31] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00123450u));
            uint32_t next = kObjects;
            for (int e = 0; e < 7; ++e)
            {
                const int idx = e - 1;
                uint32_t first = 0;
                uint32_t previous = 0;
                for (int k = 0; k < lengths[e]; ++k)
                {
                    const uint32_t object = next;
                    next += 0x100u;
                    if (previous != 0u)
                        W32(previous + 0x1c, object + 0x1c);
                    else
                        first = object;
                    previous = object;
                }
                W32(kSelf + 0x30u + static_cast<uint32_t>(idx) * 0xCu, first == 0u ? 0u : first + 0x1cu);
            }
            W32(kCounter, 1000u);
        };
        struct Case
        {
            int64_t first, last;
        };
        const Case cases[] = {{0, 6}, {-1, 6}, {2, 5}, {4, 4}, {5, 2}, {-1, 0}, {3, 4},
                              {0x100000001ll, 3}};                 // greater than last as whole registers: nothing runs
        for (const Case &c : cases)
        {
            build();
            int total = 0;
            for (int64_t i = c.first; i < c.last; ++i)
                total += lengths[i + 1];
            const auto selfImage = snap(kSelf, 0x100);
            Common_CountChainObjects_C06108(gptr<void>(kSelf), gptr<void>(kCounter), c.first, c.last);
            GA2T_CHECK(R32(kCounter) == 1000u + static_cast<uint32_t>(total));
            GA2T_CHECK(snap(kSelf, 0x100) == selfImage);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81CountChainObjects);

    // ------------------------------------------------------------------------------------------------ C05854
    int runW81SifAddCmdHandler()
    {
        CtxGuard81 guard;
        const int before = counters().failures;
        constexpr uint32_t kSys = 0x00900000u, kUser = 0x00901000u, kGp = 0x007a1234u;
        R5900Context &cpu = beginCtx();
        struct Case
        {
            int64_t cmd;
            bool system;
            uint32_t offset; // the entry offset of the listing: the low 32 bits of index * 12
        };
        const Case cases[] = {
            {5, false, 60},
            {0, false, 0},
            {static_cast<int64_t>(0x8000000000000005ull), true, 60},
            {-1, true, 0xFFFFFFF4u},                           // index 0x7fffffff * 12 modulo 2^32
            {static_cast<int64_t>(0xFFFFFFFF80000000ull), true, 0},
            {0x0000000080000001ll, false, 12},                 // a positive 64 bit value: the user table, 0x80000001 * 12 modulo 2^32
            {0x40000001ll, false, 12},               // 0x40000001 * 12 = 0x3_0000000C: the low 32 bits are 12
            {0x7FFFFFFFll, false, 0xFFFFFFF4u},
        };
        for (const Case &c : cases)
        {
            installArena();
            cpu.r[28] = _mm_cvtsi64_si128(static_cast<int64_t>(kGp));
            ::ga2::at<uint32_t>(kData_SifCmdTableSys_t81) = kSys;
            ::ga2::at<uint32_t>(kData_SifCmdTableUser_t81) = kUser;
            std::memset(mem(kSys - 0x100u), 0x5a, 0x200);
            std::memset(mem(kUser - 0x100u), 0x5a, 0x200);
            auto sysImage = snap(kSys - 0x100u, 0x200);
            auto userImage = snap(kUser - 0x100u, 0x200);
            sceSifAddCmdHandler(c.cmd, 0x00123400u, 0x00ab5600u);
            auto &image = c.system ? sysImage : userImage;
            const uint32_t table = c.system ? kSys : kUser;
            const uint32_t entry = table + c.offset;
            auto put = [&](uint32_t address, uint32_t v) {
                std::memcpy(&image[address - (table - 0x100u)], &v, 4);
            };
            put(entry + 0, 0x00123400u);
            put(entry + 4, 0x00ab5600u);
            put(entry + 8, kGp);
            GA2T_CHECK(snap(kSys - 0x100u, 0x200) == sysImage);
            GA2T_CHECK(snap(kUser - 0x100u, 0x200) == userImage);
        }
        // the table pointer is read again after the handler and data stores: the entry of index 3 of the system table is the
        // pointer word itself, so the handler becomes the new table and the gp lands in it
        {
            installArena();
            cpu.r[28] = _mm_cvtsi64_si128(static_cast<int64_t>(kGp));
            ::ga2::at<uint32_t>(kData_SifCmdTableSys_t81) = kData_SifCmdTableSys_t81 - 36u;
            constexpr uint32_t kNewTable = 0x00a00000u;
            sceSifAddCmdHandler(static_cast<int64_t>(0x8000000000000003ull), kNewTable, 0x00ab5600u);
            GA2T_CHECK(R32(kData_SifCmdTableSys_t81) == kNewTable);
            GA2T_CHECK(R32(kData_SifCmdTableSys_t81 + 4) == 0x00ab5600u);
            GA2T_CHECK(R32(kNewTable + 36u + 8u) == kGp);
            GA2T_CHECK(R32(kData_SifCmdTableSys_t81 - 36u + 36u + 8u) != kGp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW81SifAddCmdHandler);
} // namespace tests
GA2_END_DISC_NS
