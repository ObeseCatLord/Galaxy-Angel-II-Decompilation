// Art-free tests of the wave t75 slot natives (compiled once per disc): C02824 (eigou-1), C02804 (mugen-1 / eigou-1 / eigou-2),
// C07150 and C07162 (zettai / mugen-2), src/game/w_t75_slots.cpp. Expected values are worked out from the instruction listings
// (dossiers), not from the sources under test. Callees run for real: the table word loads (+0x174 + 4 idx on zettai / mugen-2,
// +0x178 + 4 idx elsewhere), the script bytes (block + 2 + index), the selection link setters (C06890 / C07299 / C02147: the
// words listed per disc below) and Cg_Start (mode 2 of a kind 0 object).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t75.h"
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
        struct CtxGuard75
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard75()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u, kHolder = 0x00900000u;
        [[maybe_unused]] constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kSlotC = 0x00912000u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        [[maybe_unused]] constexpr uint32_t kTable = 0x174;
#else
        [[maybe_unused]] constexpr uint32_t kTable = 0x178;
#endif
        [[maybe_unused]] uint32_t tableAddr(int32_t idx) { return kHolder + kTable + 4u * static_cast<uint32_t>(idx); }

        // self -> inner -> block: the script bytes 0 and 1 are at block + 2 and + 3
        void seedStream(int8_t b0, int8_t b1)
        {
            W32(kSelf, kInner);
            W32(kInner + 8, kBlock);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W8(kBlock + 3, static_cast<uint8_t>(b1));
            W32(kData_GamePtr_t75, kHolder);
        }
    }

    // ------------------------------------------------------------------------------------------------ C02824
#if GA2_DISC_IS(EIGOU_1)
    int runW75SetSlotWord760()
    {
        CtxGuard75 guard;
        const int before = counters().failures;
        // slots 2 (A), 3 (B) and 4 (C) of the table; the holder word +0x5f4 names slot 4 for a negative byte
        auto base = [&](int8_t b0, int8_t b1) {
            installArena();
            beginCtx();
            seedStream(b0, b1);
            W32(kHolder + 0x5F4, 4u);
            W32(tableAddr(2), kSlotA);
            W32(tableAddr(3), kSlotB);
            W32(tableAddr(4), kSlotC);
            for (uint32_t a : {kSlotA, kSlotB, kSlotC})
            {
                W32(a + 0x3EC, 1u);
                W32(a + 0x208, 1u);
                W32(a + 0x760, 0x77u);
            }
        };
        auto run = [&]() { return Game_SetSlotWord760ByByte1_C02824(gptr<void>(kSelf)); };
        base(2, 9);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 9u && R32(kSlotB + 0x760) == 0x77u && R32(kSlotC + 0x760) == 0x77u);
        // the byte is signed
        base(2, -3);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 0xFFFFFFFDu);
        // byte 0 zero names slot 0
        base(0, 5); W32(tableAddr(0), kSlotB);
        GA2T_CHECK(run() == 0u && R32(kSlotB + 0x760) == 5u && R32(kSlotA + 0x760) == 0x77u);
        // negative byte 0: the slot of the holder word +0x5f4, only when that is positive
        base(-1, 6);
        GA2T_CHECK(run() == 0u && R32(kSlotC + 0x760) == 6u && R32(kSlotA + 0x760) == 0x77u);
        base(-128, 6); W32(kHolder + 0x5F4, 3u);
        GA2T_CHECK(run() == 0u && R32(kSlotB + 0x760) == 6u && R32(kSlotC + 0x760) == 0x77u);
        base(-1, 6); W32(kHolder + 0x5F4, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 0x77u && R32(kSlotB + 0x760) == 0x77u && R32(kSlotC + 0x760) == 0x77u);
        base(-1, 6); W32(kHolder + 0x5F4, 0xFFFFFFFEu);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 0x77u && R32(kSlotC + 0x760) == 0x77u);
        // no slot, or words that do not qualify
        base(2, 9); W32(tableAddr(2), 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 0x77u && R32(kSlotB + 0x760) == 0x77u);
        base(2, 9); W32(kSlotA + 0x3EC, 0u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 0x77u);
        base(2, 9); W32(kSlotA + 0x3EC, 0x80000000u);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 9u);
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2, 9); W32(kSlotA + 0x208, v);
            GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 0x77u);
        }
        base(2, 9); W32(kSlotA + 0x208, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && R32(kSlotA + 0x760) == 9u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75SetSlotWord760);
