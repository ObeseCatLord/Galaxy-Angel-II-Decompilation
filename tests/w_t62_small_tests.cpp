// Art-free tests of the wave t62 small natives (compiled once per disc): the tail-call wrapper of the crossing test (C01699), the
// record pair test (C01367), the slot blend float (C01680), the BGM player vfn_7 (C06742) and the TV effect step (C03537). Expected
// values are worked out from the instruction listings (dossiers); the callees run for real and the per-disc numbers below are the
// listings' offsets, not the sources under test.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t62.h"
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
        struct CtxGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        [[maybe_unused]] float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        [[maybe_unused]] uint64_t low64(__m128i value) { return static_cast<uint64_t>(_mm_cvtsi128_si64(value)); }

        constexpr uint32_t kSelf = 0x00800000u, kOther = 0x00810000u, kHolder = 0x00900000u;
    }

    // ------------------------------------------------------------------------------------------------ C01699
    int runW62CallResolveTransition()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // the listings' offsets of the child pointer (lw a0, off(a0))
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kChildOff = 0x5C0;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kChildOff = 0x520;
#else
        constexpr uint32_t kChildOff = 0x510;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kArr = 0x18, kCnt = 0x1C, colOff = 0x14;
#else
        constexpr uint32_t kArr = 0x20, kCnt = 0x24, colOff = 0x1c;
