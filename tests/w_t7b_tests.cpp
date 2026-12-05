// Art-free tests of the wave t7 natives that walk the holder object's tables (compiled once per disc): the table fill, the
// stream seek, the entry counter, the nearest-entry search (both copies), the Cg list blend and angle steps. Per-disc offsets
// and callee choices are taken from each disc's instruction listing; expected values come from models written here.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t7.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;
        constexpr uint32_t kHolder = 0x00840000u;
        constexpr uint32_t kEntries = 0x00900000u; // entry i at kEntries + 0x400 * i
        constexpr uint32_t kStack = 0x00f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }
        void setup()
        {
            beginCtx();
            installArena();
            W32(kData_Word_2e8fbc, kHolder);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr bool kFamA = true;
#else
        constexpr bool kFamA = false;
#endif

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        // C02209 (mugen-1, eigou-1, eigou-2)
        void testFillIndexTable()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kSlots = 0xB24, kFill = 0x504;
#else
            constexpr uint32_t kSlots = 0xA1C, kFill = 0x464;
#endif
            const uint32_t kTable = kData_Table_2fe718;
            struct Case { int32_t count; uint32_t flags; };
            const Case cases[] = {{0, 0}, {1, 0}, {2, 0}, {5, 0x1000}, {0x80, 0xffffefffu}, {0xff, 0x1234}, {0x100, 0x1000}, {0x200, 0},
                                  {-5, 0}, {-5, 0x1000}, {3, 0x80001000u}};
            for (const Case &c : cases)
            {
                setup();
                for (uint32_t t = 0; t < 0x400; ++t)
                    mem(kTable - 0x20 + t)[0] = static_cast<uint8_t>(t * 37u + 11u);
                const uint32_t P = kObj + 0x2000;
                const int32_t idx = 3;
                W32(kObj + 4u * idx + kSlots, P);
                for (uint32_t i = 0; i < 256; ++i)
                    W32(P + i * 4, 0xdeadbeefu);
                W32(P - 4, 0x11111111u);
                W32(P + 0x400, 0x22222222u);
                W32(kHolder + kFill, 0x12345678u);
                Game_FillIndexTable(gptr<void>(kObj), idx, c.count, c.flags);
                // model
                uint32_t e[256];
                for (uint32_t i = 0; i < 256; ++i)
                    e[i] = 0xdeadbeefu;
                e[0] = 0;
                const uint32_t fill = (c.flags & 0x1000u) ? 0x12345678u : 0x8016ffffu;
                for (int32_t t = 1; t < c.count; ++t)
                    e[mem(kTable + static_cast<uint32_t>(t))[0]] = 0x80000060u;
                for (int32_t t = c.count; c.count < 0x100 && t < 0x100; ++t)
                    e[mem(kTable + static_cast<uint32_t>(t))[0]] = fill;
                bool same = true;
                for (uint32_t i = 0; i < 256; ++i)
                    same = same && R32(P + i * 4) == e[i];
                GA2T_CHECK(same);
                GA2T_CHECK(R32(P - 4) == 0x11111111u && R32(P + 0x400) == 0x22222222u);
                GA2T_CHECK(R32(kObj + 4u * idx + kSlots) == P);
            }
        }

        // C02788 (mugen-1, eigou-1, eigou-2)
        void testSeekStream()
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kIdx = 0x5FC, kA = 0x3EC, kB = 0x208;
#else
            constexpr uint32_t kIdx = 0x554, kA = 0x3BC, kB = 0x204;
