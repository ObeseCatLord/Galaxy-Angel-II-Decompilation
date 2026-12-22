// t155: art-free tests of C07149 (Game_ResetSlotSelections_C07149, zettai and mugen-2). The native callees run for real; the
// expected memory is the listing's loop and tail replayed on the callees from the same start state.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t146.h"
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
        constexpr uint32_t kGame = 0x00b40000u, kItems = 0x00c00000u, kItemSize = 0x2000u, kTab = 0x00b50000u, kHolder = 0x00b60000u,
                           kCg = 0x00b61000u, kSub = 0x00b62000u, kDoor = 0x00b63000u;
        constexpr uint32_t itemAt(uint32_t k) { return kItems + kItemSize * k; }
        struct Item
        {
            uint32_t slot, flag;
            int32_t live;
            uint32_t range;
        };
        // range words: 1..5 map to 1, 51..56 to 0x33, 10..49 to 10
        const Item kList[] = {{0u, 1u, 1, 3u},   {1u, 1u, 5, 0x37u}, {2u, 1u, 7, 20u}, {3u, 0u, 7, 20u}, {4u, 1u, 0, 20u},
                              {5u, 1u, -1, 20u}, {79u, 1u, 1, 2u},   {80u, 1u, 1, 20u}};

        void linkCase(uint32_t selected, uint32_t holderFlags, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            put32(kData_Ptr_C01669_Game_t146, kGame);
            put32(kData_Ptr_C01669_HandleTables_t146, kTab);
            for (uint32_t o = 0; o < 0x800u; o += 4u)
                put32(kGame + o, 0u);
            for (const Item &s : kList)
            {
                const uint32_t item = itemAt(s.slot);
                put32(kGame + 0x174u + 4u * s.slot, item);
                put32(item + 0x364u, s.flag);
                put32(item + 0x1D0u, static_cast<uint32_t>(s.live));
                put32(item + 0x168u, s.range);
                for (uint32_t off : {0x338u, 0x1F4u, 0x1F8u, 0x990u, 0x998u, 0x2FCu})
                    put32(item + off, 0x7000u + off);
            }
            put32(kGame + 0x544u, selected);
            put32(kGame + 0x6F0u, 9u);
            put32(kGame + 0x6F4u, 9u);
            put32(kGame + 0x530u, kHolder);
            put32(kGame + 0x514u, kSub);
            put32(kGame + 0x660u, kDoor);
            put32(kSub + 0x30u, 9u);
            put32(kHolder + 0xA8u, holderFlags);
            put32(kHolder + 0xB8u, kCg);
            put32(kHolder + 0x48u, 0x00b64000u);
            const std::vector<Range> rs = {{kGame, 0x800u}, {kItems, kItemSize * 81u}, {kHolder, 0x200u}, {kSub, 0x40u}, {kDoor, 0x200u}};
            const std::vector<uint8_t> start = grab(rs);
            env.prepare();
            put32(kGame + 0x6F0u, 0u);
            for (uint32_t k = 0; k < 80u; ++k)
            {
                const uint32_t item = get32(kGame + 0x174u + 4u * k);
                if (item == 0u || get32(item + 0x364u) == 0u || static_cast<int32_t>(get32(item + 0x1D0u)) <= 0)
                    continue;
                put32(item + 0x338u, 0u);
                put32(item + 0x1F4u, 0u);
                put32(item + 0x1F8u, 0u);
                const uint32_t range = get32(item + 0x168u);
                const bool special = (range >= 1u && range <= 5u) || (range >= 51u && range <= 56u);
                if (!special || range != selected)
                    Game_SetSelectionLink_C06890(gptr<void>(item), 0, static_cast<int64_t>(item));
                if (special)
                {
                    put32(item + 0x990u, 0u);
                    put32(item + 0x998u, 0u);
                }
            }
            Game_SetFlagBit1(gptr<void>(kHolder), 0);
            put32(kSub + 0x30u, 0u);
            if (Game_GetFlagBit0(gptr<void>(kHolder)) != 0u)
                (void)Game_StartCgAndClearFlag_C01486(kHolder);
            Game_UpdateSlotObjectsAndQueueTrees_C01669(kGame, 0u);
            (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(kGame), 0x100u);
            put32(kDoor + 0x184u, 1u);
            put32(kGame + 0x6F4u, 0u);
            const std::vector<uint8_t> expected = grab(rs);
            restore(rs, start);
            env.prepare();
            const uint64_t got = invoke<&Game_ResetSlotSelections_C07149>(env, guest, kAddr_Game_ResetSlotSelections_C07149);
            GA2T_CHECK(got == 0u);
            GA2T_CHECK(grab(rs) == expected);
            // direct checks of the listing's effects
            GA2T_CHECK(get32(itemAt(0u) + 0x338u) == 0u && get32(itemAt(0u) + 0x990u) == 0u);
            GA2T_CHECK(get32(itemAt(2u) + 0x2FCu) == itemAt(2u) && get32(itemAt(2u) + 0x990u) == 0x7990u);
            GA2T_CHECK(get32(itemAt(0u) + 0x2FCu) == (selected == 3u ? 0x72fcu : itemAt(0u)));
            GA2T_CHECK(get32(itemAt(1u) + 0x2FCu) == (selected == 0x37u ? 0x72fcu : itemAt(1u)));
            for (uint32_t k : {3u, 4u, 5u, 80u})
                GA2T_CHECK(get32(itemAt(k) + 0x338u) == 0x7338u && get32(itemAt(k) + 0x2FCu) == 0x72fcu);
            GA2T_CHECK(get32(kHolder + 0xA8u) == (holderFlags & ~3u));
            GA2T_CHECK(get32(kSub + 0x30u) == 0u && get32(kDoor + 0x184u) == 1u && get32(kGame + 0x6F0u) == 0u && get32(kGame + 0x6F4u) == 0u);
            GA2T_CHECK(get64(kStack - 0x40u) == pattern(16) && get64(kStack - 0x38u) == pattern(17) && get64(kStack - 0x18u) == pattern(21) &&
                       get64(kStack - 0x10u) == kReturn);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
#endif
    }

    int runW155SlotLinks()
    {
        EnvGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        for (bool guest : {true, false})
        {
            linkCase(3u, 0x103u, guest);
            linkCase(0x37u, 0x102u, guest);
            linkCase(0x99u, 0x101u, guest);
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW155SlotLinks);
}
GA2_END_DISC_NS
