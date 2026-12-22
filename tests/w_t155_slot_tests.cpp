// t155: art-free tests of C02380 (Game_CallSlotHandler_C02380) and C02927 (Game_ResetSlotObjectLinks_C02927). Each case runs as a guest
// entry (call-in thunk) and as a C++ call; the native callees run for real, the handler of C02380 is a stub.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/data_addr_wave_t155.h"
#include "ga2/data_addr_wave_t148.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;
    using ::t127test::Range;
    using ::t127test::grab;
    using ::t127test::restore;

    namespace
    {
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

        void handlerCase(uint32_t result, bool peerIsSlot, uint32_t idxNone, uint32_t idxSome, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            put32(kData_Holder_t148, kGame);
            put32(kGame + kIdxWord, 3u);
            put32(kGame + kTable + 3u * 4u, kRec);
            put32(kRec + kChk, 1u);
            put32(kRec + kPeer, peerIsSlot ? kSlotObj : kSlotObj + 0x1000u);
            put32(kSlotObj + kChk, 1u);
            put32(kSlotObj + 0x1000u + kChk, 1u);
            put32(kRec + kRes, result);
            put32(kSelfObj + 0x60u + kSlotOff, kSlotObj);
            put32(kSelfObj + 0x64u, kDesc);
            put32(kDesc + kDescNone + 0xcu, idxNone);
            put32(kDesc + kDescSome + 0xcu, idxSome);
            // entry i of the table of second handler words (entry -1 covers a negative index)
            put32(kData_Table_C02380_t155 + (1u << kShift), stubAddress(0));
            put32(kData_Table_C02380_t155 + (2u << kShift), stubAddress(1));
            put32(kData_Table_C02380_t155 - (1u << kShift), stubAddress(2));
            const bool some = peerIsSlot && result != 0u;
            const uint32_t index = some ? idxSome : idxNone;
            const unsigned expectStub = index == 1u ? 0u : index == 2u ? 1u : 2u;
            stubs().results[expectStub] = {kResult};
            env.prepare();
            const uint64_t got = invoke<&Game_CallSlotHandler_C02380>(env, guest, kAddr_Game_CallSlotHandler_C02380, gptr<void>(kSelfObj));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u);
            if (seen.size() == 1u)
            {
                GA2T_CHECK(seen[0].stub == expectStub);
                GA2T_CHECK(seen[0].a0 == kSelfObj);
                GA2T_CHECK(seen[0].sp == kStack - 0x20u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16u) && seen[0].frame[1] == pattern(17u) && seen[0].frame[2] == kReturn);
            }
            GA2T_CHECK(got == kResult);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kGame2 = 0x00b40000u, kItems = 0x00c00000u, kTab = 0x00b50000u, kItemSize = 0x2000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntries = 99u, kFlag = 0x3ecu, kCountOff = 0x208u, kKind = 0x14u, kColumn = 0x790u, kLink = 0x360u;
        constexpr uint32_t kClear[3] = {0x238u, 0x23cu, 0x398u};
#else
        constexpr uint32_t kEntries = 79u, kFlag = 0x3bcu, kCountOff = 0x204u, kKind = 0xAu, kColumn = 0x6b0u, kLink = 0x340u;
        constexpr uint32_t kClear[3] = {0x22cu, 0x230u, 0x378u};
#endif
        constexpr uint32_t itemAt(uint32_t k) { return kItems + kItemSize * k; }

        void resetCase(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            put32(kData_Ptr_C01669_Game_t146, kGame2);
            put32(kData_Ptr_C01669_HandleTables_t146, kTab); // empty link chains
            // slot 0: flagged, kind 10 (C01669 then sets its column word); 1: not flagged; 3: flagged; last: flagged; one past: flagged
            const uint32_t used[] = {0u, 1u, 3u, kEntries - 1u, kEntries};
            for (uint32_t k : used)
            {
                const uint32_t item = itemAt(k);
                put32(kGame2 + 0x178u + 4u * k, item);
                put32(item + kFlag, k == 1u ? 0u : 0x11u);
                put32(item + 0x168u, k);
                for (uint32_t off : kClear)
                    put32(item + off, 0x1234u + off);
                put32(item + kLink, 0xdeadbeefu);
                put32(item + kColumn + 0x60u, 0x55u);
            }
            put32(itemAt(0u) + kCountOff, 1u);
            put32(itemAt(0u) + 0x16cu, kKind);
            put32(kGame2 + (kLink == 0x360u ? 0x5fcu : 0x554u), 0x777u); // no item is the selected one
            const std::vector<Range> rs = {{kGame2, 0x800u}, {kItems, kItemSize * (kEntries + 1u)}};
            const std::vector<uint8_t> start = grab(rs);
            // reference: the listing's loop on the callees
            env.prepare();
            for (uint32_t k = 0; k < kEntries; ++k)
            {
                const uint32_t item = get32(kGame2 + 0x178u + 4u * k);
                if (item == 0u || get32(item + kFlag) == 0u)
                    continue;
                for (uint32_t off : kClear)
                    put32(item + off, 0u);
#if GA2_DISC_IS(EIGOU_1)
                Game_SetSelectionLink_C02147(gptr<void>(item), 0, static_cast<int64_t>(item), 1, 1);
#else
                Game_SetSelectionLink_C07299(gptr<void>(item), 0, static_cast<int64_t>(item));
#endif
            }
            Game_UpdateSlotObjectsAndQueueTrees_C01669(kGame2, 0u);
            const std::vector<uint8_t> expected = grab(rs);
            restore(rs, start);
            env.prepare();
            const uint64_t got = invoke<&Game_ResetSlotObjectLinks_C02927>(env, guest, kAddr_Game_ResetSlotObjectLinks_C02927);
            GA2T_CHECK(got == 0u);
            GA2T_CHECK(grab(rs) == expected);
            for (uint32_t k : {0u, 3u, kEntries - 1u})
                GA2T_CHECK(get32(itemAt(k) + kLink) == itemAt(k) && get32(itemAt(k) + kClear[0]) == 0u &&
                           get32(itemAt(k) + kClear[1]) == 0u && get32(itemAt(k) + kClear[2]) == 0u);
            for (uint32_t k : {1u, kEntries})
                GA2T_CHECK(get32(itemAt(k) + kLink) == 0xdeadbeefu && get32(itemAt(k) + kClear[0]) == 0x1234u + kClear[0]);
            GA2T_CHECK(get32(itemAt(0u) + kColumn + 0x60u) == 0u && get32(itemAt(3u) + kColumn + 0x60u) == 0x55u);
            GA2T_CHECK(get64(kStack - 0x20u) == pattern(16) && get64(kStack - 0x18u) == pattern(17) && get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
#endif
    }

    int runW155SlotHandler()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            handlerCase(0u, true, 1u, 2u, guest);
            handlerCase(0x12345678u, true, 1u, 2u, guest);
            handlerCase(0x80000001u, true, 1u, 2u, guest);
            handlerCase(5u, false, 1u, 2u, guest);
            handlerCase(0u, true, 0xffffffffu, 2u, guest);
            handlerCase(5u, true, 1u, 0xffffffffu, guest);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            resetCase(guest);
#endif
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155SlotHandler);
}
GA2_END_DISC_NS
