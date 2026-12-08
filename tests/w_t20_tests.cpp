// Art-free tests of wave t20 (compiled once per disc): the event handlers that clear program words, the flag-bit setters,
// the byte-table setters, the record initialisers, the two Cg users and the two constructors, on synthetic guest memory.
// Expected values are written out from the instruction listings (not by calling the function twice); the per-disc data
// addresses are the lui + displacement sums of each disc's listing, which also checks the generated data header.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t20.h"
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
        constexpr uint32_t kObj = 0x00c00000u;
        constexpr uint32_t kAux = 0x00d00000u;
        constexpr uint32_t kBuf = 0x00e00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t R8(uint32_t a) { return *mem(a); }
        void fill(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        bool allEqual(uint32_t a, uint32_t bytes, uint8_t v)
        {
            for (uint32_t i = 0; i < bytes; ++i)
                if (mem(a)[i] != v)
                    return false;
            return true;
        }

        constexpr uint32_t hi(uint32_t lui, int32_t off) { return (lui << 16) + static_cast<uint32_t>(off); }

        constexpr int kDisc =
#if GA2_DISC_IS(ZETTAI)
            0;
#elif GA2_DISC_IS(MUGEN_1)
            1;
#elif GA2_DISC_IS(MUGEN_2)
            2;
#elif GA2_DISC_IS(EIGOU_1)
            3;
#else
            4;
#endif

        struct EventRow
        {
            void (*fn)(int64_t, int64_t);
            uint32_t addr[5]; // zettai, mugen-1, mugen-2, eigou-1, eigou-2: lui + displacement of the sw in each listing
        };

        const EventRow kEvents[] = {
        {Game_ClearWordOnEvent1FFFF_7eb380, {hi(0x7F, -0x4C80), hi(0x51, -0x7138), hi(0x7F, -0x3000), hi(0x51, 0x7748), hi(0x51, -0x5CB8)}}, // C00987
        {Game_ClearWordOnEvent1FFFF_7eb388, {hi(0x7F, -0x4C78), hi(0x51, -0x7130), hi(0x7F, -0x2FF8), hi(0x51, 0x7750), hi(0x51, -0x5CB0)}}, // C00993
        {Game_ClearWordOnEvent1FFFF_7eb390, {hi(0x7F, -0x4C70), hi(0x51, -0x7128), hi(0x7F, -0x2FF0), hi(0x51, 0x7758), hi(0x51, -0x5CA8)}}, // C01014
        {Game_ClearWordOnEvent1FFFF_7eb398, {hi(0x7F, -0x4C68), hi(0x51, -0x7120), hi(0x7F, -0x2FE8), hi(0x51, 0x7760), hi(0x51, -0x5CA0)}}, // C01048
        {Game_ClearWordOnEvent1FFFF_7eb3a0, {hi(0x7F, -0x4C60), hi(0x51, -0x7118), hi(0x7F, -0x2FE0), hi(0x51, 0x7768), hi(0x51, -0x5C98)}}, // C01156
        {Game_ClearWordOnEvent1FFFF_7eb3b8, {hi(0x7F, -0x4C48), hi(0x51, -0x7100), hi(0x7F, -0x2FC8), hi(0x51, 0x7780), hi(0x51, -0x5C80)}}, // C01288
        {Game_ClearWordOnEvent1FFFF_7eb3c0, {hi(0x7F, -0x4C40), hi(0x51, -0x70F8), hi(0x7F, -0x2FC0), hi(0x51, 0x7788), hi(0x51, -0x5C78)}}, // C01325
        {Game_ClearWordOnEvent1FFFF_7eb3c8, {hi(0x7F, -0x4C38), hi(0x51, -0x70F0), hi(0x7F, -0x2FB8), hi(0x51, 0x7790), hi(0x51, -0x5C70)}}, // C01357
        {Game_ClearWordOnEvent1FFFF_7eb3d0, {hi(0x7F, -0x4C30), hi(0x51, -0x70E8), hi(0x7F, -0x2FB0), hi(0x51, 0x7798), hi(0x51, -0x5C68)}}, // C01420
        {Game_ClearWordOnEvent1FFFF_7eb3d8, {hi(0x7F, -0x4C28), hi(0x51, -0x70D8), hi(0x7F, -0x2FA0), hi(0x51, 0x77A8), hi(0x51, -0x5C58)}}, // C01459
        {Game_ClearWordOnEvent1FFFF_7eb3e0, {hi(0x7F, -0x4C20), hi(0x51, -0x70D0), hi(0x7F, -0x2F98), hi(0x51, 0x77B0), hi(0x51, -0x5C50)}}, // C01466
        {Game_ClearWordOnEvent1FFFF_7eb3e8, {hi(0x7F, -0x4C18), hi(0x51, -0x70C8), hi(0x7F, -0x2F90), hi(0x51, 0x77B8), hi(0x51, -0x5C48)}}, // C01476
        {Game_ClearWordOnEvent1FFFF_7eb3f0, {hi(0x7F, -0x4C10), hi(0x51, -0x70C0), hi(0x7F, -0x2F88), hi(0x51, 0x77C0), hi(0x51, -0x5C40)}}, // C01512
        {Game_ClearWordOnEvent1FFFF_7eb3f8, {hi(0x7F, -0x4C08), hi(0x51, -0x70B8), hi(0x7F, -0x2F80), hi(0x51, 0x77C8), hi(0x51, -0x5C38)}}, // C01532
        {Game_ClearWordOnEvent1FFFF_7eb7b8, {hi(0x7F, -0x4848), hi(0x51, -0x6D40), hi(0x7F, -0x2BB8), hi(0x51, 0x7B48), hi(0x51, -0x58C0)}}, // C02739
        };

        void testEvents()
        {
            const int n = static_cast<int>(sizeof(kEvents) / sizeof(kEvents[0]));
            for (int i = 0; i < n; ++i)
            {
                auto reset = [&]() {
                    for (int k = 0; k < n; ++k)
                        W32(kEvents[k].addr[kDisc], 0xA5A5A5A5u);
                };
                struct Arg { int64_t a0, a1; bool fires; };
                const Arg args[] = {
                    {1, 0xffff, true},
                    {0, 0xffff, false},
                    {2, 0xffff, false},
                    {-1, 0xffff, false},
                    {1, 0xfffe, false},
                    {1, 0x1ffff, false},
                    {1, 0, false},
                    {0x100000001ll, 0xffff, false},        // the low words match, the registers do not
                    {1, 0x100000000ll + 0xffff, false},
                    {0x100000001ll, 0x100000000ll + 0xffff, false},
                    {1, -1, false},
                };
                for (const Arg &g : args)
                {
                    reset();
                    kEvents[i].fn(g.a0, g.a1);
                    for (int k = 0; k < n; ++k)
                    {
                        const uint32_t want = (k == i && g.fires) ? 0u : 0xA5A5A5A5u;
                        GA2T_CHECK(R32(kEvents[k].addr[kDisc]) == want);
                    }
                }
            }
            // the generated header (first and last rows)
            GA2T_CHECK(kEvents[0].addr[kDisc] == kData_Word_7eb380 && kEvents[n - 1].addr[kDisc] == kData_Word_7eb7b8);
            GA2T_CHECK(kEvents[5].addr[kDisc] == kData_Word_7eb3b8 && kEvents[13].addr[kDisc] == kData_Word_7eb3f8);

            // C01257: one word, then the words at +4 and +0 of two pairs, all five cleared together
            const uint32_t w3b0[5] = {hi(0x7F, -0x4C50), hi(0x51, -0x7108), hi(0x7F, -0x2FD0), hi(0x51, 0x7778), hi(0x51, -0x5C88)};
            const uint32_t p18[5] = {hi(0x2C, -0x30E8), hi(0x2E, -0x6BE8), hi(0x2C, -0x15E8), hi(0x2E, 0x7498), hi(0x2E, -0x5B40)};
            const uint32_t p20[5] = {hi(0x2C, -0x30E0), hi(0x2E, -0x6BE0), hi(0x2C, -0x15E0), hi(0x2E, 0x74A0), hi(0x2E, -0x5B38)};
            const uint32_t addrs[5] = {w3b0[kDisc], p18[kDisc] + 4, p18[kDisc], p20[kDisc] + 4, p20[kDisc]};
            GA2T_CHECK(addrs[0] == kData_Word_7eb3b0 && addrs[1] == kData_Word_2bcf1c && addrs[2] == kData_Word_2bcf18);
            GA2T_CHECK(addrs[3] == kData_Word_2bcf24 && addrs[4] == kData_Word_2bcf20);
            const int64_t a0s[] = {1, 0, 2, 0x100000001ll, 1, 1, 1, 1};
            const int64_t a1s[] = {0xffff, 0xffff, 0xffff, 0xffff, 0xfffe, 0x10000ffffll, 0, -1};
            for (int t = 0; t < 8; ++t)
            {
                for (uint32_t a : addrs)
                    W32(a, 0xA5A5A5A5u);
                W32(p18[kDisc] - 4, 0xA5A5A5A5u);
                W32(p20[kDisc] + 8, 0xA5A5A5A5u);
                Game_ClearWordsOnEvent1FFFF_7eb3b0(a0s[t], a1s[t]);
                const bool fires = t == 0;
                for (uint32_t a : addrs)
                    GA2T_CHECK(R32(a) == (fires ? 0u : 0xA5A5A5A5u));
                GA2T_CHECK(R32(p18[kDisc] - 4) == 0xA5A5A5A5u && R32(p20[kDisc] + 8) == 0xA5A5A5A5u);
            }
        }

        void testBitSetters()
        {
            const gptr<void> o(kObj);
            const uint32_t pats[] = {0u, 0xFFFFFFFFu, 0x12345678u, 0x00000202u, 0xFFFFFDFDu};
            const int64_t ons[] = {1, 0, -1, 0x100000000ll, 5, static_cast<int64_t>(0x8000000000000000ull)};
            for (uint32_t w : pats)
                for (int64_t on : ons)
                {
                    const bool set = on != 0;
                    fill(kObj, 0x80, 0x66);
                    W32(kObj, w);
                    Game_SetBit1OfWord0_C01581(o, on);
                    GA2T_CHECK(R32(kObj) == (set ? (w | 2u) : (w & ~2u)) && allEqual(kObj + 4, 0x7c, 0x66));
                    fill(kObj, 0x80, 0x66);
                    W32(kObj + 0x48, w);
                    Game_SetBit9OfWord48(o, on);
                    GA2T_CHECK(R32(kObj + 0x48) == (set ? (w | 0x200u) : (w & ~0x200u)));
                    GA2T_CHECK(allEqual(kObj, 0x48, 0x66) && allEqual(kObj + 0x4c, 0x34, 0x66));
                }
        }

        // The byte table: base + 3 * index + 0x10000 - disp; expected offsets written out per case.
        struct TableCase { int64_t index; bool stores; int32_t off; };

        template <class F>
        void runTable(F fn, int32_t disp, const TableCase *cases, int n)
        {
            const uint32_t base = kBuf;
            const uint32_t lo = base + 0x10000u - disp - 0x40u; // window around the target bytes
            for (int i = 0; i < n; ++i)
            {
                fill(lo, 0x100, 0x3C);
                fn(gptr<void>(base), cases[i].index, static_cast<uint8_t>(0xA7));
                for (uint32_t k = 0; k < 0x100; ++k)
                {
                    const uint32_t a = lo + k;
                    const bool target = cases[i].stores && a == base + 0x10000u - disp + static_cast<uint32_t>(cases[i].off);
                    GA2T_CHECK(R8(a) == (target ? 0xA7u : 0x3Cu));
                }
            }
        }

        void testTables()
        {
#if GA2_DISC_IS(EIGOU_1)
            // C01592: index below 8 (signed 64-bit) selects itself; -1 stores nothing
            const TableCase c1592[] = {
                {0, true, 0}, {1, true, 3}, {7, true, 21}, {8, false, 0}, {100, false, 0}, {-1, false, 0}, {-2, true, -6},
                {static_cast<int64_t>(0xFFFFFFFF00000001ull), true, 3},  // below 8 as a signed 64-bit value, the address uses the low word
                {0x00000000FFFFFFFFll, false, 0}, // not below 8; the low word would be -1
                {0x100000000ll, false, 0}, {0x7FFFFFFFFFFFFFFFll, false, 0}, {static_cast<int64_t>(0x8000000000000000ull), true, 0},
            };
            runTable(Game_StoreByteInTripleTable_C01592, 0x6CBA, c1592, static_cast<int>(sizeof(c1592) / sizeof(c1592[0])));
            {
                // below 8 and not -1 as a register although its low word is -1: stores at 3 * 0xFFFFFFFF = -3
                const TableCase one[] = {{-0x100000000ll - 1, true, -3}};
                runTable(Game_StoreByteInTripleTable_C01592, 0x6CBA, one, 1);
            }
#else
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            // C06795, mugen-1 / eigou-2: below 8 itself; 0x33..0x38 -> index - 0x2b (8..13)
            constexpr int32_t disp = 0x7AAA;
            const TableCase c6795[] = {
                {0, true, 0}, {5, true, 15}, {6, true, 18}, {7, true, 21}, {8, false, 0}, {0x32, false, 0}, {0x33, true, 24},
                {0x34, true, 27}, {0x38, true, 39}, {0x39, false, 0}, {-1, false, 0}, {-2, true, -6},
                {0x100000036ll, true, 33},          // the low word differs from 0x33 by 3: the 32-bit sums decide (0x36 - 0x2b = 11)
                {static_cast<int64_t>(0xFFFFFFFF00000002ull), true, 6},    // negative as a signed 64-bit value: below 8, address from the low word
                {0x00000000FFFFFFFFll, false, 0}, {0x7FFFFFFFFFFFFFFFll, false, 0}, {static_cast<int64_t>(0x8000000000000000ull), true, 0},
                {0x100000000ll, false, 0}, {1000, false, 0},
            };
#else
            // C06795, zettai / mugen-2: below 6 itself; 0x33..0x38 -> index - 0x2d (6..11)
            constexpr int32_t disp = 0x761A;
            const TableCase c6795[] = {
                {0, true, 0}, {5, true, 15}, {6, false, 0}, {7, false, 0}, {0x32, false, 0}, {0x33, true, 18},
                {0x34, true, 21}, {0x38, true, 33}, {0x39, false, 0}, {-1, false, 0}, {-2, true, -6},
                {0x100000036ll, true, 27},          // the low words differ from 0x33 by 3: the 32-bit sums decide
                {static_cast<int64_t>(0xFFFFFFFF00000002ull), true, 6},    // negative as a signed 64-bit value: below 6, address from the low word
                {0x00000000FFFFFFFFll, false, 0}, {0x7FFFFFFFFFFFFFFFll, false, 0}, {static_cast<int64_t>(0x8000000000000000ull), true, 0},
                {0x100000000ll, false, 0}, {1000, false, 0},
            };
#endif
            runTable(Game_StoreByteInTripleTable_C06795, disp, c6795, static_cast<int>(sizeof(c6795) / sizeof(c6795[0])));
#endif
        }

        void testRecords()
        {
            const gptr<void> o(kObj);
            fill(kObj - 8, 0x60, 0x55);
            Game_ClearNineWordRecord(o);
            GA2T_CHECK(allEqual(kObj - 8, 8, 0x55) && allEqual(kObj, 0x24, 0) && allEqual(kObj + 0x24, 0x34, 0x55));

            // C03452: the block at +0x50 (0x30 / 0x40 / 0x60 bytes), then the entry pairs (-1, 0)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t size = 0x60, first = 0xb0, pairs = 6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t size = 0x40, first = 0x90, pairs = 4;
#else
            constexpr uint32_t size = 0x30, first = 0x80, pairs = 3;
#endif
            fill(kObj, 0x200, 0x77);
            Game_ClearBlock50AndResetEntryPairs(o);
            for (uint32_t off = 0; off < 0x200; off += 4)
            {
                uint32_t want = 0x77777777u;
                if (off >= 0x50 && off < 0x50 + size)
                    want = 0;
                for (uint32_t p = 0; p < pairs; ++p)
                {
                    if (off == first + 8 * p)
                        want = 0xffffffffu;
                    if (off == first + 8 * p + 4)
                        want = 0u;
                }
                GA2T_CHECK(R32(kObj + off) == want);
            }

            // C03701 (constructor of CIntefaceMgr): vtable at +0, then 16 words (17 on eigou-1) cleared
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t words = 17;
            constexpr uint32_t vt = hi(0x30, 0xBA8);
#elif GA2_DISC_IS(ZETTAI)
            constexpr uint32_t words = 16;
            constexpr uint32_t vt = hi(0x2D, 0x6150);
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t words = 16;
            constexpr uint32_t vt = hi(0x2F, 0x2968);
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t words = 16;
            constexpr uint32_t vt = hi(0x2D, 0x7C98);
#else
            constexpr uint32_t words = 16;
            constexpr uint32_t vt = hi(0x2F, 0x3A28);
#endif
            GA2T_CHECK(vt == kData_Vtbl_CIntefaceMgr_2d6150);
            fill(kObj - 8, 0x100, 0x55);
            AdvMode_CIntefaceMgr_CIntefaceMgr(o);
            GA2T_CHECK(allEqual(kObj - 8, 8, 0x55) && R32(kObj) == vt);
            GA2T_CHECK(allEqual(kObj + 4, 4 * words, 0) && allEqual(kObj + 4 + 4 * words, 0x100 - 8 - 4 - 4 * words, 0x55));
        }

        void testCg()
        {
            const uint32_t mgr = kAux, self = kObj, obj = kBuf;
            fill(self, 0x40, 0);
            fill(obj, 0x40, 0);
            fill(mgr, 0x40, 0);
            W32(self, mgr);
            W32(self + 4, obj);
            W32(self + 8, 0x1234u);
            W32(self + 0xc, 0x5678u);
            W32(obj + 0x10, 0x20000000u); // bit 29: visible
            GA2T_CHECK(Game_HideCgAndSetFloatC100(gptr<void>(self)) == 1u);
            GA2T_CHECK(R32(obj + 0x10) == 0u && R32(self + 8) == 0u && R32(self + 0xc) == 0x42C80000u);
            GA2T_CHECK(R32(self) == mgr && R32(self + 4) == obj);
            // no object: nothing hidden, the result is 0, the fields are still stored
            W32(self + 4, 0);
            W32(self + 8, 0x1234u);
            W32(self + 0xc, 0x5678u);
            GA2T_CHECK(Game_HideCgAndSetFloatC100(gptr<void>(self)) == 0u);
            GA2T_CHECK(R32(self + 8) == 0u && R32(self + 0xc) == 0x42C80000u && R32(self + 4) == 0u);
        }

        void testRamblingCamera()
        {
            const uint32_t obj = 0x00650000u;
            const gptr<void> st = Axl_GetStateMember();
            const uint32_t sa = st.addr;
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t vt = hi(0x2D, 0x6288), gaddr = hi(0x7F, -0x4688);
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t vt = hi(0x2F, 0x2AA0), gaddr = hi(0x51, -0x6B68);
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t vt = hi(0x2D, 0x7DD0), gaddr = hi(0x7F, -0x29F8);
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t vt = hi(0x30, 0xCE0), gaddr = hi(0x51, 0x7D28);
#else
            constexpr uint32_t vt = hi(0x2F, 0x3B60), gaddr = hi(0x51, -0x56E8);
#endif
            GA2T_CHECK(vt == kData_Vtbl_CRamblingCamera_2d6288 && gaddr == kData_Word_7eb978);
            const uint32_t gvals[] = {0u, 0xDEADBEEFu, 0x3F000000u};
            for (uint32_t gv : gvals)
            {
                installContext();
                W32(sa + 0x08, 640u);
                W32(sa + 0x0c, 448u);
                W32(sa + 0x18, 1280u);
                W32(sa + 0x1c, 896u);
                W32(sa + 0x30, 0x40000000u); // 2.0f
                W32(gaddr, gv);
                for (uint32_t i = 0; i < 0x140; i += 4)
                    W32(obj + i, 0xe1e1e1e1u);
                AdvMode_CRamblingCamera_CRamblingCamera(gptr<void>(obj));
                GA2T_CHECK(R32(obj + 0xa0) == 0x3f860a91u); // Common_InitViewParams ran (its 60 degree fov)
                GA2T_CHECK(R32(obj + 0xc8) == vt && R32(obj + 0x11c) == 0x3F800000u && R32(obj + 0x120) == gv);
                GA2T_CHECK(R32(obj + 0x124) == 0u && R32(obj + 0x110) == 0u && R32(obj + 0x114) == 0u && R32(obj + 0x118) == 0u);
                GA2T_CHECK(R32(obj + 0x10c) == 0xe1e1e1e1u && R32(obj + 0x128) == 0xe1e1e1e1u);
            }
        }
    } // namespace

    int runWt20Small()
    {
        installArena();
        const int before = counters().failures;
        testEvents();
        testBitSetters();
        testTables();
        testRecords();
        testCg();
        testRamblingCamera();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt20Small);
} // namespace tests
GA2_END_DISC_NS