#endif
        constexpr uint32_t kChild = 0x00c00000u, kDecoy = 0x00d00000u, kCols = 0x00c01000u, kCells = 0x00c02000u, kHeads = 0x00c10000u;
        constexpr uint32_t kRecs = 0x00c30000u, kPointA = 0x00c50000u, kPointB = 0x00c50020u, kOut = 0x00c50040u;
        constexpr uint32_t entry = kAddr_Game_CallResolveTransitionIfNoCrossing_C01699;
        auto setup = [&](uint32_t segmentX) {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x01fc0000);
            // the child holds the map of the C01770 test: one vertical segment x = segmentX, y -1 .. 1; the decoy pointers at the
            // other discs' offsets lead to an empty map
            for (uint32_t off : {0x510u, 0x520u, 0x5C0u})
                W32(kSelf + off, kDecoy);
            W32(kSelf + kChildOff, kChild);
            W32(kChild + kCnt, 1u);
            W32(kChild + kArr, kRecs);
            W32(kRecs + 0, segmentX); W32(kRecs + 4, bitsOf(-1.0f)); W32(kRecs + 8, segmentX); W32(kRecs + 12, bitsOf(1.0f));
            W32(kRecs + 16, bitsOf(3.5f)); W32(kRecs + 20, bitsOf(4.5f));
            W32(kChild + 4, 16u); W32(kChild + 8, 24u);
            W32(kChild + 0x0c, 16u); W32(kChild + 0x10, 24u);
            W32(kChild + colOff, kCols);
            for (uint32_t x = 0; x < 32; ++x)
            {
                W32(kCols + x * 4, kCells + x * 0x200u);
                for (uint32_t y = 0; y < 32; ++y)
                {
                    const uint32_t head = kHeads + (x * 32u + y) * 0x10u;
                    W32(kCells + x * 0x200u + y * 8u + 4u, head);
                    W32(head, head);
                }
            }
            W32(kPointA + 0, bitsOf(-1000.0f)); W32(kPointA + 4, 0x11111111u); W32(kPointA + 8, bitsOf(0.0f)); W32(kPointA + 12, 0x41200000u);
            W32(kPointB + 0, bitsOf(1000.0f)); W32(kPointB + 4, 0x22222222u); W32(kPointB + 8, bitsOf(0.0f)); W32(kPointB + 12, 0x41300000u);
            for (uint32_t i = 0; i < 4; ++i)
                W32(kOut + 4 * i, 0xEEEEEE00u + i);
        };
        auto run = [&]() {
            return Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(kSelf), gptr<float>(kOut), gptr<float>(kPointA), gptr<float>(kPointB));
        };
        // not entered at the entry (called by another native): no register effects; a segment at x = 1.5 is not reached by the scaled
        // points: no crossing, the three floats of point B go to out and 1 is returned
        setup(bitsOf(1.5f));
        GA2T_CHECK(run() == 1u);
        GA2T_CHECK(R32(kOut) == bitsOf(1000.0f) && R32(kOut + 4) == 0x22222222u && R32(kOut + 8) == bitsOf(0.0f) && R32(kOut + 12) == 0xEEEEEE03u);
        // a segment at x = 0.5 crosses the points: the resolver runs (the grid is empty: no point resolves)
        setup(bitsOf(0.5f));
        GA2T_CHECK(run() == 0u);
        GA2T_CHECK(R32(kOut) == bitsOf(1000.0f) && R32(kOut + 4) == 0x22222222u && R32(kOut + 8) == bitsOf(0.0f));
        // z = -3000 misses the segment's range: no crossing
        setup(bitsOf(0.5f));
        W32(kPointA + 8, bitsOf(-3000.0f)); W32(kPointB + 8, bitsOf(-3000.0f));
        GA2T_CHECK(run() == 1u && R32(kOut + 8) == bitsOf(-3000.0f));
        // the decoy map (empty, count 0) is used when the pointer of the listing's offset is replaced: no crossing, point B copied
        setup(bitsOf(0.5f));
        W32(kSelf + kChildOff, kDecoy);
        GA2T_CHECK(run() == 1u && R32(kOut) == bitsOf(1000.0f));
        // entered at the entry as the call-in thunk does: the wrapper's J (the frame saved and RA reloaded, sp restored, a0 the child)
        setup(bitsOf(1.5f));
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x01fc0000);
            ::ga2::abi::setScalarReg(ctx.r[31], 0x00123450u);
            ctx.pc = entry;
            GA2T_CHECK(run() == 1u);
            GA2T_CHECK(low64(ctx.r[4]) == kChild && low64(ctx.r[29]) == 0x01fc0000u && low64(ctx.r[31]) == 0x00123450u);
            GA2T_CHECK(ctx.branch_pc == entry + 0x10u);
            // the resolver took its early return: the context stays at its entry (the thunk then returns to ra)
            GA2T_CHECK(ctx.pc == kAddr_Game_ResolveTransitionIfNoCrossing_C01770);
            GA2T_CHECK(R32(0x01fc0000u - 0x10u) == 0x00123450u); // the saved RA of the frame
        }
        setup(bitsOf(0.5f));
        {
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(0x01fc0000);
            ::ga2::abi::setScalarReg(ctx.r[31], 0x00123450u);
            ctx.pc = entry;
            GA2T_CHECK(run() == 0u);
            // the second tail jump (to the grid resolver, which sets its own registers) ends at the caller's ra
            GA2T_CHECK(ctx.pc == 0x00123450u);
            GA2T_CHECK(R32(kOut) == bitsOf(1000.0f));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62CallResolveTransition);

    // ------------------------------------------------------------------------------------------------ C01367
    int runW62TestEntryRecordPair()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // the listings' offsets: the table pointer word of the 0x30 byte entry and the record base; the entry state word is the one
        // Game_RemapEntryState reads (0xc above the pointer word on every disc)
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPointer = 0xBC8;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kPointer = 0xBCC;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPointer = 0xE34;
#else
        constexpr uint32_t kPointer = 0xA8C;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kRecords = 0x5C7C;
#else
        constexpr uint32_t kRecords = 0x5C3C;
