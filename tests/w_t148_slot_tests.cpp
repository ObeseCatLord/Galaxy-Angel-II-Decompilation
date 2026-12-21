// t148: art-free tests of the "slot named by the script byte" natives C07139 / C07147 (zettai, mugen-2) and C02787 / C02801 (mugen-1,
// eigou-1, eigou-2) and of the slot handler call C02379 (src/game/w_t148_slots.cpp, src/game/w_t148_game.cpp). Each case runs as a guest
// entry (call-in thunk) and as a C++ call. The callees (script byte reader, table word readers, Game_SetStateAndStoreReturn_C02570,
// Game_SetWordMember_C01697, Game_GetSlotResult) run for real on synthetic memory; the per-disc offsets are the listings' numbers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t148.h"
#include "w_t127_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t127test;

    namespace
    {
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }

        constexpr uint32_t kSelf = 0x00800000u, kInner = 0x00801000u, kBlock = 0x00802000u, kBase = 0x00700000u;
        constexpr uint32_t kHolder = 0x00900000u, kSlotA = 0x00910000u, kSlotB = 0x00911000u, kRecord = 0x00920000u;
        constexpr uint32_t kMgr = 0x00930000u, kEv = 0x00931000u, kObject = 0x00932000u;
        constexpr uint32_t kMarker = 0xaaaaaaaau, kMemberMarker = 0xbbbbbbbbu;

        // the listings' numbers: table (the word of slot idx at holder + kTab + 4 idx), the holder word naming the slot of a negative
        // byte, the slot's flag word, the holder's state record word, the holder member set to 3 (Game_SetWordMember_C01697), the
        // slot's count and mark words
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTab = 0x174u, kIdx = 0x544u, kFlag = 0x364u, kState = 0x514u, kMember = 0x44cu, kCount = 0x1d0u, kMark = 0x1f4u;
        constexpr bool kNeedPositive = false;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTab = 0x178u, kIdx = 0x5fcu, kFlag = 0x3ecu, kState = 0x5c4u, kMember = 0x4f4u, kCount = 0x208u, kMark = 0x238u;
        constexpr bool kNeedPositive = true;
#else // mugen-1, eigou-2
        constexpr uint32_t kTab = 0x178u, kIdx = 0x554u, kFlag = 0x3bcu, kState = 0x524u, kMember = 0x454u, kCount = 0x204u, kMark = 0x22cu;
        constexpr bool kNeedPositive = true;