#endif
            const uint32_t self = kObj, inner = kObj + 0x100, blk = kObj + 0x200;
            const uint32_t eA = kEntries, eB = kEntries + 0x400; // entries
            struct Case { int8_t r; int32_t n; uint32_t a; int32_t b; bool seek; };
            const Case cases[] = {
                {3, 0, 0, 5, true},          // r >= 0: entry 3 lacks word A
                {3, 0, 7, 0, true},          // B not positive
                {3, 0, 7, -2, true},
                {3, 0, 7, 1, false},         // both set
                {0, 0, 0x80000000u, 0x7fffffff, false},
                {-1, 2, 0, 5, true},         // r < 0, n = 2 -> entry 2
                {-1, 2, 7, 1, false},
                {-128, 1, 7, 0, true},
                {-1, 0, 0, 0, false},        // n <= 0: no entry
                {-1, -4, 0, 0, false},
            };
            for (const Case &c : cases)
            {
                setup();
                W32(self, inner);
                W32(inner + 8, blk);
                W32(inner + 4, 0x1000u);
                W32(inner + 0x10, 0x77u);
                mem(blk + 2)[0] = static_cast<uint8_t>(c.r);
                W32(blk + 4, 0x44u);
                W32(kHolder + kIdx, static_cast<uint32_t>(c.n));
                const int32_t which = c.r >= 0 ? c.r : c.n;
                // the word at +0x178 + 4 * which names the entry (the index word of a negative r is the entry number)
                for (int32_t i = 0; i < 4; ++i)
                    W32(kHolder + 0x178 + 4u * i, 0);
                if (which >= 0 && which < 4)
                    W32(kHolder + 0x178 + 4u * which, eA);
                if (c.r >= 0 && c.r < 4)
                    W32(kHolder + 0x178 + 4u * c.r, eA);
                W32(eA + kA, c.a);
                W32(eA + kB, static_cast<uint32_t>(c.b));
                (void)eB;
                const int32_t ret = Game_SeekStreamForEntry(gptr<void>(self));
                GA2T_CHECK(ret == 0);
                if (c.r >= 0 && c.r >= 4)
                    continue; // not in the table: no entry
                const bool hasEntry = c.r >= 0 || c.n > 0;
                if (hasEntry && c.seek)
                {
                    GA2T_CHECK(R32(inner + 0x10) == 0u && R32(inner + 8) == 0x1000u + 0x44u);
                }
                else
                {
                    GA2T_CHECK(R32(inner + 0x10) == 0x77u && R32(inner + 8) == blk);
                }
            }
            // an empty slot (entry 0) does nothing
            setup();
            W32(self, inner); W32(inner + 8, blk); W32(inner + 4, 0x1000u); W32(inner + 0x10, 0x77u);
            mem(blk + 2)[0] = 1;
            Game_SeekStreamForEntry(gptr<void>(self));
            GA2T_CHECK(R32(inner + 0x10) == 0x77u && R32(inner + 8) == blk);
        }
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        // C06809 (zettai, mugen-2): Game_RangeBaseOfWord168 values 10 (10..49), 0x32 (50), 0x33 (51..56)
        void testCountEntries()
        {
            const uint32_t self = kObj;
            struct E { uint32_t w364; uint32_t w168; };
            // 120 entries: pattern by index
            auto make = [&](int total) {
                setup();
                for (int i = 0; i < total; ++i)
                {
                    const uint32_t en = kEntries + 0x400u * i;
                    const uint32_t kinds[] = {10u, 25u, 50u, 51u, 56u, 57u, 0u, 3u, 65u, 49u, 9u};
                    W32(en + 0x168, kinds[i % 11]);
                    W32(en + 0x364, (i % 7 == 3) ? 0u : 1u);
                    W32(kHolder + 0x174 + 4u * i, (i % 13 == 5) ? 0u : en);
                }
            };
            for (uint32_t mode : {0u, 1u})
            {
                for (int total : {0, 5, 80, 120})
                {
                    make(total);
                    W32(self + 0x54C, mode);
                    // model: the first 80 entries of the table
                    int count = 0;
                    for (int i = 0; i < 80; ++i)
                    {
                        const uint32_t en = R32(kHolder + 0x174 + 4u * i);
                        if (en != 0 && R32(en + 0x364) != 0)
                        {
                            const uint32_t v = R32(en + 0x168);
                            if (mode == 0)
                                count += (v >= 10 && v <= 49) ? 1 : 0;
                            else
                                count += (v == 50 || (v >= 51 && v <= 56)) ? 1 : 0;
                        }
                    }
                    GA2T_CHECK(Game_CountEntriesOfRange(gptr<void>(self)) == count);
                }
            }
            // a table of only counted entries in mode 1: exactly the first 80 are examined
            setup();
            for (int i = 0; i < 100; ++i)
            {
                const uint32_t en = kEntries + 0x400u * i;
                W32(en + 0x168, 50u);
                W32(en + 0x364, 1u);
                W32(kHolder + 0x174 + 4u * i, en);
            }
            W32(self + 0x54C, 1);
            GA2T_CHECK(Game_CountEntriesOfRange(gptr<void>(self)) == 80);
        }

        // C07028 (zettai, mugen-2)
        void testCgListBlend()
        {
            struct S { int32_t state; };
            const uint32_t self = kObj, list = self + 0x60, arr = kObj + 0x1000, obj = kObj + 0x1100;
            for (int32_t state : {0, 1, 2, 3, 4, -1, 0x100, INT32_MIN})
            {
                for (uint32_t t0 : {0x3d4ccccdu, 0x3e000000u, 0x3e800000u, 0x00000000u})
                {
                    setup();
                    W32(kHolder + 0x448, static_cast<uint32_t>(state));
                    W32(list + 4, arr); W32(list + 8, arr + 4); W32(arr, obj);
                    W32(list + 0x10, 0); W32(list + 0x1c, state == 3 ? 0u : 1u);
                    W32(obj + 8, 0);
                    W32(obj + 0x10, state == 3 ? 0u : 0x20000000u);
                    W32(self + 0x84, t0);
                    const float dt = 0.125f;
                    Game_StepCgListByState(gptr<void>(self), dt);
                    uint32_t expT = t0;
                    bool vis = true; // bit 29 of the object after the call
                    switch (state)
                    {
                    case 0: expT = 0; vis = false; break;
                    case 1: case 2: vis = false; break;
                    case 3:
                    {
                        float t = fromBits(t0) + dt;
                        expT = bitsOf(t);
                        if (0.25f <= t)
                            expT = 0x3e800000u;
                        vis = true;
                        break;
                    }
                    default: vis = true; break; // nothing: the object keeps its flag (set above)
                    }
                    GA2T_CHECK(R32(self + 0x84) == expT);
                    if (state == 3)
                        GA2T_CHECK((R32(obj + 0x10) & 0x20000000u) != 0 && (R32(list + 0x1c) & 1u) == 1u);
                    else if (state == 0 || state == 1 || state == 2)
                        GA2T_CHECK((R32(obj + 0x10) & 0x20000000u) == 0 && (R32(list + 0x1c) & 1u) == 0u);
                    else
                        GA2T_CHECK(R32(obj + 0x10) == 0x20000000u && R32(list + 0x1c) == 1u);
                    (void)vis;
                }
            }
        }
