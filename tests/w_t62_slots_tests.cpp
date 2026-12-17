// Art-free tests of the wave t62 slot natives (compiled once per disc): the stream seeks that compare a word with a script byte
// (C02897, C02822, C07164), the Cg start of a table entry (C07141), the percentage reducers C07304 / C07305 and the link of the other
// slots to the slot of byte 0 (C07310). Expected values are worked out from the instruction listings (dossiers), not from the
// sources under test; the per-disc numbers below are the listings' offsets.
#include "ga2gen.h"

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
        [[maybe_unused]] void W8(uint32_t a, uint8_t v) { *mem(a) = v; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u, kHolder = 0x00900000u;
        constexpr uint32_t kBase = 0x00700000u; // the word +4 of the stream object: seek targets are kBase + the table word
        constexpr uint32_t kTable0 = 0x1234u;   // the stream's table word 0 (the word at block + 4)
        [[maybe_unused]] constexpr uint32_t kSlotA = 0x00910000u, kSlotB = 0x00911000u, kSlotC = 0x00912000u;

#if GA2_DISC_IS(EIGOU_1)
        [[maybe_unused]] constexpr uint32_t kIdxWord = 0x5FC, kAlive = 0x3EC, kCap = 0x208;
#else
        [[maybe_unused]] constexpr uint32_t kIdxWord = 0x554, kAlive = 0x3BC, kCap = 0x204;
#endif
        [[maybe_unused]] constexpr uint32_t kTable = 0x178; // the slot table of the holder (Game_GetTableWord174 / 178 are the same load per disc)

        // self -> inner -> block: the bytes 0 and 1 (Common_GetIndexedByte2 / 2B) are at block + 2 and + 3, the table word 0 at block + 4
        void seedStream(int8_t b0, int8_t b1)
        {
            W32(kSelf, kInner);
            W32(kInner + 4, kBase);
            W32(kInner + 8, kBlock);
            W32(kInner + 0x10, 0x55u);
            W8(kBlock + 2, static_cast<uint8_t>(b0));
            W8(kBlock + 3, static_cast<uint8_t>(b1));
            W32(kBlock + 4, kTable0);
            W32(kData_Holder_t62, kHolder);
        }
        // Common_SeekStream: +0x10 cleared, +8 = +4 + the table word
        bool seeked() { return R32(kInner + 8) == kBase + kTable0 && R32(kInner + 0x10) == 0u; }
        bool notSeeked() { return R32(kInner + 8) == kBlock && R32(kInner + 0x10) == 0x55u; }

        // the listings' reduction: dst - (low 32 bits of src * pct) / 100 (signed div), negative -> 0
        [[maybe_unused]] int32_t expectReduced(int32_t dst, int32_t src, int32_t pct)
        {
            const int64_t wide = static_cast<int64_t>(src) * pct;
            const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(wide & 0xFFFFFFFF));
            const int32_t q = product / 100;
            const int32_t r = static_cast<int32_t>(static_cast<uint32_t>(dst) - static_cast<uint32_t>(q));
            return r < 0 ? 0 : r;
        }

        // slots 2 (A), 3 (B) and 4 (C) of the table; the holder word kIdxWord is 4 (slot C); every slot alive with cap word `guard`
        [[maybe_unused]] void baseSlots(int8_t b0, int8_t b1, uint32_t guard)
        {
            installArena();
            beginCtx();
            seedStream(b0, b1);
            W32(kHolder + kIdxWord, 4u);
            W32(kHolder + kTable + 4 * 2, kSlotA);
            W32(kHolder + kTable + 4 * 3, kSlotB);
            W32(kHolder + kTable + 4 * 4, kSlotC);
            for (uint32_t s : {kSlotA, kSlotB, kSlotC})
            {
                W32(s + kAlive, 1u);
                W32(s + kCap, guard);
            }
        }
    }

    // ------------------------------------------------------------------------------------------------ C02897
    int runW62SeekHolderWord()
    {
        CtxGuard guard;
        const int before = counters().failures;
        // the listings' holder word offsets of the object (zettai / mugen-2 0x828, mugen-1 / eigou-2 0xce0, eigou-1 0xecc)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kObjOff = 0xECC;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kObjOff = 0xCE0;
#else
        constexpr uint32_t kObjOff = 0x828;
#endif
        constexpr uint32_t kRight = 0x00920000u, kDecoy1 = 0x00921000u, kDecoy2 = 0x00922000u, kDecoy3 = 0x00923000u;
        // the right object holds `word`, the objects of the other discs' offsets hold `decoy`
        auto run = [&](int8_t b0, uint32_t word, uint32_t decoy) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + 0x828, kDecoy1);
            W32(kHolder + 0xCE0, kDecoy2);
            W32(kHolder + 0xECC, kDecoy3);
            W32(kHolder + kObjOff, kRight);
            for (uint32_t d : {kDecoy1, kDecoy2, kDecoy3})
                W32(d + 0x17C, decoy);
            W32(kRight + 0x17C, word);
            return Game_SeekStreamIfHolderWord17CIsByte0_C02897(gptr<void>(kSelf));
        };
        GA2T_CHECK(run(5, 5u, 9u) == 0u && seeked());
        GA2T_CHECK(run(5, 6u, 5u) == 0u && notSeeked());
        GA2T_CHECK(run(0, 0u, 1u) == 0u && seeked());
        GA2T_CHECK(run(-1, 0xFFFFFFFFu, 0u) == 0u && seeked());   // the byte is sign extended
        GA2T_CHECK(run(-1, 0xFFu, 0xFFFFFFFFu) == 0u && notSeeked());
        GA2T_CHECK(run(-128, 0xFFFFFF80u, 0u) == 0u && seeked());
        GA2T_CHECK(run(-128, 0x80u, 0xFFFFFF80u) == 0u && notSeeked());
        GA2T_CHECK(run(127, 127u, 0u) == 0u && seeked());
        GA2T_CHECK(run(127, 0x7F00007Fu, 127u) == 0u && notSeeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62SeekHolderWord);

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02822
    int runW62SeekSlotWord()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kWord = 0x354; // the word Game_GetWord2F4 reads on eigou-1
        auto base = [&](int8_t b0, int8_t b1, uint32_t word) {
            baseSlots(b0, b1, 7u);
            for (uint32_t s : {kSlotA, kSlotB, kSlotC})
                W32(s + kWord, 0x42u);
            W32(kSlotA + kWord, word);
        };
        auto run = [&]() { return Game_SeekStreamIfSlotWord354IsByte1_C02822(gptr<void>(kSelf)); };
        base(2, 9, 9u);
        GA2T_CHECK(run() == 0u && seeked());
        base(2, 9, 8u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, 0, 0u);
        GA2T_CHECK(run() == 0u && seeked());
        base(2, -1, 0xFFFFFFFFu);
        GA2T_CHECK(run() == 0u && seeked());
        base(2, -1, 0xFFu);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, -128, 0xFFFFFF80u);
        GA2T_CHECK(run() == 0u && seeked());
        // the other slots' words do not count (byte 1 equals theirs)
        base(2, 0x42, 1u);
        GA2T_CHECK(run() == 0u && notSeeked());
        // byte 0 selects the slot: 3 is slot B
        base(3, 0x42, 1u);
        GA2T_CHECK(run() == 0u && seeked());
        // slot missing / not alive / cap word not positive
        base(2, 9, 9u); W32(kHolder + kTable + 4 * 2, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, 9, 9u); W32(kSlotA + kAlive, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, 9, 9u); W32(kSlotA + kAlive, 0x80000000u);
        GA2T_CHECK(run() == 0u && seeked());
        base(2, 9, 9u); W32(kSlotA + kCap, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, 9, 9u); W32(kSlotA + kCap, 0xFFFFFFF9u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, 9, 9u); W32(kSlotA + kCap, 0x80000000u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(2, 9, 9u); W32(kSlotA + kCap, 0x7FFFFFFFu);
        GA2T_CHECK(run() == 0u && seeked());
        // byte 0 negative: the slot of the holder word (4 = slot C), when that is positive
        base(-1, 9, 1u); W32(kSlotC + kWord, 9u);
        GA2T_CHECK(run() == 0u && seeked());
        base(-1, 9, 9u);
        GA2T_CHECK(run() == 0u && notSeeked()); // slot A's word is not looked at
        base(-1, 9, 1u); W32(kSlotC + kWord, 9u); W32(kHolder + kIdxWord, 0u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(-1, 9, 1u); W32(kSlotC + kWord, 9u); W32(kHolder + kIdxWord, 0xFFFFFFFDu);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(-128, 9, 1u); W32(kSlotB + kWord, 9u); W32(kHolder + kIdxWord, 3u);
        GA2T_CHECK(run() == 0u && seeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62SeekSlotWord);
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C07164 / C07141
    namespace
    {
        constexpr uint32_t kOther = 0x00930000u, kMgr = 0x00940000u, kObjA = 0x00950000u, kObjB = 0x00951000u;
        // the table word of the byte b at other + 0x10 + 4 b (the index is a 32-bit scaled sum, so a negative byte reaches below)
        uint32_t entryAddr(int32_t b) { return kOther + 0x10u + 4u * static_cast<uint32_t>(b); }
    }

    int runW62SeekCgFlag()
    {
        CtxGuard guard;
        const int before = counters().failures;
        auto base = [&](int8_t b0, uint32_t flagsA) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + 0x458, kMgr);
            W32(entryAddr(b0), kObjA);
            W32(kObjA + 0x10, flagsA);
            W32(kObjB + 0x10, 0xFFFFFFFFu);
        };
        auto run = [&]() { return Game_SeekStreamIfCgFlag2OfTableEntry_C07164(gptr<void>(kSelf), gptr<void>(kOther)); };
        base(3, 2u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0x20000002u);
        GA2T_CHECK(run() == 0u && seeked());
        base(3, 0xFFFFFFFDu); // bit 1 clear
        GA2T_CHECK(run() == 0u && notSeeked());
        base(3, 1u);
        GA2T_CHECK(run() == 0u && notSeeked());
        base(0, 2u);
        GA2T_CHECK(run() == 0u && seeked());
        base(-1, 2u); // other + 0x10 - 4
        GA2T_CHECK(run() == 0u && seeked() && entryAddr(-1) == kOther + 0xCu);
        base(-128, 2u);
        GA2T_CHECK(run() == 0u && seeked() && entryAddr(-128) == kOther + 0x10u - 512u);
        base(127, 2u);
        GA2T_CHECK(run() == 0u && seeked());
        // no entry for the byte: the entries of the neighbours do not count
        base(3, 2u); W32(entryAddr(3), 0u); W32(entryAddr(2), kObjB); W32(entryAddr(4), kObjB); W32(kObjB + 0x10, 2u);
        GA2T_CHECK(run() == 0u && notSeeked());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62SeekCgFlag);

    int runW62FillAndStartCg()
    {
        CtxGuard guard;
        const int before = counters().failures;
        auto base = [&](int8_t b0) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + 0x458, kMgr);
            // the object kObjA: kind 0, flags with bit 1 set, word +0x74 set (Cg_Start mode 1 clears bit 1, sets bits 0 and 29,
            // stores t = 0.0 at +0x74 and 0 at +0x70)
            W32(kObjA + 8, 0u);
            W32(kObjA + 0x10, 0x00000002u);
            W32(kObjA + 0x70, 0x77u);
            W32(kObjA + 0x74, 0x78u);
            W32(entryAddr(b0), kObjA);
            W32(kOther + 0x6C, 0xA5A5A5A5u); // just below and above the filled range
            W32(kOther + 0xB0, 0xA5A5A5A5u);
            W32(entryAddr(b0), kObjA);
        };
        auto started = [&]() { return R32(kObjA + 0x10) == 0x20000001u && R32(kObjA + 0x74) == 0u && R32(kObjA + 0x70) == 0u; };
        auto untouchedObj = [&]() { return R32(kObjA + 0x10) == 2u && R32(kObjA + 0x74) == 0x78u && R32(kObjA + 0x70) == 0x77u; };
        auto run = [&]() { return Game_FillOnesAndStartCgOfTableEntry_C07141(gptr<void>(kSelf), gptr<void>(kOther)); };
        // byte 3: the entry at other + 0x1c (outside the filled range): started
        base(3);
        GA2T_CHECK(run() == 0u && started());
        for (uint32_t off = 0x70; off <= 0xAC; off += 4)
            GA2T_CHECK(R32(kOther + off) == 1u);
        GA2T_CHECK(R32(kOther + 0x6C) == 0xA5A5A5A5u && R32(kOther + 0xB0) == 0xA5A5A5A5u);
        // no entry: nothing started, the words are filled anyway
        base(3); W32(entryAddr(3), 0u);
        GA2T_CHECK(run() == 0u && untouchedObj());
        for (uint32_t off = 0x70; off <= 0xAC; off += 4)
            GA2T_CHECK(R32(kOther + off) == 1u);
        // byte 24: its table word is other + 0x70, which the fill has set to 1 before it is read: Cg_Start runs on the object at
        // address 1 (kind word at 9 is 0, flags at 0x11)
        base(24);
        W32(1u + 8u, 0u); W32(1u + 0x10, 0u);
        GA2T_CHECK(run() == 0u && R32(kOther + 0x70) == 1u && untouchedObj());
        GA2T_CHECK(R32(1u + 0x10) == 0x20000001u);
        // byte 39: the last table word inside the filled range (other + 0xac)
        base(39);
        W32(1u + 8u, 0u); W32(1u + 0x10, 0u);
        GA2T_CHECK(run() == 0u && R32(kOther + 0xAC) == 1u && R32(1u + 0x10) == 0x20000001u && untouchedObj());
        // byte 40: other + 0xb0 is outside the filled range and keeps its entry
        base(40);
        GA2T_CHECK(run() == 0u && started());
        // negative byte: other + 0x10 + 4 b
        base(-1);
        GA2T_CHECK(run() == 0u && started());
        base(-128);
        GA2T_CHECK(run() == 0u && started());
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62FillAndStartCg);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    // ------------------------------------------------------------------------------------------------ C07304 / C07305
    namespace
    {
        // one reducer: src (percentage base) and dst (reduced) words of the slot, the cap word 0x204 being the guard
        template <class Fn>
        void checkReducer(Fn run, uint32_t srcOff, uint32_t dstOff)
        {
            const int32_t srcs[] = {1000, 1, 0, -50, 99, 0x7FFFFFFF, static_cast<int32_t>(0x80000000u), 123456789, -1, 100};
            const int8_t pcts[] = {0, 10, 50, 100, 33, -10, 127, -128, 1, 99, -1};
            const int32_t dsts[] = {1, 500, 5000, 0x7FFFFFFF, 0, -7};
            for (int32_t src : srcs)
                for (int8_t pct : pcts)
                    for (int32_t dst : dsts)
                    {
                        baseSlots(2, pct, 7u);
                        for (uint32_t s : {kSlotA, kSlotB, kSlotC})
                        {
                            W32(s + srcOff, static_cast<uint32_t>(src));
                            W32(s + dstOff, static_cast<uint32_t>(dst));
                        }
                        GA2T_CHECK(run() == 0u);
                        GA2T_CHECK(R32(kSlotA + dstOff) == static_cast<uint32_t>(expectReduced(dst, src, pct)));
                        GA2T_CHECK(R32(kSlotA + srcOff) == static_cast<uint32_t>(src));
                        GA2T_CHECK(R32(kSlotB + dstOff) == static_cast<uint32_t>(dst) && R32(kSlotC + dstOff) == static_cast<uint32_t>(dst));
                    }
            auto seedWords = [&](int8_t b0, uint32_t guard) {
                baseSlots(b0, 50, guard);
                for (uint32_t s : {kSlotA, kSlotB, kSlotC})
                {
                    W32(s + srcOff, 1000u);
                    W32(s + dstOff, 1000u);
                }
            };
            // byte 0 negative: the slot of the holder word (4 = slot C), when that word is positive
            seedWords(-1, 7u);
            GA2T_CHECK(run() == 0u && R32(kSlotC + dstOff) == 500u && R32(kSlotA + dstOff) == 1000u && R32(kSlotB + dstOff) == 1000u);
            seedWords(-1, 7u); W32(kHolder + kIdxWord, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotC + dstOff) == 1000u && R32(kSlotA + dstOff) == 1000u);
            seedWords(-1, 7u); W32(kHolder + kIdxWord, 0xFFFFFFFDu);
            GA2T_CHECK(run() == 0u && R32(kSlotC + dstOff) == 1000u);
            seedWords(-128, 7u); W32(kHolder + kIdxWord, 3u);
            GA2T_CHECK(run() == 0u && R32(kSlotB + dstOff) == 500u && R32(kSlotC + dstOff) == 1000u);
            // slot missing, not alive, guard word
            seedWords(2, 7u); W32(kHolder + kTable + 4 * 2, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u && R32(kSlotB + dstOff) == 1000u && R32(kSlotC + dstOff) == 1000u);
            seedWords(2, 7u); W32(kSlotA + kAlive, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
            seedWords(2, 7u); W32(kSlotA + kAlive, 0x80000000u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 500u);
            seedWords(2, 0u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
            seedWords(2, 0xFFFFFFF9u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
            seedWords(2, 0x80000000u);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
            seedWords(2, 0x7FFFFFFFu);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 500u);
            // the percentage is byte 1 (a signed byte)
            seedWords(2, 7u); seedStream(2, 0);
            GA2T_CHECK(run() == 0u && R32(kSlotA + dstOff) == 1000u);
        }
    }

    int runW62ReducersC07304C07305()
    {
        CtxGuard guard;
        const int before = counters().failures;
        checkReducer([&]() { return Game_ReduceSlotWord210ByPercentOfWord20C_C07304(gptr<void>(kSelf)); }, 0x20Cu, 0x210u);
        checkReducer([&]() { return Game_ReduceSlotWord21CByPercentOfWord218_C07305(gptr<void>(kSelf)); }, 0x218u, 0x21Cu);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62ReducersC07304C07305);

    // ------------------------------------------------------------------------------------------------ C07310
    int runW62LinkOthersToSlot()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSlotBase = 0x00920000u;
        auto slotAt = [](uint32_t i) { return kSlotBase + i * 0x1000u; };
        // slots at the table words 2 (A), 3, 4, 77, 78, 79, 98 and 99; each one alive with the word +0x16c = 1, the link word +0x378 = 0x77
        auto base = [&](int8_t b0) {
            installArena();
            beginCtx();
            seedStream(b0, 0);
            W32(kHolder + 0x554, 9u);
            for (uint32_t i : {2u, 3u, 4u, 77u, 78u, 79u, 98u, 99u})
            {
                W32(kHolder + kTable + 4 * i, slotAt(i));
                W32(slotAt(i) + 0x3BC, 1u);
                W32(slotAt(i) + 0x16C, 1u);
                W32(slotAt(i) + 0x378, 0x77u);
                W32(slotAt(i) + 0x33C, 0x66u);
                W32(slotAt(i) + 0x234, 0x55u);
                W32(slotAt(i) + 0x168, 5u);
            }
        };
        // Game_SetSelectionLink_C07299 with the flag 3 and the target: the flag word +0x33c, the cleared word +0x234, the link +0x340
        auto linked = [&](uint32_t s, uint32_t target) {
            return R32(s + 0x378) == 0u && R32(s + 0x33C) == 3u && R32(s + 0x234) == 0u && R32(s + 0x340) == target;
        };
        auto untouched = [&](uint32_t s) { return R32(s + 0x378) == 0x77u && R32(s + 0x33C) == 0x66u && R32(s + 0x234) == 0x55u; };
        auto run = [&]() { return Game_LinkOtherSlotsToSlot_C07310(gptr<void>(kSelf)); };
        // slot A = table word 2: every other slot at table words 0..78 is linked to it, 79 and above are not visited
        base(2);
        GA2T_CHECK(run() == 0u);
        GA2T_CHECK(untouched(slotAt(2)) && linked(slotAt(3), slotAt(2)) && linked(slotAt(4), slotAt(2)) && linked(slotAt(77), slotAt(2)) &&
                   linked(slotAt(78), slotAt(2)) && untouched(slotAt(79)) && untouched(slotAt(98)) && untouched(slotAt(99)));
        // word +0x16c: 1 and 0x33 pass, 0x3d, 2 and 0 do not
        base(2); W32(slotAt(3) + 0x16C, 0x33u); W32(slotAt(4) + 0x16C, 0x3Du); W32(slotAt(77) + 0x16C, 2u); W32(slotAt(78) + 0x16C, 0u);
        GA2T_CHECK(run() == 0u && linked(slotAt(3), slotAt(2)) && untouched(slotAt(4)) && untouched(slotAt(77)) && untouched(slotAt(78)));
        // not alive
        base(2); W32(slotAt(3) + 0x3BC, 0u); W32(slotAt(4) + 0x3BC, 0x80000000u);
        GA2T_CHECK(run() == 0u && untouched(slotAt(3)) && linked(slotAt(4), slotAt(2)));
        // a slot that is the same entry as A under another table word is skipped as well
        base(2); W32(kHolder + kTable + 4 * 77, slotAt(2));
        GA2T_CHECK(run() == 0u && untouched(slotAt(2)) && untouched(slotAt(77)) && linked(slotAt(3), slotAt(2)));
        // byte 0 negative: nothing at all (the holder word is not used)
        base(-1);
        GA2T_CHECK(run() == 0u && untouched(slotAt(2)) && untouched(slotAt(3)) && untouched(slotAt(4)) && untouched(slotAt(78)));
        base(-128);
        GA2T_CHECK(run() == 0u && untouched(slotAt(3)));
        // byte 0 = 0: table word 0 is missing, every existing slot links to 0
        base(0);
        GA2T_CHECK(run() == 0u && linked(slotAt(2), 0u) && linked(slotAt(3), 0u) && linked(slotAt(78), 0u) && untouched(slotAt(79)));
        // slot A = table word 79: the others up to table word 78 link to it
        base(79);
        GA2T_CHECK(run() == 0u && linked(slotAt(2), slotAt(79)) && linked(slotAt(78), slotAt(79)) && untouched(slotAt(79)) && untouched(slotAt(98)));
        // slot A = table word 99 (a valid byte): linked to by 0..78
        base(99);
        GA2T_CHECK(run() == 0u && linked(slotAt(2), slotAt(99)) && linked(slotAt(78), slotAt(99)) && untouched(slotAt(98)) && untouched(slotAt(99)));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW62LinkOthersToSlot);
#endif
} // namespace tests
GA2_END_DISC_NS