#endif
        uint32_t tabAddr(int32_t idx) { return kHolder + kTab + 4u * static_cast<uint32_t>(idx); }

        // The slot named by the script byte b0 (the holder word kIdx for a negative byte) is kSlotA (flag 1, count 1); the decoys around
        // the table index name kSlotB (flag 1, count 1), which no case of the family may start. Returns the slot index the family reads
        // (false when a negative byte names no slot on this disc).
        bool seed(int8_t b0, uint32_t idxWord)
        {
            put32(kSelf, kInner);
            put32(kInner + 4u, kBase);
            put32(kInner + 8u, kBlock);
            *mem(kBlock + 2u) = static_cast<uint8_t>(b0);
            put32(kData_Holder_t148, kHolder);
            put32(kHolder + kIdx, idxWord);
            put32(kData_Ptr_2b6640_t148, kMgr);
            put32(kMgr + 0xcu, kEv);
            put32(kEv, kObject);
            put32(kHolder + kState, kRecord);
            put32(kHolder + kMember, kMemberMarker);
            for (uint32_t o : {0x20u, 0x24u, 0x28u})
                put32(kRecord + o, kMarker);
            for (uint32_t slot : {kSlotA, kSlotB})
            {
                put32(slot + kFlag, 1u);
                put32(slot + kCount, 1u);
                put32(slot + kMark, kMarker);
            }
            const int32_t index = b0 >= 0 ? b0 : static_cast<int32_t>(idxWord);
            const bool named = b0 >= 0 || !kNeedPositive || index > 0;
            put32(tabAddr(0), kSlotB);
            put32(tabAddr(1), kSlotB);
            put32(tabAddr(-1), kSlotB);
            if (named)
                put32(tabAddr(index), kSlotA);
            return named;
        }

        // the effect of the start family: the record and the member are told the slot, or nothing changes
        void checkStarted(bool started, uint32_t slot)
        {
            if (started)
            {
                GA2T_CHECK(get32(kRecord + 0x28u) == slot && get32(kRecord + 0x20u) == slot && get32(kRecord + 0x24u) == 1u);
                GA2T_CHECK(get32(kHolder + kMember) == 3u);
            }
            else
            {
                GA2T_CHECK(get32(kRecord + 0x28u) == kMarker && get32(kRecord + 0x20u) == kMarker && get32(kRecord + 0x24u) == kMarker);
                GA2T_CHECK(get32(kHolder + kMember) == kMemberMarker);
            }
        }
    }

    // ------------------------------------------------------------------------------------------------ C07139 / C02787
    template <auto Fn, uint32_t Entry>
    int startFamily()
    {
        const int before = counters().failures;
        struct Case
        {
            int8_t b0;
            uint32_t idxWord;
            int variant; // 0 plain, 1 no slot word, 2 flag 0, 3 flag high bit, 4 holder table slot 0
        };
        const Case cases[] = {{0, 7u, 0},          {2, 7u, 0},          {127, 7u, 0},          {1, 0u, 0},           {-1, 5u, 0},
                              {-1, 1u, 0},         {-1, 0x7fu, 0},      {-1, 0u, 0},           {-1, 0xfffffffeu, 0}, {-1, 0xffffffffu, 0},
                              {-1, 0x80000000u, 0}, {-128, 3u, 0},      {2, 0u, 1},            {-1, 4u, 1},          {2, 0u, 2},
                              {-1, 4u, 2},         {2, 0u, 3},          {-1, 4u, 3}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const bool named = seed(c.b0, c.idxWord);
                const int32_t index = c.b0 >= 0 ? c.b0 : static_cast<int32_t>(c.idxWord);
                if (c.variant == 1 && named)
                    put32(tabAddr(index), 0u);
                if (c.variant == 2)
                    put32(kSlotA + kFlag, 0u);
                if (c.variant == 3)
                    put32(kSlotA + kFlag, 0x80000000u);
                const bool slotExists = named && c.variant != 1;
                const bool flagSet = c.variant != 2;
                const uint64_t got = invoke<Fn>(env, guest, Entry, gptr<void>(kSelf));
                GA2T_CHECK(static_cast<uint32_t>(got) == 0u);
                checkStarted(slotExists && flagSet, kSlotA);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }

    // ------------------------------------------------------------------------------------------------ C07147 / C02801
    template <auto Fn, uint32_t Entry>
    int markFamily()
    {
        const int before = counters().failures;
        struct Case
        {
            int8_t b0;
            uint32_t idxWord;
            uint32_t count;
            uint32_t flag;
            bool slot; // the slot named exists
            bool marked;
        };
        const Case cases[] = {{2, 0u, 1u, 1u, true, true},          {0, 0u, 1u, 1u, true, true},          {127, 0u, 1u, 1u, true, true},
                              {-1, 4u, 1u, 1u, true, true},         {-128, 4u, 1u, 1u, true, true},       {2, 0u, 0x7fffffffu, 1u, true, true},
                              {2, 0u, 0u, 1u, true, false},         {2, 0u, 0xffffffffu, 1u, true, false}, {2, 0u, 0x80000000u, 1u, true, false},
                              {2, 0u, 1u, 0u, true, false},         {2, 0u, 1u, 0x80000000u, true, true},  {2, 0u, 1u, 1u, false, false},
                              {-1, 0u, 1u, 1u, true, !kNeedPositive}, {-1, 0xffffffffu, 1u, 1u, true, !kNeedPositive},
                              {-1, 0x80000000u, 1u, 1u, true, !kNeedPositive}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                const bool named = seed(c.b0, c.idxWord);
                const int32_t index = c.b0 >= 0 ? c.b0 : static_cast<int32_t>(c.idxWord);
                if (!c.slot && named)
                    put32(tabAddr(index), 0u);
                put32(kSlotA + kCount, c.count);
                put32(kSlotA + kFlag, c.flag);
                const uint64_t got = invoke<Fn>(env, guest, Entry, gptr<void>(kSelf));
                GA2T_CHECK(static_cast<uint32_t>(got) == 0u);
                const bool expectMark = c.marked && named && c.slot;
                GA2T_CHECK(get32(kSlotA + kMark) == (expectMark ? 1u : kMarker));
                GA2T_CHECK(get32(kSlotB + kMark) == kMarker); // the decoy slot is never marked
                GA2T_CHECK(get32(kSlotA + kCount) == c.count && get32(kSlotA + kFlag) == c.flag);
                GA2T_CHECK(get32(kRecord + 0x28u) == kMarker && get32(kHolder + kMember) == kMemberMarker); // no state is started
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    int runW148StartStateIfSlotFlagSet()
    {
        return startFamily<&Game_StartStateIfSlotFlagSet_C07139, kAddr_Game_StartStateIfSlotFlagSet_C07139>();
    }
    GA2T_REGISTER(runW148StartStateIfSlotFlagSet);
    int runW148MarkSlotIfActive()
    {
        return markFamily<&Game_MarkSlotIfActive_C07147, kAddr_Game_MarkSlotIfActive_C07147>();
    }
    GA2T_REGISTER(runW148MarkSlotIfActive);
#else
    int runW148StartStateIfSlotFlagSet()
    {
        return startFamily<&Game_StartStateIfSlotFlagSet_C02787, kAddr_Game_StartStateIfSlotFlagSet_C02787>();
    }
    GA2T_REGISTER(runW148StartStateIfSlotFlagSet);
    int runW148MarkSlotIfActive()
    {
        return markFamily<&Game_MarkSlotIfActive_C02801, kAddr_Game_MarkSlotIfActive_C02801>();
    }
    GA2T_REGISTER(runW148MarkSlotIfActive);
#endif

    // ------------------------------------------------------------------------------------------------ C02379
    // The slot object word of self + 0x60 goes through Game_GetSlotResult; the handler of the program table, indexed by the word 0xC
    // bytes into the descriptor (self + 0x64) + 8 / + 0x28 (the result is zero / not), is called (jalr) with (self, the result,
    // f12 = the float argument); v0 is the handler's. The frame holds s0, s1, ra and f20 (the argument is in f20 during the call).
    int runW148SlotHandler()
    {
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kSlotOff = 0x50u, kDescNone = 0x8u, kDescSome = 0x28u, kShift = 4u;
        constexpr uint32_t kChk = 0x364u, kPeer = 0x2fcu, kRes = 0xaacu, kTable = 0x174u, kIdxWord = 0x544u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSlotOff = 0x90u, kDescNone = 0xcu, kDescSome = 0x34u, kShift = 3u;
        constexpr uint32_t kChk = 0x3ecu, kPeer = 0x360u, kRes = 0xd74u, kTable = 0x178u, kIdxWord = 0x5fcu;
#else
        constexpr uint32_t kSlotOff = 0x90u, kDescNone = 0xcu, kDescSome = 0x30u, kShift = 3u;
        constexpr uint32_t kChk = 0x3bcu, kPeer = 0x340u, kRes = 0xc74u, kTable = 0x178u, kIdxWord = 0x554u;
#endif
        constexpr uint32_t kSelfObj = 0x00900000u, kSlotObj = 0x00910000u, kDesc = 0x00920000u, kGame = 0x00930000u, kRec = 0x00931000u;
        constexpr uint64_t kResult = 0x8877665544332211ull;
        struct Case
        {
            uint32_t result;   // the record's result word
            bool peerIsSlot;   // the record names the slot object (else Game_GetSlotResult is 0)
            int32_t idxNone, idxSome;
            unsigned expectStub;
            uint32_t argBits;
            uint64_t selfUpper;
        };
        const Case cases[] = {
            {0u, true, 1, 2, 0u, 0x40490fdbu, 0u},          {0x12345678u, true, 1, 2, 1u, 0x40490fdbu, 0u},
            {0x80000001u, true, 1, 2, 1u, 0xc2c80000u, 0u}, {5u, false, 1, 2, 0u, 0x00000001u, 0u},
            {0u, true, -1, 2, 2u, 0x7fc00001u, 0u},         {5u, true, 1, -1, 2u, 0x80000000u, 0x0123456700000000ull},
            {0xffffffffu, true, 1, 2, 1u, 0x3f800000u, 0x0123456700000000ull},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                CtxScope scope;
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                // Game_GetSlotResult: the record of the game's table word (index 3) names the slot object
                put32(kData_Holder_t148, kGame);
                put32(kGame + kIdxWord, 3u);
                put32(kGame + kTable + 3u * 4u, kRec);
                put32(kRec + kChk, 1u);
                put32(kRec + kPeer, c.peerIsSlot ? kSlotObj : kSlotObj + 0x100u);
                put32(kSlotObj + kChk, 1u);
                put32(kSlotObj + 0x100u + kChk, 1u);
                put32(kRec + kRes, c.result);
                // self: the slot object at +0x60 + kSlotOff, the descriptor word at +0x64
                put32(kSelfObj + 0x60u + kSlotOff, kSlotObj);
                put32(kSelfObj + 0x64u, kDesc);
                put32(kDesc + kDescNone + 0xcu, static_cast<uint32_t>(c.idxNone));
                put32(kDesc + kDescSome + 0xcu, static_cast<uint32_t>(c.idxSome));
                // the handler table: entry i at table + (i << shift)
                put32(kData_Table_2cd378_t148 + (1u << kShift), stubAddress(0));
                put32(kData_Table_2cd378_t148 + (2u << kShift), stubAddress(1));
                put32(kData_Table_2cd378_t148 - (1u << kShift), stubAddress(2));
                stubs().results[c.expectStub] = {kResult};
                const uint64_t self = c.selfUpper | kSelfObj;
                const bool slotResultNonZero = c.peerIsSlot && c.result != 0u;
                const uint32_t usedIndex = static_cast<uint32_t>(slotResultNonZero ? c.idxSome : c.idxNone);
                const unsigned expectStub = usedIndex == 1u ? 0u : usedIndex == 2u ? 1u : 2u;
                GA2T_CHECK(expectStub == c.expectStub);
                const uint64_t got = invoke<&Game_CallSlotHandler_C02379>(env, guest, kAddr_Game_CallSlotHandler_C02379, self, floatOf(c.argBits));
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].stub == expectStub);
                    GA2T_CHECK(seen[0].a0 == self); // the whole register is passed on
                    GA2T_CHECK(seen[0].a1 == (slotResultNonZero ? sx(c.result) : 0ull));
                    GA2T_CHECK(seen[0].f12 == c.argBits && seen[0].f20 == c.argBits);
                    GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                    // the frame: s0, s1, ra, then the caller's f20 (swc1: only the low word is written)
                    GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == pattern(17u) && seen[0].frame[2] == kReturn);
                    GA2T_CHECK((seen[0].frame[3] & 0xffffffffull) == 0x3f000000u + 20u);
                }
                GA2T_CHECK(got == kResult);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW148SlotHandler);
}
GA2_END_DISC_NS