#endif

    // ------------------------------------------------------------------------------------------------ C02804
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW75ResetSlotLink()
    {
        CtxGuard75 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        // words of the slot: the flag, the capacity, the one the function clears; then what Game_SetSelectionLink_C02147(slot, 0,
        // slot, 1, 1) stores: +0x240 and +0x36c cleared, the flag +0x35c = 0, the link +0x360 = slot, +0x720 blend cleared, the
        // owner +0x368 = slot (the propagate argument is not 0)
        constexpr uint32_t kIdxWord = 0x5FC, kFlag = 0x3EC, kCap = 0x208, kClear = 0x398, kSel = 0x240, kFlagOut = 0x35C, kLink = 0x360;
        constexpr uint32_t kOwner = 0x368;
#else
        // Game_SetSelectionLink_C07299(slot, 0, slot): +0x234 cleared, the flag +0x33c = 0, the link +0x340 = slot
        constexpr uint32_t kIdxWord = 0x554, kFlag = 0x3BC, kCap = 0x204, kClear = 0x378, kSel = 0x234, kFlagOut = 0x33C, kLink = 0x340;
#endif
        auto base = [&](int8_t b0) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + kIdxWord, 4u);
            W32(tableAddr(2), kSlotA);
            W32(tableAddr(3), kSlotB);
            W32(tableAddr(4), kSlotC);
            for (uint32_t a : {kSlotA, kSlotB, kSlotC})
            {
                W32(a + kFlag, 1u);
                W32(a + kCap, 1u);
                W32(a + kClear, 0x77u);
                W32(a + kSel, 0x55u);
                W32(a + kFlagOut, 0x66u);
                W32(a + kLink, 0x99u);
                W32(a + 0x168, 5u); // differs from the holder word: the callee takes its plain link branch
            }
        };
        auto linked = [&](uint32_t a) {
            bool ok = R32(a + kClear) == 0u && R32(a + kSel) == 0u && R32(a + kFlagOut) == 0u && R32(a + kLink) == a;
#if GA2_DISC_IS(EIGOU_1)
            ok = ok && R32(a + kOwner) == a;
#endif
            return ok;
        };
        auto untouched = [&](uint32_t a) {
            return R32(a + kClear) == 0x77u && R32(a + kSel) == 0x55u && R32(a + kFlagOut) == 0x66u && R32(a + kLink) == 0x99u;
        };
        auto run = [&]() { return Game_ResetSlotSelectionLink_C02804(gptr<void>(kSelf)); };
        base(2);
        GA2T_CHECK(run() == 0u && linked(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        base(0); W32(tableAddr(0), kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotB) && untouched(kSlotA) && untouched(kSlotC));
        // negative byte: the slot of the holder word (4: slot C), only when that is positive
        base(-1);
        GA2T_CHECK(run() == 0u && linked(kSlotC) && untouched(kSlotA) && untouched(kSlotB));
        base(-128); W32(kHolder + kIdxWord, 3u);
        GA2T_CHECK(run() == 0u && linked(kSlotB) && untouched(kSlotC));
        base(-1); W32(kHolder + kIdxWord, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        base(-1); W32(kHolder + kIdxWord, 0xFFFFFFFEu);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        // no slot, or words that do not qualify
        base(2); W32(tableAddr(2), 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB));
        base(2); W32(kSlotA + kFlag, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2); W32(kSlotA + kFlag, 0x80000000u);
        GA2T_CHECK(run() == 0u && linked(kSlotA));
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2); W32(kSlotA + kCap, v);
            GA2T_CHECK(run() == 0u && untouched(kSlotA));
        }
        base(2); W32(kSlotA + kCap, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && linked(kSlotA));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75ResetSlotLink);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C07150
    int runW75ResetSlotLinkZ()
    {
        CtxGuard75 guard;
        const int before = counters().failures;
        // Game_SetSelectionLink_C06890(slot, 0, slot): +0x1fc cleared, the flag +0x2f8 = 0, the link +0x2fc = slot
        auto base = [&](int8_t b0, uint32_t word544) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + 0x544, word544);
            W32(tableAddr(2), kSlotA);
            W32(tableAddr(3), kSlotB);
            W32(tableAddr(4), kSlotC);
            for (uint32_t a : {kSlotA, kSlotB, kSlotC})
            {
                W32(a + 0x364, 1u);
                W32(a + 0x1D0, 1u);
                W32(a + 0x338, 0x77u);
                W32(a + 0x1FC, 0x55u);
                W32(a + 0x2F8, 0x66u);
                W32(a + 0x2FC, 0x99u);
                W32(a + 0x168, 5u);
            }
        };
        auto linked = [&](uint32_t a) { return R32(a + 0x338) == 0u && R32(a + 0x1FC) == 0u && R32(a + 0x2F8) == 0u && R32(a + 0x2FC) == a; };
        auto untouched = [&](uint32_t a) { return R32(a + 0x338) == 0x77u && R32(a + 0x1FC) == 0x55u && R32(a + 0x2F8) == 0x66u && R32(a + 0x2FC) == 0x99u; };
        auto run = [&]() { return Game_ResetSlotSelectionLink_C07150(gptr<void>(kSelf)); };
        base(2, 4u);
        GA2T_CHECK(run() == 0u && linked(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        base(0, 4u); W32(tableAddr(0), kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotB) && untouched(kSlotA));
        // a negative byte takes the holder word +0x544 as the index, with no test that it is positive: 4 = slot C, 0 = table word 0,
        // 0xfffffffe = the word at table - 8
        base(-1, 4u);
        GA2T_CHECK(run() == 0u && linked(kSlotC) && untouched(kSlotA) && untouched(kSlotB));
        base(-1, 0u); W32(tableAddr(0), kSlotB);
        GA2T_CHECK(run() == 0u && linked(kSlotB) && untouched(kSlotC));
        base(-128, 0xFFFFFFFEu); W32(tableAddr(-2), kSlotA);
        GA2T_CHECK(run() == 0u && linked(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        base(-1, 0u); // table word 0 empty: nothing
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB) && untouched(kSlotC));
        // the holder word is not used for a non-negative byte
        base(2, 3u);
        GA2T_CHECK(run() == 0u && linked(kSlotA) && untouched(kSlotB));
        // words that do not qualify
        base(2, 4u); W32(tableAddr(2), 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA) && untouched(kSlotB));
        base(2, 4u); W32(kSlotA + 0x364, 0u);
        GA2T_CHECK(run() == 0u && untouched(kSlotA));
        base(2, 4u); W32(kSlotA + 0x364, 0x80000000u);
        GA2T_CHECK(run() == 0u && linked(kSlotA));
        for (uint32_t v : {0u, 0xFFFFFFFFu, 0x80000000u})
        {
            base(2, 4u); W32(kSlotA + 0x1D0, v);
            GA2T_CHECK(run() == 0u && untouched(kSlotA));
        }
        base(2, 4u); W32(kSlotA + 0x1D0, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && linked(kSlotA));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75ResetSlotLinkZ);

    // ------------------------------------------------------------------------------------------------ C07162
    int runW75StartCgOfEntry()
    {
        CtxGuard75 guard;
        const int before = counters().failures;
        constexpr uint32_t kOther = 0x00930000u, kMgr = 0x00940000u, kObjA = 0x00950000u, kObjB = 0x00951000u;
        auto entryAddr = [&](int32_t b) { return kOther + 0x10u + 4u * static_cast<uint32_t>(b); };
        // the object kObjA: kind 0, flags with bit 29 set and bit 1 clear (bits 0 and 2 set): Cg_Start mode 2 leaves
        // (flags & ~5) | 2, +0x70 = 0, +0x74 = 0.0f and +0x38 = its low 24 bits | 0xff000000
        auto base = [&](int8_t b0) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + 0x458, kMgr);
            for (uint32_t o : {kObjA, kObjB})
            {
                W32(o + 8, 0u);
                W32(o + 0x10, 0x20000005u);
                W32(o + 0x38, 0x12345678u);
                W32(o + 0x70, 0x77u);
                W32(o + 0x74, 0x78u);
            }
            W32(entryAddr(b0), kObjA);
        };
        auto started = [&](uint32_t o) {
            return R32(o + 0x10) == 0x20000002u && R32(o + 0x38) == 0xFF345678u && R32(o + 0x70) == 0u && R32(o + 0x74) == 0u;
        };
        auto untouched = [&](uint32_t o) {
            return R32(o + 0x10) == 0x20000005u && R32(o + 0x38) == 0x12345678u && R32(o + 0x70) == 0x77u && R32(o + 0x74) == 0x78u;
        };
        auto run = [&]() { return Game_StartCgOfTableEntry_C07162(gptr<void>(kSelf), gptr<void>(kOther)); };
        for (int8_t b : {int8_t(0), int8_t(3), int8_t(127), int8_t(-1), int8_t(-128)})
        {
            base(b);
            GA2T_CHECK(run() == 0u && started(kObjA) && untouched(kObjB));
        }
        // no entry for the byte: the entries of the neighbours do not count
        base(3); W32(entryAddr(3), 0u); W32(entryAddr(2), kObjB); W32(entryAddr(4), kObjB);
        GA2T_CHECK(run() == 0u && untouched(kObjA) && untouched(kObjB));
        // the object must have bit 29 set (Cg_Start mode 2 refuses otherwise)
        base(3); W32(kObjA + 0x10, 0x00000005u);
        GA2T_CHECK(run() == 0u && R32(kObjA + 0x10) == 5u && R32(kObjA + 0x70) == 0x77u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW75StartCgOfEntry);
#endif
} // namespace tests
GA2_END_DISC_NS
