// Tests of the wave t38 selection link setters (art-free, synthetic guest memory; expected values from the instruction
// listings: C06890 on zettai and mugen-2, C07299 on mugen-1 and eigou-2, C02147 on eigou-1).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t11.h"
#include "ga2/field.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }
        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        constexpr uint32_t kFill = 0x5A5A5A5Au;
        constexpr uint32_t S = 0x00140000u, G = 0x00150000u, T = 0x00160000u, E = 0x00152000u;
    } // namespace

#if !GA2_DISC_IS(EIGOU_1)
    int runW38SelectionLink()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kClearA = 0x1FC, kClearB = 0x304, kFlag = 0x2F8, kSel = 0x544, kEntry = 0xA9C, kEntryWord = 0x364,
                           kLink = 0x2FC, kBlend = 0x5EC, kPending = 0x9B0, kBlendSrc = 0xABC, kShowA = 0xAAC, kShowB = 0xAD0,
                           kState = 0x2F4, kRandomize = 0x1F4, kTail = 0x168, kTable = 0x174, kSlot = 0x9B4, kFloat = 0x36C;
#else
        constexpr uint32_t kClearA = 0x234, kClearB = 0x348, kFlag = 0x33C, kSel = 0x554, kEntry = 0xC4C, kEntryWord = 0x3BC,
                           kLink = 0x340, kBlend = 0x648, kPending = 0xAA0, kBlendSrc = 0xC80, kShowA = 0xC74, kShowB = 0xCA0,
                           kState = 0x334, kRandomize = 0x22C, kTail = 0x170, kTable = 0x178, kSlot = 0xAA4, kFloat = 0x3C8;
#endif
        struct In
        {
            int32_t cur, selected, lock;
            uint32_t entry;    // the entry word of self (0: none)
            uint32_t entryWord; // the word the entry must have set
            int64_t target;
            int32_t flag;
        };
        auto setup = [&](const In &in) {
            installArena();
            beginCtx();
            wr(kData_GamePtr_2cca6c, G);
            for (uint32_t o = 0; o < 0x1000; o += 4)
                wr(S + o, kFill);
            wr(G + kSel, static_cast<uint32_t>(in.selected));
            wr(S + 0x168, static_cast<uint32_t>(in.cur));
            wr(S + 0x160, static_cast<uint32_t>(in.lock));
            wr(S + kEntry, in.entry);
            if (in.entry != 0)
                wr(in.entry + kEntryWord, in.entryWord);
            wr(S + kBlendSrc, 0x33333333u);
            wr(S + kRandomize, 0u);
            wr(S + kTail, static_cast<uint32_t>(in.cur));
        };
        auto call = [&](const In &in) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            Game_SetSelectionLink_C06890(gptr<void>(S), in.flag, in.target);
#else
            Game_SetSelectionLink_C07299(gptr<void>(S), in.flag, in.target);