#endif

        // C02560 / C02561: the nearest entry to (320, 240)
        void testNearest()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kA = 0x364, kB = 0x1D0, kX = 0x1A0, kY = 0x1A4, kTab = 0x174;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kA = 0x3EC, kB = 0x208, kX = 0x1B0, kY = 0x1B4, kTab = 0x178, kBound = 0x308;
#else
            constexpr uint32_t kA = 0x3BC, kB = 0x204, kX = 0x1B0, kY = 0x1B4, kTab = 0x178, kBound = 0x2B8;
#endif
            struct Ent { float x, y; uint32_t a; int32_t b; };
            // entry i: distance squared from (320, 240); several qualify
            const Ent ents[] = {
                {320.0f + 40.0f, 240.0f, 1, 1},   // 1600
                {320.0f + 30.0f, 240.0f + 20.0f, 1, 1}, // 1300
                {320.0f, 240.0f + 10.0f, 0, 1},   // nearest but word A is 0
                {320.0f, 240.0f + 12.0f, 1, 0},   // nearest but word B is 0
                {320.0f, 240.0f - 12.0f, 1, -3},  // B negative
                {320.0f + 48.0f, 240.0f, 1, 1},   // exactly 2304: excluded
                {320.0f - 5.0f, 240.0f + 5.0f, 1, 2},   // 50: the best
                {320.0f + 5.0f, 240.0f - 5.0f, 1, 2},   // 50: a tie, not better
                {320.0f, 240.0f, 1, 1},           // 0, past the bound on non-A discs when the bound is 6
            };
            constexpr int kN = static_cast<int>(sizeof(ents) / sizeof(ents[0]));
            for (int variant = 0; variant < 2; ++variant)
            {
                for (int bound : {-1, 0, 1, 5, 6, 7, 8, 100})
                {
                    setup();
                    for (int i = 0; i < kN; ++i)
                    {
                        const uint32_t en = kEntries + 0x400u * i;
                        W32(en + kA, ents[i].a);
                        W32(en + kB, static_cast<uint32_t>(ents[i].b));
                        WF(en + kX, ents[i].x);
                        WF(en + kY, ents[i].y);
                        W32(kHolder + kTab + 4u * i, en);
                    }
                    const uint32_t self = kObj;
                    W32(self + 0x28, 0xaaaaaaaau);
                    W32(self + 0x2C, 0xbbbbbbbbu);
                    // the entries the discs' loops examine
                    int examined;
                    if (kFamA)
                        examined = 0x50;
                    else
                    {
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
                        W32(kHolder + kBound, static_cast<uint32_t>(bound));
#endif
                        examined = bound < 0 ? 0 : bound + 1;
                    }
                    if (kFamA && bound != 100)
                        continue; // the bound does not exist there: one run
                    float best = 2304.0f;
                    uint32_t winner = 0;
                    for (int i = 0; i < kN && i < examined; ++i)
                    {
                        if (ents[i].a == 0 || !(ents[i].b > 0))
                            continue;
                        const float dx = ents[i].x - 320.0f, dy = ents[i].y - 240.0f;
                        const float d = dx * dx + dy * dy;
                        if (d < best)
                        {
                            best = d;
                            winner = kEntries + 0x400u * i;
                        }
                    }
                    if (variant == 0)
                    {
                        Game_FindNearestEntryToCenter(gptr<void>(kObj));
                        GA2T_CHECK(R32(self + 0x28) == winner);
                        GA2T_CHECK(R32(self + 0x2C) == 0xbbbbbbbbu);
                    }
                    else
                    {
                        Game_FindNearestEntryToCenterB(gptr<void>(kObj));
                        GA2T_CHECK(R32(self + 0x2C) == winner);
                        GA2T_CHECK(R32(self + 0x28) == 0xaaaaaaaau);
                    }
                }
            }
        }

        // C02595
        void testCgListAngle()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kState = 0x448;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0x4F0;