#endif
        constexpr uint32_t kState = kPointer + 0xC;
        constexpr uint32_t kTableA = 0x00A00000u, kTableB = 0x00B00000u;
        auto recordAddr = [&](uint32_t table, uint32_t low) { return table + low * 0x124u + kRecords; };
        // the quotient (floor of the shifted value) and remainder of the listing for a 64-bit n: a negative register adds 3 to its
        // low word before the arithmetic shift, a non-negative one shifts its low word
        auto qr = [](int64_t n, int32_t &q, int32_t &r) {
            const int32_t lo = static_cast<int32_t>(static_cast<uint32_t>(n));
            const int64_t x = n < 0 ? static_cast<int64_t>(lo) + 3 : static_cast<int64_t>(lo);
            const int64_t wrapped = static_cast<int32_t>(static_cast<uint32_t>(x));
            q = static_cast<int32_t>(wrapped >= 0 ? wrapped / 4 : -((-wrapped + 3) / 4));
            r = lo - 4 * q;
        };
        const int64_t ns[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 11, 12, 19, -1, -2, -3, -4, -5, -8, 0x100000000LL + 5, -0x100000000LL + 5,
                              0xFFFFFFFDLL, 0xFFFFFFFELL, -0x100000000LL, 0x100000000LL, -0x100000000LL - 3};
        // one world: entry e is in state `raw`, its table pointer is kTableA, a decoy entry 0 has kTableB; the record of n holds halves
        auto world = [&](int32_t e, uint32_t raw, uint16_t half4, uint16_t half6, int64_t n) {
            installArena();
            beginCtx();
            W32(kSelf + 0 * 0x30 + kPointer, kTableB);
            W32(kSelf + 0 * 0x30 + kState, 3u);
            W32(kSelf + static_cast<uint32_t>(e) * 0x30u + kPointer, kTableA);
            W32(kSelf + static_cast<uint32_t>(e) * 0x30u + kState, raw);
            const uint32_t low = static_cast<uint32_t>(n);
            W16(recordAddr(kTableA, low) + 4, half4);
            W16(recordAddr(kTableA, low) + 6, half6);
        };
        for (int32_t e : {0, 1, 2, 5, -1})
            for (int64_t n : ns)
            {
                int32_t q, r;
                qr(n, q, r);
                const uint16_t h4 = static_cast<uint16_t>(q + 1), h6 = static_cast<uint16_t>(r + 1);
                auto call = [&]() { return Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), e, n); };
                const bool zero = q == 0 && r == 0;
                // state word 3 remaps to 2: the record test; the record matches
                world(e, 3u, h4, h6, n);
                GA2T_CHECK(call() == 1u);
                // a wrong first or second halfword fails unless the q == 0, r == 0 shortcut answers
                world(e, 3u, static_cast<uint16_t>(h4 + 1), h6, n);
                GA2T_CHECK(call() == (zero ? 1u : 0u));
                world(e, 3u, h4, static_cast<uint16_t>(h6 + 1), n);
                GA2T_CHECK(call() == (zero ? 1u : 0u));
                world(e, 3u, 0, 0, n); // the all-zero record matches exactly when q = r = -1 (n = -5)
                GA2T_CHECK(call() == ((zero || (h4 == 0 && h6 == 0)) ? 1u : 0u));
                // any other state word does not remap to 2
                for (uint32_t raw : {0u, 1u, 2u, 4u, 5u, 6u, 0x80000003u, 0xFFFFFFFFu, 0x100u})
                {
                    world(e, raw, h4, h6, n);
                    GA2T_CHECK(call() == 0u);
                }
            }
        // the table of another entry is not used: entry e = 2 reads kTableA, the decoy entry 0 kTableB holds matching records
        world(2, 3u, 0, 0, 5);
        W16(recordAddr(kTableB, 5) + 4, 2);
        W16(recordAddr(kTableB, 5) + 6, 2);
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, 5) == 0u);
        // hand-worked: n = 5 -> q = 1, r = 1: halves 2 and 2; n = 7 -> q = 1, r = 3: halves 2 and 4; n = -1 -> q = 0, r = -1: halves
        // 1 and 0; n = -5 -> q = -1, r = -1: halves 0 and 0
        world(2, 3u, 2, 2, 5);
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, 5) == 1u);
        world(2, 3u, 2, 4, 7);
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, 7) == 1u);
        world(2, 3u, 1, 0, -1);
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, -1) == 1u);
        world(2, 3u, 0, 0, -5);
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, -5) == 1u);
        // the whole register decides: 0xFFFFFFFF00000005 is negative (low word 5: q = 2, r = -3), 0x100000005 is not (q = 1, r = 1),
        // 0xFFFFFFFD is positive with a negative low word (q = -1, r = 1)
        world(2, 3u, 3, static_cast<uint16_t>(-2), static_cast<int64_t>(0xFFFFFFFF00000005ull));
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, static_cast<int64_t>(0xFFFFFFFF00000005ull)) == 1u);
        world(2, 3u, 2, 2, 0x100000005LL);
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, 0x100000005LL) == 1u);
        world(2, 3u, 0, 2, 0xFFFFFFFDLL);
        GA2T_CHECK(Game_TestEntryRecordPair_C01367(gptr<void>(kSelf), 2, 0xFFFFFFFDLL) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62TestEntryRecordPair);

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C01680
    int runW62BlendOfSlotKind()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // the listings' offsets: the blend float of self, the mode word and the selected-index word of the holder, the kind constant
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBlend = 0x768, kMode = 0x4F0, kIdx = 0x5FC;
        constexpr uint32_t kKind = 0x14, kOtherKind = 0xA;
        constexpr uint32_t kCheck = 0x3EC, kPeer = 0x360, kResult = 0xD74;
