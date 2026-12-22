// t155: art-free tests of C02803 (Game_ResetSlotSelections_C02803, mugen-1, eigou-1, eigou-2). The native callees run for real;
// the expected memory is the listing's loop and tail replayed on the callees from the same start state.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t146.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <vector>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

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
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntries = 100u, kStartW = 0xD80u, kFlag = 0x3ECu, kLive = 0x208u, kSelected = 0x5FCu, kOptionA = 0xB70u,
                           kOptionB = 0xB78u, kHolderW = 0x5E0u, kSubW = 0x5C4u, kDoorW = 0xC6Cu, kEnd = 0xD84u, kLink = 0x360u,
                           kConst = 0x3Du, kFlagWord = 0x198u, kCgWord = 0x1A8u;
        constexpr uint32_t kClear[3] = {0x398u, 0x238u, 0x23Cu};
#else
        constexpr uint32_t kEntries = 80u, kStartW = 0xB94u, kFlag = 0x3BCu, kLive = 0x204u, kSelected = 0x554u, kOptionA = 0xA70u,
                           kOptionB = 0xA78u, kHolderW = 0x540u, kSubW = 0x524u, kDoorW = 0xB00u, kEnd = 0xB98u, kLink = 0x340u,
                           kConst = 0x33u, kFlagWord = 0x198u, kCgWord = 0x1A8u;
        constexpr uint32_t kClear[3] = {0x378u, 0x22Cu, 0x230u};
#endif
        constexpr uint32_t kGame = 0x00b40000u, kItems = 0x00c00000u, kItemSize = 0x2000u, kTab = 0x00b50000u, kHolder = 0x00b60000u,
                           kCg = 0x00b61000u, kSub = 0x00b62000u, kDoor = 0x00b63000u;
        constexpr uint32_t itemAt(uint32_t k) { return kItems + kItemSize * k; }
        struct Item
        {
            uint32_t slot, flag;
            int32_t live;
            uint32_t kind;
        };

        void linkCase(uint32_t selected, uint32_t holderFlags, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            const Item list[] = {{0u, 1u, 1, 1u},   {1u, 1u, 5, kConst}, {2u, 1u, 7, 20u}, {3u, 0u, 7, 20u}, {4u, 1u, 0, 20u},
                                 {5u, 1u, -1, 20u}, {kEntries - 1u, 1u, 1, 1u},           {kEntries, 1u, 1, 20u}};
            put32(kData_Ptr_C01669_Game_t146, kGame);
            put32(kData_Ptr_C01669_HandleTables_t146, kTab);
            for (uint32_t o = 0; o < 0x1000u; o += 4u)
                put32(kGame + o, 0u);
            uint32_t index = 0u;
            for (const Item &s : list)
            {
                const uint32_t item = itemAt(s.slot);
                put32(kGame + 0x178u + 4u * s.slot, item);
                put32(item + kFlag, s.flag);
                put32(item + kLive, static_cast<uint32_t>(s.live));
                put32(item + 0x16Cu, s.kind);
                put32(item + 0x168u, 10u + index++);
                for (uint32_t off : {kClear[0], kClear[1], kClear[2], kOptionA, kOptionB, kLink})
                    put32(item + off, 0x7000u + off);
            }
            put32(kGame + kSelected, selected);
            put32(kGame + kStartW, 9u);
            put32(kGame + kEnd, 9u);
            put32(kGame + kHolderW, kHolder);
            put32(kGame + kSubW, kSub);
            put32(kGame + kDoorW, kDoor);
            put32(kSub + 0x30u, 9u);
            put32(kHolder + kFlagWord, holderFlags);
            put32(kHolder + kCgWord, kCg);
            put32(kHolder + 0x48u, 0x00b64000u);
            const std::vector<Range> rs = {{kGame, 0x1000u}, {kItems, kItemSize * 101u}, {kHolder, 0x400u}, {kSub, 0x40u}, {kDoor, 0x200u}};
            const std::vector<uint8_t> start = grab(rs);
            env.prepare();
            put32(kGame + kStartW, 0u);
            for (uint32_t k = 0; k < kEntries; ++k)
            {
                const uint32_t item = get32(kGame + 0x178u + 4u * k);
                if (item == 0u || get32(item + kFlag) == 0u || static_cast<int32_t>(get32(item + kLive)) <= 0)
                    continue;
                for (uint32_t off : kClear)
                    put32(item + off, 0u);
                const uint32_t kind = get32(item + 0x16Cu);
                const bool special = kind == 1u || kind == kConst;
                if (!special || get32(item + 0x168u) != selected)
                {
#if GA2_DISC_IS(EIGOU_1)
                    Game_SetSelectionLink_C02147(gptr<void>(item), 0, static_cast<int64_t>(item), 1, 1);
#else
                    Game_SetSelectionLink_C07299(gptr<void>(item), 0, static_cast<int64_t>(item));
#endif
                }
                if (special)
                {
                    put32(item + kOptionA, 0u);
                    put32(item + kOptionB, 0u);
                }
            }
            Game_SetFlagBit1(gptr<void>(kHolder), 0);
            put32(kSub + 0x30u, 0u);
            if (Game_GetFlagBit0(gptr<void>(kHolder)) != 0u)
                (void)Game_StartCgAndClearFlag_C01486(kHolder);
            Game_UpdateSlotObjectsAndQueueTrees_C01669(kGame, 0u);
            (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(kGame), 0x100u);
            put32(kDoor + 0x184u, 1u);
            put32(kGame + kEnd, 0u);
            const std::vector<uint8_t> expected = grab(rs);
            restore(rs, start);
            env.prepare();
            const uint64_t got = invoke<&Game_ResetSlotSelections_C02803>(env, guest, kAddr_Game_ResetSlotSelections_C02803);
            GA2T_CHECK(got == 0u);
            GA2T_CHECK(grab(rs) == expected);
            // direct checks of the listing's effects (items 0 and 1 are special, 2 is not)
            GA2T_CHECK(get32(itemAt(0u) + kClear[0]) == 0u && get32(itemAt(0u) + kOptionA) == 0u && get32(itemAt(0u) + kOptionB) == 0u);
            GA2T_CHECK(get32(itemAt(2u) + kLink) == itemAt(2u) && get32(itemAt(2u) + kOptionA) == 0x7000u + kOptionA);
            GA2T_CHECK(get32(itemAt(0u) + kLink) == (selected == 10u ? 0x7000u + kLink : itemAt(0u)));
            GA2T_CHECK(get32(itemAt(1u) + kLink) == (selected == 11u ? 0x7000u + kLink : itemAt(1u)));
            for (uint32_t k : {3u, 4u, 5u, kEntries})
                GA2T_CHECK(get32(itemAt(k) + kClear[0]) == 0x7000u + kClear[0] && get32(itemAt(k) + kLink) == 0x7000u + kLink);
            GA2T_CHECK(get32(kHolder + kFlagWord) == (holderFlags & ~3u));
            GA2T_CHECK(get32(kSub + 0x30u) == 0u && get32(kDoor + 0x184u) == 1u && get32(kGame + kStartW) == 0u && get32(kGame + kEnd) == 0u);
            GA2T_CHECK(get64(kStack - 0x30u) == pattern(16) && get64(kStack - 0x18u) == pattern(19) && get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW155SlotLinksB()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            linkCase(10u, 0x103u, guest);
            linkCase(11u, 0x102u, guest);
            linkCase(0x99u, 0x101u, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155SlotLinksB);
}
GA2_END_DISC_NS
#endif