#else
            constexpr uint32_t kState = 0x450;
#endif
            const uint32_t self = kObj, list = self + 0x60, arr = kObj + 0x1000, obj = kObj + 0x1100;
            auto build = [&](uint32_t state, uint32_t vis, float angle) {
                setup();
                W32(kHolder + kState, state);
                W32(list + 4, arr); W32(list + 8, arr + 4); W32(arr, obj);
                W32(list + 0x10, 0); W32(list + 0x1c, 1u); WF(list + 0x14, 10.0f); WF(list + 0x18, 20.0f);
                W32(obj + 8, 0);
                W32(obj + 0x10, 0x20000000u);
                W32(self + 0x84, vis);
                W32(self + 0x94, 0);
                WF(self + 0x88, 100.0f); WF(self + 0x8C, 200.0f);
                WF(self + 0x90, angle);
                WF(obj + 0x3c, -1.0f); WF(obj + 0x40, -2.0f); WF(obj + 0x5c, -3.0f);
            };
            // hidden state: the list is hidden and nothing else changes
            for (uint32_t st : {1u, 0x80000000u, 0x100u})
            {
                build(st, 1, 2.0f);
                Game_StepCgListAngle(gptr<void>(self), 0.5f);
                GA2T_CHECK((R32(list + 0x1c) & 1u) == 0u && (R32(obj + 0x10) & 0x20000000u) == 0u);
                GA2T_CHECK(RF(self + 0x90) == 2.0f && RF(obj + 0x5c) == -3.0f && RF(obj + 0x3c) == -1.0f);
            }
            // active state
            const float angles[] = {0.0f, 2.0f, -2.0f, 3.0f, -3.0f, 6.0f, -6.5f, 100.0f, 0.001f};
            const float dts[] = {0.0f, 0.1f, 1.0f, -1.0f, 2.0f, 4.0f, -4.0f, 50.0f};
            for (float a : angles)
            {
                for (float dt : dts)
                {
                    for (uint32_t vis : {0u, 1u, 0x80000000u})
                    {
                        build(0, vis, a);
                        Game_StepCgListAngle(gptr<void>(self), dt);
                        // the model, step by step with the original's constants
                        const float twoPi = fromBits(0x40C90FDAu), halfPi = fromBits(0x3FC90FDAu);
                        const float pi = fromBits(0x40490FDAu), negPi = fromBits(0xC0490FDAu);
                        float q = (a + dt * halfPi) / twoPi;
                        // modf of a float (exact in float): fractional part with the sign of q
                        float whole = static_cast<float>(static_cast<long long>(q));
                        float frac = q - whole;
                        if (frac == 0.0f)
                            frac = (bitsOf(q) >> 31) ? -0.0f : 0.0f; // modff: a signed zero fraction
                        float r = frac * twoPi;
                        if (pi < r)
                            r = r - twoPi;
                        else if (r <= negPi)
                            r = r + twoPi;
                        GA2T_CHECK(bitsOf(RF(self + 0x90)) == bitsOf(r));
                        GA2T_CHECK(bitsOf(RF(obj + 0x5c)) == bitsOf(r));
                        GA2T_CHECK(RF(obj + 0x54) == 0.0f && RF(obj + 0x58) == 0.0f);
                        GA2T_CHECK(RF(obj + 0x3c) == 100.0f - 10.0f && RF(obj + 0x40) == 200.0f - 20.0f);
                        GA2T_CHECK(((R32(obj + 0x10) >> 29) & 1u) == (vis != 0 ? 1u : 0u));
                        GA2T_CHECK((R32(list + 0x1c) & 1u) == (vis != 0 ? 1u : 0u));
                    }
                }
            }
        }
    } // namespace

    int runWt7Tables()
    {
        const int before = counters().failures;
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        testFillIndexTable();
        testSeekStream();
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testCountEntries();
        testCgListBlend();
#endif
        testNearest();
        testCgListAngle();
        Game_EmptyFn6880();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt7Tables);
} // namespace tests
GA2_END_DISC_NS
