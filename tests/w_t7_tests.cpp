// Art-free tests of the wave t7 natives (compiled once per disc): the small accessors, the flag word setter and the table
// entry chain against hand-built objects, the wrappers that fetch a member and call a finished function, and the swing reset.
// Per-disc offsets are read from the instruction listings of each disc (the dossiers), not from the sources under test.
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
        constexpr uint32_t kObj2 = 0x00810000u;
        constexpr uint32_t kObj3 = 0x00820000u;
        constexpr uint32_t kStack = 0x00f00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
        }

        void fillWords(uint32_t base, uint32_t size)
        {
            for (uint32_t off = 0; off < size; off += 4)
                W32(base + off, 0x20000000u + off * 0x101u);
        }

        // flag word offset of C01487, C01498, C01500 (the listings: 0xA8 on zettai and mugen-2, 0x198 on the others)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlagOff = 0xA8;
#else
        constexpr uint32_t kFlagOff = 0x198;
#endif

        void testSmall()
        {
            beginCtx();
            installArena();
            const gptr<void> o(kObj);
            CScene_AngelSelect_vfn_2();
            Game_EmptyFn1761();

            // C01484 / C03201: word at +0x48 not zero
            for (uint32_t v : {0u, 1u, 0x80000000u, 0xffffffffu, 0x100u})
            {
                W32(kObj + 0x48, v);
                GA2T_CHECK(Game_IsWord48NonZero(o) == (v != 0 ? 1u : 0u));
                GA2T_CHECK(Game_IsWord48NonZeroB(o) == (v != 0 ? 1u : 0u));
            }
            // C01487 / C01500: bit 0 and bit 2 of the flag word
            const uint32_t pats[] = {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 0x80000000u, 0x80000004u, 0xfffffffbu, 0xffffffffu, 0x7ffffffeu};
            for (uint32_t p : pats)
            {
                W32(kObj + kFlagOff, p);
                GA2T_CHECK(Game_GetFlagBit0(o) == (p & 1u));
                GA2T_CHECK(Game_GetFlagBit2(o) == ((p >> 2) & 1u));
            }
            // C01498: set / clear bit 1 (the argument is tested as 64 bits)
            const int64_t args[] = {0, 1, -1, 2, 0x100000000ll, static_cast<int64_t>(0x8000000000000000ull)};
            for (int64_t a : args)
            {
                for (uint32_t p : pats)
                {
                    W32(kObj + kFlagOff, p);
                    Game_SetFlagBit1(o, a);
                    GA2T_CHECK(R32(kObj + kFlagOff) == (a != 0 ? (p | 2u) : (p & ~2u)));
                }
            }
            // neighbours of the flag word untouched
            fillWords(kObj, 0x400);
            const uint32_t before = R32(kObj + kFlagOff - 4), after = R32(kObj + kFlagOff + 4);
            Game_SetFlagBit1(o, 1);
            GA2T_CHECK(R32(kObj + kFlagOff - 4) == before && R32(kObj + kFlagOff + 4) == after);

            // C02536: word idx of the table at +0x174
            fillWords(kObj, 0x400);
            for (int32_t i : {0, 1, 5, 20, -1, -3})
                GA2T_CHECK(Game_GetWord174ByIndex(o, i) == R32(kObj + 0x174u + static_cast<uint32_t>(i) * 4u));
            GA2T_CHECK(Game_GetWord174ByIndex(gptr<void>(0x1000u), 2) == R32(0x1000u + 0x174u + 8u));

            // C01715: word +0x700 (listing of C01716: 0x700 / 0xBA4 on mugen-1 and eigou-2 / 0xD90 on eigou-1) & 4
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t k700 = 0xD90;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t k700 = 0xBA4;
#else
            constexpr uint32_t k700 = 0x700;
#endif
            for (uint32_t p : pats)
            {
                W32(kObj + k700, p);
                GA2T_CHECK(Game_TestWord700Bit2(o) == (((p & 4u) != 0) ? 1u : 0u));
            }
        }

        // C01694 (mugen-1, eigou-1, eigou-2): the entry chain; offsets from the listing
        void testEntryChain()
        {
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kIdx = 0x5FC, kA = 0x3EC, kB = 0xD74, kRes = 0x360;
#else
            constexpr uint32_t kIdx = 0x554, kA = 0x3BC, kB = 0xC74, kRes = 0x340;
#endif
            const gptr<void> o(kObj);
            // index 0 and negative: no entry
            W32(kObj + kIdx, 0);
            W32(kObj + 0x178, kObj2);
            W32(kObj2 + kA, 1); W32(kObj2 + kB, 1); W32(kObj2 + kRes, 0x1234u);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0u);
            W32(kObj + kIdx, 0xffffffffu);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0u);
            W32(kObj + kIdx, 0x80000000u);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0u);
            // index 1 -> the entry at +0x178 + 4
            W32(kObj + kIdx, 1);
            W32(kObj + 0x178 + 4, kObj2);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0x1234u);
            W32(kObj2 + kRes, 0xfedcba98u);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0xfedcba98u);
            // each condition word zero gives 0
            W32(kObj2 + kA, 0);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0u);
            W32(kObj2 + kA, 0x80000000u);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0xfedcba98u);
            W32(kObj2 + kB, 0);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0u);
            W32(kObj2 + kB, 7);
            // a null entry gives 0
            W32(kObj + 0x178 + 4, 0);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0u);
            // index 3 reads the third slot
            W32(kObj + kIdx, 3);
            W32(kObj + 0x178 + 12, kObj2);
            GA2T_CHECK(Game_GetEntryWord340(o) == 0xfedcba98u);
            // a result word at another disc's offset does not count
            W32(kObj2 + kRes, 0x55u);
            W32(kObj2 + 0x340, 0x77u); // (equal to kRes except on eigou-1)
            GA2T_CHECK(Game_GetEntryWord340(o) == (kRes == 0x340 ? 0x77u : 0x55u));
        }

        // C01701: the object word and the crossing test; the segment records at the array/count offsets of the callee's listing
        void testCrossingWrapper()
        {
            installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kObjWord = 0x520;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kObjWord = 0x5C0;
#else
            constexpr uint32_t kObjWord = 0x510;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kArr = 0x18, kCnt = 0x1C;
#else
            constexpr uint32_t kArr = 0x20, kCnt = 0x24;
#endif
            const uint32_t recs = kObj3 + 0x100, out = kObj3 + 0x400;
            // the real map object at kObj2; decoys (count 0 and a garbage count) at the other candidate words
            W32(kObj2 + kCnt, 1);
            W32(kObj2 + kArr, recs);
            // a vertical segment (0,-1)-(0,1) with the payload 3.5, 4.5
            WF(recs + 0, 0.0f); WF(recs + 4, -1.0f); WF(recs + 8, 0.0f); WF(recs + 12, 1.0f); WF(recs + 16, 3.5f); WF(recs + 20, 4.5f);
            const uint32_t decoy = kObj3 + 0x800;
            W32(decoy + kCnt, 0);
            for (uint32_t off : {0x510u, 0x520u, 0x5C0u})
                W32(kObj + off, decoy);
            W32(kObj + kObjWord, kObj2);
            GA2T_CHECK(Game_FindCrossingMapSegmentOfWord510(-1.0f, 0.0f, 1.0f, 0.0f, gptr<void>(kObj), gptr<float>(out)) == 1);
            GA2T_CHECK(RF(out) == 3.5f && RF(out + 4) == 4.5f);
            // a segment that does not cross, and a null out
            W32(out, 0u);
            GA2T_CHECK(Game_FindCrossingMapSegmentOfWord510(2.0f, 0.0f, 3.0f, 0.0f, gptr<void>(kObj), gptr<float>(out)) == 0);
            GA2T_CHECK(R32(out) == 0u);
            GA2T_CHECK(Game_FindCrossingMapSegmentOfWord510(-1.0f, 0.0f, 1.0f, 0.0f, gptr<void>(kObj), gptr<float>(0u)) == 1);
            // the object word pointing at the decoy: nothing found
            W32(kObj + kObjWord, decoy);
            GA2T_CHECK(Game_FindCrossingMapSegmentOfWord510(-1.0f, 0.0f, 1.0f, 0.0f, gptr<void>(kObj), gptr<float>(out)) == 0);
        }

        // C01734: the float picker; offsets from the listing
        void testPickFloat()
        {
            installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kA = 0xC98, kB = 0xC9C, kClr = 0xCA0;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kA = 0xE84, kB = 0xE88, kClr = 0xE8C;
#else
            constexpr uint32_t kA = 0x7E0, kB = 0x7E4, kClr = 0x7E8;
#endif
            const gptr<void> o(kObj);
            struct Case { uint32_t a; uint32_t b; uint32_t expect; };
            const Case cases[] = {
                {0xbf800000u, 0x40000000u, 0xbf800000u}, // -1.0: returns A
                {0x3f800000u, 0x40000000u, 0x40000000u}, // 1.0: returns B
                {0x00000000u, 0x40400000u, 0x40400000u}, // +0.0
                {0x80000000u, 0x40400000u, 0x40400000u}, // -0.0 compares equal to 0
                {0xc2c80000u, 0x7f7fffffu, 0xc2c80000u},
                {0x7f7fffffu, 0xdeadbeefu, 0xdeadbeefu},
            };
            for (const Case &c : cases)
            {
                W32(kObj + kA, c.a);
                W32(kObj + kB, c.b);
                W32(kObj + kClr, 0xa5a5a5a5u);
                const float r = Game_PickFloatClearWord(o);
                uint32_t bits;
                std::memcpy(&bits, &r, 4);
                GA2T_CHECK(bits == c.expect);
                GA2T_CHECK(R32(kObj + kClr) == 0u && R32(kObj + kA) == c.a && R32(kObj + kB) == c.b);
            }
        }

        // C02180: the swing reset; offsets from the listing (the target at kZero is cleared, so Game_StepSwingRotation finds the
        // position (zero here) on its target and stops before touching anything else)
        void testSwingReset()
        {
            beginCtx();
            installArena();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kZ1 = 0x1D0, kSA = 0x244, kSB = 0x24C, kZ2 = 0x258, kDB = 0x250, kDA = 0x248;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kZ1 = 0x1D0, kSA = 0x250, kSB = 0x258, kZ2 = 0x264, kDB = 0x25C, kDA = 0x254;
#else
            constexpr uint32_t kZ1 = 0x1C0, kSA = 0x208, kSB = 0x210, kZ2 = 0x21C, kDB = 0x214, kDA = 0x20C;
#endif
            const gptr<void> o(kObj);
            const uint32_t as[] = {0x3f800000u, 0xbf800000u, 0x00000000u, 0x80000000u, 0x7fc00000u, 0x12345678u};
            for (uint32_t a : as)
            {
                std::memset(mem(kObj), 0, 0x400);
                W32(kObj + kZ1, 0xdeadbeefu);
                W32(kObj + kZ2, 0xcafef00du);
                W32(kObj + kSA, a);
                W32(kObj + kSB, a * 3u + 1u);
                W32(kObj + kDA, 0x11111111u);
                W32(kObj + kDB, 0x22222222u);
                Game_ResetSwingAndStep(o, 0.25f);
                GA2T_CHECK(R32(kObj + kZ1) == 0u && R32(kObj + kZ2) == 0u);
                GA2T_CHECK(R32(kObj + kDA) == (a ^ 0x80000000u));
                GA2T_CHECK(R32(kObj + kDB) == a * 3u + 1u);
                GA2T_CHECK(R32(kObj + kSA) == a && R32(kObj + kSB) == a * 3u + 1u);
            }
        }

        // C01306: Cg_UpdateAll over the list at the word +8 with dt passed through (a kind 0 fade object: the time advances by
        // dt and the alpha byte becomes time / length * 255)
        void testUpdateCgList()
        {
            installArena();
            const uint32_t head = kObj2, node = kObj3;
            W32(kObj + 8, head);
            W32(head, node);
            W32(head + 4, node);
            W32(node, head);
            W32(node + 4, head);
            W32(node + 8, 0);            // kind 0
            W32(node + 0x10, 0x20000001u); // fade in
            WF(node + 0x70, 0.5f);
            WF(node + 0x74, 2.0f);
            W32(node + 0x38, 0x00a1b2c3u);
            Game_UpdateCgListWord8(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(node + 0x70) == 1.0f && R32(node + 0x38) == 0x7fa1b2c3u);
            // an empty list: nothing happens
            W32(head, head);
            W32(head + 4, head);
            Game_UpdateCgListWord8(gptr<void>(kObj), 0.5f);
            GA2T_CHECK(RF(node + 0x70) == 1.0f);
        }

        // C02550 (mugen-1, eigou-1, eigou-2): Cg_SetVisible on the object at +0x60 with the manager from the global pointer
        void testSetCgVisible()
        {
            installArena();
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMgr = 0x500;
#else
            constexpr uint32_t kMgr = 0x460;
#endif
            const uint32_t holder = kObj2, cg = kObj3;
            W32(kData_Word_2e8fbc, holder);
            W32(holder + kMgr, 0x00900000u);
            W32(cg + 8, 1);          // kind 1
            W32(cg + 0x10, 0x1u);
            W32(kObj + 0x60, cg);
            GA2T_CHECK(Game_SetCgVisibleOfWord60(gptr<void>(kObj), 1) == 1u);
            GA2T_CHECK(R32(cg + 0x10) == 0x20000001u);
            GA2T_CHECK(Game_SetCgVisibleOfWord60(gptr<void>(kObj), 0) == 1u);
            GA2T_CHECK(R32(cg + 0x10) == 0x1u);
            GA2T_CHECK(Game_SetCgVisibleOfWord60(gptr<void>(kObj), -5) == 1u);
            GA2T_CHECK(R32(cg + 0x10) == 0x20000001u);
            // no object: 0 and nothing touched
            W32(kObj + 0x60, 0);
            GA2T_CHECK(Game_SetCgVisibleOfWord60(gptr<void>(kObj), 0) == 0u);
            GA2T_CHECK(R32(cg + 0x10) == 0x20000001u);
        }
    } // namespace

    int runWt7Small()
    {
        const int before = counters().failures;
        testSmall();
        testEntryChain();
        testCrossingWrapper();
        testPickFloat();
        testSwingReset();
        testUpdateCgList();
        testSetCgVisible();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt7Small);
} // namespace tests
GA2_END_DISC_NS