#else
        constexpr uint32_t kBlend = 0x6A4, kMode = 0x450, kIdx = 0x554;
        constexpr uint32_t kKind = 0xA, kOtherKind = 0x14;
        constexpr uint32_t kCheck = 0x3BC, kPeer = 0x340, kResult = 0xC74;
#endif
        constexpr uint32_t kRec = 0x00910000u;
        constexpr uint32_t kHalf = 0x3F000000u, kOne = 0x3F800000u;
        // holder: mode, selected index 4 (the record of table word 4 is kRec)
        auto base = [&](uint32_t blendBits, uint32_t mode, uint32_t kind, uint32_t word168, uint32_t result) {
            installArena();
            beginCtx();
            W32(kData_Holder_t62, kHolder);
            W32(kHolder + kMode, mode);
            W32(kHolder + kIdx, 4u);
            W32(kHolder + 0x178 + 4 * 4, kRec);
            W32(kRec + kCheck, 1u);
            W32(kRec + kPeer, kOther);
            W32(kRec + kResult, result);
            W32(kOther + kCheck, 1u);
            W32(kSelf + kBlend, blendBits);
            W32(kOther + 0x16C, kind);
            W32(kOther + 0x168, word168);
        };
        auto run = [&]() { return bitsOf(Game_BlendOfSlotKind_C01680(gptr<void>(kSelf), gptr<void>(kOther))); };
        // the blend is already 1.0: returned, nothing stored (the holder is not consulted: its mode is 0)
        base(kOne, 0u, 1u, 4u, 0u);
        GA2T_CHECK(run() == kOne && R32(kSelf + kBlend) == kOne);
        // a mode other than 2 and 5: the blend becomes 1.0
        for (uint32_t mode : {0u, 1u, 3u, 4u, 6u, 0xFFFFFFFFu, 0x80000002u, 10u})
        {
            base(kHalf, mode, 1u, 4u, 0u);
            GA2T_CHECK(run() == kOne && R32(kSelf + kBlend) == kOne);
        }
        for (uint32_t mode : {2u, 5u})
        {
            // kind 1: the word +0x168 against the holder's selected index (4)
            base(kHalf, mode, 1u, 4u, 0u);
            GA2T_CHECK(run() == kOne && R32(kSelf + kBlend) == kHalf);
            base(kHalf, mode, 1u, 5u, 0u);
            GA2T_CHECK(run() == kHalf && R32(kSelf + kBlend) == kHalf);
            base(kHalf, mode, 1u, 0xFFFFFFFCu, 0u);
            GA2T_CHECK(run() == kHalf);
            // the kind of the listing's constant: Game_GetSlotResult non-zero gives 1.0, zero the blend
            base(kHalf, mode, kKind, 4u, 7u);
            GA2T_CHECK(run() == kOne && R32(kSelf + kBlend) == kHalf);
            base(kHalf, mode, kKind, 4u, 0u);
            GA2T_CHECK(run() == kHalf && R32(kSelf + kBlend) == kHalf);
            base(kHalf, mode, kKind, 4u, 0x80000000u);
            GA2T_CHECK(run() == kOne);
            // the other discs' constant, other kinds: the blend (even with a non-zero result and a matching word +0x168)
            for (uint32_t kind : {kOtherKind, 0u, 2u, 0xBu, 0x13u, 0x15u, 0xFFFFFFFFu, 0x100u, 0x80000001u})
            {
                if (kind == kKind)
                    continue;
                base(kHalf, mode, kind, 4u, 7u);
                GA2T_CHECK(run() == kHalf && R32(kSelf + kBlend) == kHalf);
            }
        }
        // the blend float is returned bit for bit (a NaN pattern, a negative zero)
        for (uint32_t bits : {0x7FC00001u, 0x80000000u, 0x3F800001u, 0xBF800000u, 0u})
        {
            base(bits, 2u, 3u, 4u, 0u);
            GA2T_CHECK(run() == bits);
            base(bits, 3u, 3u, 4u, 0u);
            GA2T_CHECK(run() == kOne && R32(kSelf + kBlend) == kOne);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62BlendOfSlotKind);