#endif
        };
        auto common = [&](const In &in) {
            GA2T_CHECK(rd(S + kClearA) == 0u && rd(S + kClearB) == 0u);
            GA2T_CHECK(rd(S + kFlag) == static_cast<uint32_t>(in.flag));
            // the scene state step (phase 1 gives state 1; the phases 0 and 5 and above leave the word)
            if (in.flag == 0)
                GA2T_CHECK(rd(S + kState) == 0u);
            else if (in.flag == 1)
                GA2T_CHECK(rd(S + kState) == 1u);
            else
                GA2T_CHECK(rd(S + kState) == kFill);
        };
        const uint32_t low = 0x12345678u;
        const int64_t t = low;

        // the current index is not the selected one: only the link and the blend word
        for (int32_t flag : {1, 5, 0, -1})
        {
            const In in{1, 2, 0, E, 1u, t, flag};
            setup(in);
            call(in);
            common(in);
            GA2T_CHECK(rd(S + kLink) == low && rd(S + kBlend) == 0u);
            GA2T_CHECK(rd(S + kPending) == kFill && rd(S + kShowA) == kFill && rd(S + kShowB) == kFill);
        }
        // equal indexes, but a lock, no entry word, or an entry without its word: link, blend and pending are cleared
        const In clears[] = {{7, 7, 1, E, 1u, t, 1}, {7, 7, 0, 0u, 0u, t, 1}, {7, 7, 0, E, 0u, t, 1}, {7, 7, -5, E, 1u, t, 1}};
        for (const In &in : clears)
        {
            setup(in);
            call(in);
            common(in);
            GA2T_CHECK(rd(S + kLink) == low && rd(S + kBlend) == 0u && rd(S + kPending) == 0u);
            GA2T_CHECK(rd(S + kShowA) == kFill && rd(S + kShowB) == kFill);
        }
        // the entry has its word: a different target is pending, the same target is taken over
        {
            const In in{7, 7, 0, E, 1u, t, 1};
            setup(in);
            call(in);
            common(in);
            GA2T_CHECK(rd(S + kLink) == low && rd(S + kBlend) == 0u && rd(S + kPending) == 1u);
            GA2T_CHECK(rd(S + kShowA) == kFill && rd(S + kShowB) == kFill);
        }
        {
            const In in{7, 7, 0, E, 0x80000000u, static_cast<int64_t>(E), 1};
            setup(in);
            call(in);
            common(in);
            GA2T_CHECK(rd(S + kLink) == E && rd(S + kBlend) == 0x33333333u && rd(S + kPending) == 0u);
            GA2T_CHECK(rd(S + kShowA) == 1u && rd(S + kShowB) == 1u);
        }
        // the target is compared as a 64 bit register: the same low word with other upper bits is another target
        for (uint64_t upper : {0x100000000ull, 0xFFFFFFFF00000000ull, 0x8000000000000000ull})
        {
            const In in{7, 7, 0, E, 1u, static_cast<int64_t>(upper | E), 1};
            setup(in);
            call(in);
            GA2T_CHECK(rd(S + kLink) == E && rd(S + kBlend) == 0u && rd(S + kPending) == 1u);
            GA2T_CHECK(rd(S + kShowA) == kFill);
        }
        // flag 0: the state word is cleared and, with the randomize word set, the float pair changes
        {
            const In in{1, 2, 0, E, 1u, t, 0};
            setup(in);
            wr(S + kRandomize, 0u);
            wr(S + kFloat, 0u);
            wr(S + kFloat + 4, 0u);
            call(in);
            GA2T_CHECK(rd(S + kFloat) == 0u && rd(S + kFloat + 4) == 0u && rd(S + kState) == 0u);
            setup(in);
            wr(S + kRandomize, 5u);
            wr(S + kFloat, 0u);
            wr(S + kFloat + 4, 0u);
            call(in);
            GA2T_CHECK(rd(S + kFloat) == 0x358637BDu); // 0.0 + 1e-6
            GA2T_CHECK(rd(S + kFloat + 4) != 0u && rd(S + kState) == 0u);
            // flag 1: the randomize word is not looked at
            const In one{1, 2, 0, E, 1u, t, 1};
            setup(one);
            wr(S + kRandomize, 5u);
            wr(S + kFloat, 0u);
            call(one);
            GA2T_CHECK(rd(S + kFloat) == 0u);
        }
        // the tail: with the mode word 3 the record the game's selected index names has its slot word cleared
        {
            constexpr uint32_t slotObject = 0x00170000u;
            const In in{3, 3, 0, E, 1u, t, 1};
            setup(in);
            wr(G + kTable + 4u * 3u, slotObject);
            wr(slotObject + kSlot, 0x77u);
            call(in);
            GA2T_CHECK(rd(slotObject + kSlot) == 0u);
            // not 3: left
            const In other{3, 3, 0, E, 1u, t, 1};
            setup(other);
            wr(S + kTail, 2u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            wr(S + 0x168, 4u);
            wr(G + kSel, 4u);
            wr(G + kTable + 4u * 4u, slotObject);
#else
            wr(G + kTable + 4u * 3u, slotObject);
#endif
            wr(slotObject + kSlot, 0x77u);
            call(other);
            GA2T_CHECK(rd(slotObject + kSlot) == 0x77u);
        }
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        // mugen-1 and eigou-2: no table lookup for an index of 0 or less, and no store without a record
        for (int32_t index : {0, -1, -0x7FFFFFFF})
        {
            const In in{index, index, 0, E, 1u, t, 1};
            setup(in);
            wr(S + kTail, 3u);
            wr(G + kTable + 0u, 0x00170000u);
            wr(0x00170000u + kSlot, 0x77u);
            call(in);
            GA2T_CHECK(rd(0x00170000u + kSlot) == 0x77u);
        }
        {
            const In in{4, 4, 0, E, 1u, t, 1};
            setup(in);
            wr(S + kTail, 3u);
            call(in); // the table word of index 4 is 0
            GA2T_CHECK(rd(S + kState) == 1u);
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38SelectionLink);
#endif

#if GA2_DISC_IS(EIGOU_1)
    int runW38SelectionLinkEigou1()
    {
        const int before = counters().failures;
        constexpr uint32_t kClearA = 0x240, kClearB = 0x36C, kFlag = 0x35C, kSel = 0x5FC, kEntry = 0xD4C, kEntryWord = 0x3EC,
                           kLink = 0x360, kBlend = 0x720, kPending = 0xBA0, kBlendSrc = 0xD80, kShowA = 0xD74, kShowB = 0xDA0,
                           kState = 0x354, kRandomize = 0x238, kTail = 0x170, kTable = 0x178, kSlot = 0xBA4, kOwner = 0x368;
        auto setup = [&](int32_t cur, int32_t selected, int32_t lock, uint32_t entry, uint32_t entryWord) {
            installArena();
            beginCtx();
            wr(kData_GamePtr_2cca6c, G);
            for (uint32_t o = 0; o < 0x1000; o += 4)
                wr(S + o, kFill);
            wr(G + kSel, static_cast<uint32_t>(selected));
            wr(S + 0x168, static_cast<uint32_t>(cur));
            wr(S + 0x160, static_cast<uint32_t>(lock));
            wr(S + kEntry, entry);
            if (entry != 0)
                wr(entry + kEntryWord, entryWord);
            wr(S + kBlendSrc, 0x33333333u);
            wr(S + kRandomize, 0u);
            wr(S + kTail, static_cast<uint32_t>(cur));
        };
        const uint32_t low = 0x12345678u;
        const int64_t t = low;
        // the link part is the one of C06890 (see runW38SelectionLink)
        setup(1, 2, 0, E, 1u);
        Game_SetSelectionLink_C02147(gptr<void>(S), 1, t, 0, 0);
        GA2T_CHECK(rd(S + kClearA) == 0u && rd(S + kClearB) == 0u && rd(S + kFlag) == 1u && rd(S + kState) == 1u);
        GA2T_CHECK(rd(S + kLink) == low && rd(S + kBlend) == 0u && rd(S + kPending) == kFill);
        GA2T_CHECK(rd(S + kOwner) == kFill); // propagate 0: the owner word is not written
        const struct { int32_t lock; uint32_t entry; uint32_t word; } clears[] = {{1, E, 1u}, {0, 0u, 0u}, {0, E, 0u}};
        for (const auto &c : clears)
        {
            setup(7, 7, c.lock, c.entry, c.word);
            Game_SetSelectionLink_C02147(gptr<void>(S), 1, t, 0, 0);
            GA2T_CHECK(rd(S + kLink) == low && rd(S + kBlend) == 0u && rd(S + kPending) == 0u);
            GA2T_CHECK(rd(S + kShowA) == kFill && rd(S + kShowB) == kFill);
        }
        setup(7, 7, 0, E, 1u);
        Game_SetSelectionLink_C02147(gptr<void>(S), 1, t, 0, 0);
        GA2T_CHECK(rd(S + kLink) == low && rd(S + kBlend) == 0u && rd(S + kPending) == 1u && rd(S + kShowA) == kFill);
        setup(7, 7, 0, E, 1u);
        Game_SetSelectionLink_C02147(gptr<void>(S), 1, static_cast<int64_t>(E), 0, 0);
        GA2T_CHECK(rd(S + kLink) == E && rd(S + kBlend) == 0x33333333u && rd(S + kPending) == 0u);
        GA2T_CHECK(rd(S + kShowA) == 1u && rd(S + kShowB) == 1u);
        for (uint64_t upper : {0x100000000ull, 0xFFFFFFFF00000000ull})
        {
            setup(7, 7, 0, E, 1u);
            Game_SetSelectionLink_C02147(gptr<void>(S), 1, static_cast<int64_t>(upper | E), 0, 0);
            GA2T_CHECK(rd(S + kLink) == E && rd(S + kBlend) == 0u && rd(S + kPending) == 1u && rd(S + kShowA) == kFill);
        }
        // flag 0: the state word is cleared and the randomize word is looked at
        setup(1, 2, 0, E, 1u);
        wr(S + kRandomize, 5u);
        wr(S + 0x3F8, 0u);
        Game_SetSelectionLink_C02147(gptr<void>(S), 0, t, 0, 0);
        GA2T_CHECK(rd(S + kState) == 0u && rd(S + 0x3F8) == 0x358637BDu);
        // the tail slot
        {
            constexpr uint32_t slotObject = 0x00170000u;
            setup(3, 3, 0, E, 1u);
            wr(G + kTable + 4u * 3u, slotObject);
            wr(slotObject + kSlot, 0x77u);
            Game_SetSelectionLink_C02147(gptr<void>(S), 1, t, 0, 0);
            GA2T_CHECK(rd(slotObject + kSlot) == 0u);
            setup(3, 3, 0, E, 1u);
            wr(S + kTail, 2u);
            wr(G + kTable + 4u * 3u, slotObject);
            wr(slotObject + kSlot, 0x77u);
            Game_SetSelectionLink_C02147(gptr<void>(S), 1, t, 0, 0);
            GA2T_CHECK(rd(slotObject + kSlot) == 0x77u);
            for (int32_t index : {0, -1})
            {
                setup(index, index, 0, E, 1u);
                wr(S + kTail, 3u);
                wr(G + kTable + 0u, slotObject);
                wr(slotObject + kSlot, 0x77u);
                Game_SetSelectionLink_C02147(gptr<void>(S), 1, t, 0, 0);
                GA2T_CHECK(rd(slotObject + kSlot) == 0x77u);
            }
        }
        // the owner word and the walk over the table (propagate non-zero)
        constexpr uint32_t other = 0x00180000u;
        auto prepare = [&](int32_t flag, int32_t selfWord16c, int32_t targetWord16c, uint32_t s21c, uint32_t s218) {
            setup(1, 2, 0, E, 1u); // cur != selected: the link becomes the target
            wr(S + 0x16C, static_cast<uint32_t>(selfWord16c));
            wr(T + 0x16C, static_cast<uint32_t>(targetWord16c));
            wr(S + 0x21C, s21c);
            wr(S + 0x218, s218);
            (void)flag;
        };
        // owner: flag not 3 -> self
        prepare(2, 0, 0, 1, 1);
        Game_SetSelectionLink_C02147(gptr<void>(S), 2, static_cast<int64_t>(T), 1, 0);
        GA2T_CHECK(rd(S + kOwner) == S);
        // flag 3: self counts as zero or limit (0x3c) -> target
        for (int32_t w : {0, 0x3C})
        {
            prepare(3, w, 5, 1, 2);
            Game_SetSelectionLink_C02147(gptr<void>(S), 3, static_cast<int64_t>(T), 1, 0);
            GA2T_CHECK(rd(S + kOwner) == T);
        }
        // self not, the target not -> target
        prepare(3, 5, 5, 1, 2);
        Game_SetSelectionLink_C02147(gptr<void>(S), 3, static_cast<int64_t>(T), 1, 0);
        GA2T_CHECK(rd(S + kOwner) == T);
        // self not, the target is (0 or 0x3c): +0x21c against +0x218 decides (differ -> self, equal -> target)
        for (int32_t w : {0, 0x3C})
        {
            prepare(3, 5, w, 1, 2);
            Game_SetSelectionLink_C02147(gptr<void>(S), 3, static_cast<int64_t>(T), 1, 0);
            GA2T_CHECK(rd(S + kOwner) == S);
            prepare(3, 5, w, 2, 2);
            Game_SetSelectionLink_C02147(gptr<void>(S), 3, static_cast<int64_t>(T), 1, 0);
            GA2T_CHECK(rd(S + kOwner) == T);
        }
        // propagate 0: no owner
        prepare(2, 0, 0, 1, 1);
        Game_SetSelectionLink_C02147(gptr<void>(S), 2, static_cast<int64_t>(T), 0, 0);
        GA2T_CHECK(rd(S + kOwner) == kFill);

        // the walk over the 100 table entries: the entry W is updated (its flag word set by the recursive call) only when all
        // the conditions hold
        constexpr uint32_t W = 0x00190000u;
        auto walk = [&](int32_t flag, int64_t target, int64_t recursed, uint32_t index, auto tweak) {
            setup(1, 2, 0, E, 1u);
            wr(S + 0x16C, 5u);
            wr(T + 0x16C, 0u);
            wr(S + 0x21C, 1u);
            wr(S + 0x218, 2u);
            wr(G + kTable + 4u * index, W);
            wr(W + 0x184, 1u);
            wr(W + 0x3EC, 1u);
            wr(W + 0x208, 1u);
            wr(W + 0x368, S);
            wr(W + 0x16C, flag == 3 ? 5u : 0u);
            wr(W + 0x398, 0u);
            wr(W + 0x354, 0u);
            wr(W + 0x21C, 1u);
            wr(W + 0x218, 2u);
            wr(W + 0x168, 99u);
            wr(W + 0x35C, kFill);
            tweak();
            Game_SetSelectionLink_C02147(gptr<void>(S), flag, target, 1, recursed);
            return rd(W + 0x35C) == static_cast<uint32_t>(flag);
        };
        const int64_t tgt = T;
        auto none = [] {};
        GA2T_CHECK(walk(2, tgt, 0, 10, none));
        GA2T_CHECK(walk(3, tgt, 0, 10, none));
        GA2T_CHECK(walk(2, tgt, 0, 99, none));
        GA2T_CHECK(!walk(2, tgt, 0, 100, none));
        for (int32_t flag : {0, 1, 4, -1, 0x102})
            GA2T_CHECK(!walk(flag, tgt, 0, 10, none));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x184, 0u); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x3EC, 0u); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x208, 0u); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x208, 0xFFFFFFFFu); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x368, 0u); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x368, E); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(S + 0x168, 10u); }));
        GA2T_CHECK(!walk(2, static_cast<int64_t>(W), 0, 10, none)); // the target is the entry itself
        GA2T_CHECK(walk(2, static_cast<int64_t>(0x100000000ull | W), 0, 10, none)); // another 64 bit value
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x16C, 1u); }));
        GA2T_CHECK(walk(2, tgt, 1, 10, [&] { wr(W + 0x16C, 1u); }));
        GA2T_CHECK(walk(2, tgt, 0x100000000ll, 10, [&] { wr(W + 0x16C, 1u); })); // the recursed register is tested as 64 bits
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x398, 1u); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x354, 7u); }));
        GA2T_CHECK(walk(2, tgt, 0, 10, [&] { wr(W + 0x354, 6u); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x21C, 0u); }));
        GA2T_CHECK(!walk(2, tgt, 0, 10, [&] { wr(W + 0x21C, 0xFFFFFFFFu); }));
        // flag 3: the entry must not be zero or limit, the target must be, and +0x21c must differ from +0x218
        GA2T_CHECK(!walk(3, tgt, 0, 10, [&] { wr(W + 0x16C, 0u); }));
        GA2T_CHECK(!walk(3, tgt, 0, 10, [&] { wr(W + 0x16C, 0x3Cu); }));
        GA2T_CHECK(!walk(3, tgt, 0, 10, [&] { wr(T + 0x16C, 5u); }));
        GA2T_CHECK(walk(3, tgt, 0, 10, [&] { wr(W + 0x16C, 5u); }));
        GA2T_CHECK(!walk(3, tgt, 0, 10, [&] { wr(W + 0x218, 1u); }));
        // the propagate register is tested as 64 bits: only the upper half set still walks
        setup(1, 2, 0, E, 1u);
        wr(G + kTable + 4u * 10u, W);
        wr(W + 0x184, 1u);
        wr(W + 0x3EC, 1u);
        wr(W + 0x208, 1u);
        wr(W + 0x368, S);
        wr(W + 0x16C, 0u);
        wr(W + 0x21C, 1u);
        wr(W + 0x35C, kFill);
        Game_SetSelectionLink_C02147(gptr<void>(S), 2, tgt, 0x100000000ll, 0);
        GA2T_CHECK(rd(W + 0x35C) == 2u && rd(S + kOwner) == S);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38SelectionLinkEigou1);
#endif
} // namespace tests
GA2_END_DISC_NS