#endif

#if !GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C06742
    int runW62BgmPlayerVfn7()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kMgr = 0x00920000u, kObj14 = 0x00921000u, kObj18 = 0x00922000u, kObj1C = 0x00923000u;
        // three Cg objects of kind 0 (word +8): flags, the words +0x38, +0x70, +0x74 given
        auto base = [&](uint32_t word0C, uint32_t flags14, uint32_t flags18, uint32_t flags1C) {
            installArena();
            beginCtx();
            W32(kSelf + 4, kMgr);
            W32(kSelf + 0xC, word0C);
            W32(kSelf + 0x14, kObj14);
            W32(kSelf + 0x18, kObj18);
            W32(kSelf + 0x1C, kObj1C);
            const uint32_t flags[] = {flags14, flags18, flags1C};
            const uint32_t objs[] = {kObj14, kObj18, kObj1C};
            for (int i = 0; i < 3; ++i)
            {
                W32(objs[i] + 8, 0u);
                W32(objs[i] + 0x10, flags[i]);
                W32(objs[i] + 0x38, 0xAABBCCDDu);
                W32(objs[i] + 0x70, 0x77u);
                W32(objs[i] + 0x74, 0x78u);
            }
        };
        auto run = [&]() { return COmakeBgmPlayer_vfn_7(gptr<void>(kSelf)); };
        // word +0xc set: Cg_Start mode 1 on +0x14 and +0x18 (clears bit 1, sets bits 0 and 29, word +0x38 cut to 24 bits, +0x70 and +0x74
        // cleared), then the visible flag (bit 29) of +0x1c cleared
        base(1u, 0x2u, 0x2u, 0xFFFFFFFFu);
        GA2T_CHECK(run() == 0u);
        for (uint32_t o : {kObj14, kObj18})
            GA2T_CHECK(R32(o + 0x10) == 0x20000001u && R32(o + 0x38) == 0x00BBCCDDu && R32(o + 0x70) == 0u && R32(o + 0x74) == 0u);
        GA2T_CHECK(R32(kObj1C + 0x10) == 0xDFFFFFFFu && R32(kObj1C + 0x38) == 0xAABBCCDDu && R32(kObj1C + 0x70) == 0x77u);
        // any non-zero word counts
        base(0x80000000u, 0x2u, 0x2u, 0x20000000u);
        GA2T_CHECK(run() == 0u && R32(kObj14 + 0x10) == 0x20000001u && R32(kObj18 + 0x10) == 0x20000001u && R32(kObj1C + 0x10) == 0u);
        // word +0xc zero: mode 2 (needs bit 29 set and bit 1 clear; sets bit 1 and clears bits 0 and 2, word +0x38 high byte set)
        base(0u, 0x20000000u, 0x20000001u, 0x20000000u);
        GA2T_CHECK(run() == 0u);
        GA2T_CHECK(R32(kObj14 + 0x10) == 0x20000002u && R32(kObj14 + 0x38) == 0xFFBBCCDDu && R32(kObj14 + 0x70) == 0u && R32(kObj14 + 0x74) == 0u);
        GA2T_CHECK(R32(kObj18 + 0x10) == 0x20000002u && R32(kObj18 + 0x38) == 0xFFBBCCDDu);
        GA2T_CHECK(R32(kObj1C + 0x10) == 0u);
        // mode 2 on objects that do not qualify (bit 29 clear / bit 1 set): untouched, the visible flag of +0x1c still cleared
        base(0u, 0x0u, 0x20000002u, 0x20000000u);
        GA2T_CHECK(run() == 0u && R32(kObj14 + 0x10) == 0u && R32(kObj14 + 0x38) == 0xAABBCCDDu && R32(kObj18 + 0x10) == 0x20000002u &&
                   R32(kObj18 + 0x38) == 0xAABBCCDDu && R32(kObj1C + 0x10) == 0u);
        // a missing object (null pointer) is refused by the callees
        base(1u, 0x2u, 0x2u, 0x20000000u);
        W32(kSelf + 0x14, 0u); W32(kSelf + 0x1C, 0u);
        GA2T_CHECK(run() == 0u && R32(kObj14 + 0x10) == 0x2u && R32(kObj18 + 0x10) == 0x20000001u && R32(kObj1C + 0x10) == 0x20000000u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62BgmPlayerVfn7);
#endif

    // ------------------------------------------------------------------------------------------------ C03537
    int runW62TvEffectVfn4()
    {
        CtxGuard guard;
        const int before = counters().failures;
        const uint32_t state = Axl_GetStateMember().addr;
        auto base = [&](float value, float rate, uint32_t limitWord) {
            installArena();
            beginCtx();
            W32(kSelf + 0x20, bitsOf(value));
            W32(kSelf + 0x28, bitsOf(rate));
            W32(state + 0xC, limitWord);
        };
        auto run = [&](float dt) { return AdvMode_CTvEffect_vfn_4(gptr<void>(kSelf), dt); };
        // 250 + 2 * 0.5 = 251, minus 100 until below it: 51
        base(250.0f, 2.0f, 100u);
        GA2T_CHECK(run(0.5f) == 1u && R32(kSelf + 0x20) == bitsOf(51.0f) && R32(kSelf + 0x28) == bitsOf(2.0f));
        // below the limit: only the step is added
        base(10.0f, 1.0f, 100u);
        GA2T_CHECK(run(2.5f) == 1u && R32(kSelf + 0x20) == bitsOf(12.5f));
        // exactly the limit: one subtraction down to 0 (the test is limit <= value)
        base(100.0f, 0.0f, 100u);
        GA2T_CHECK(run(7.0f) == 1u && R32(kSelf + 0x20) == bitsOf(0.0f));
        base(99.0f, 1.0f, 100u);
        GA2T_CHECK(run(1.0f) == 1u && R32(kSelf + 0x20) == bitsOf(0.0f));
        base(99.0f, 1.0f, 100u);
        GA2T_CHECK(run(0.5f) == 1u && R32(kSelf + 0x20) == bitsOf(99.5f));
        // a negative step and a negative value: never above the limit
        base(10.0f, 1.0f, 100u);
        GA2T_CHECK(run(-20.0f) == 1u && R32(kSelf + 0x20) == bitsOf(-10.0f));
        base(-5.0f, 0.0f, 3u);
        GA2T_CHECK(run(1.0f) == 1u && R32(kSelf + 0x20) == bitsOf(-5.0f));
        // many wraps
        base(1000.0f, 0.0f, 3u);
        GA2T_CHECK(run(1.0f) == 1u && R32(kSelf + 0x20) == bitsOf(1.0f)); // 1000 - 333 * 3
        // the limit word is unsigned: bit 31 set is 2^31 (word 0x80000000: halved 0x40000000, converted, doubled)
        base(3000000000.0f, 0.0f, 0x80000000u);
        GA2T_CHECK(run(0.0f) == 1u && R32(kSelf + 0x20) == bitsOf(852516352.0f)); // 3e9 - 2^31
        base(5000000000.0f, 0.0f, 0x80000000u);
        GA2T_CHECK(run(0.0f) == 1u && R32(kSelf + 0x20) == bitsOf(705032704.0f)); // 5e9 - 2 * 2^31
        // 0xC0000000 = 3 * 2^30: halved 0x60000000 (1610612736.0), doubled 3221225472.0
        base(5000000000.0f, 0.0f, 0xC0000000u);
        GA2T_CHECK(run(0.0f) == 1u && R32(kSelf + 0x20) == bitsOf(1778774528.0f)); // 5e9 - 3221225472
        // below the unsigned limit: untouched but for the step
        base(3000000000.0f, 0.0f, 0xC0000000u);
        GA2T_CHECK(run(0.0f) == 1u && R32(kSelf + 0x20) == bitsOf(3000000000.0f));
        // a limit word with bit 31 clear is the plain integer: 2e9 - 2^30 = 926258176
        base(2000000000.0f, 0.0f, 0x40000000u);
        GA2T_CHECK(run(0.0f) == 1u && R32(kSelf + 0x20) == bitsOf(926258176.0f));
        // dt is the float argument: the step is rate * dt as a single float product
        base(1.0f, 3.0f, 100u);
        GA2T_CHECK(run(fromBits(0x3E800000u)) == 1u && R32(kSelf + 0x20) == bitsOf(1.75f));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62TvEffectVfn4);
} // namespace tests
GA2_END_DISC_NS
