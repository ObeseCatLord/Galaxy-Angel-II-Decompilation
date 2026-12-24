// t260: synthetic scene lists, forwarding callbacks, flag transitions and pool destruction.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t114.h"
#include "ga2/data_addr_wave_t148.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t197_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w260
    {
        using namespace t197test;
        using ::ga2::gptr;
        constexpr uint32_t self = 0x00610000u, child = 0x00612000u, item = 0x00614000u,
                           list = 0x00616000u, block = 0x00618000u, blend = 0x0061a000u;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t cross = 0x120u, slot = 0x30u, group = 0x48u, row = 0x40u;
        constexpr uint32_t current = 0xd90u, guard = 0xd94u, sweep = 0xd98u, step = 0xda8u, notify = 0xda0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t cross = 0x10cu, slot = 0x2cu, group = 0x38u, row = 0x28u;
        constexpr uint32_t current = 0xba4u, guard = 0xba8u, sweep = 0xbacu, step = 0xbbcu, notify = 0xbb4u;
#else
        constexpr uint32_t cross = 0x10cu, slot = 0x2cu, group = 0x3cu, row = 0x28u;
        constexpr uint32_t current = 0x700u, guard = 0x704u, sweep = 0x708u, step = 0x718u, notify = 0x710u;
#endif

        void draws(Env &env)
        {
            for (uint32_t gate : {0u, 1u, 0x80000000u})
            {
                auto seed = [&] {
                    openPacket();
                    put32(self + 8u, gate);
                    put32(self + 0xcu, list);
                    put32(list, list);
                };
                same(env, seed, [&] { CScene_GameOver_vfn_3(gptr<void>(self)); }, [&] {
                    if (gate) Common_DrawSpriteList_C00557(gptr<void>(list));
                }, __LINE__);
            }
            same(env, [&] {
                openPacket();
                put32(self + 4u, list);
                put32(list, list);
            }, [&] { Game_DrawSpriteListAt4_C01333(gptr<void>(self)); },
               [&] { Common_DrawSpriteList_C00557(gptr<void>(list)); }, __LINE__);
            same(env, [&] {
                openPacket();
                put32(self + 8u, child);
                put32(child + 4u, list);
                put32(list, list);
            }, [&] { CScene_Result_vfn_3(gptr<void>(self)); },
               [&] { Common_DrawSpriteList_C00557(gptr<void>(list)); }, __LINE__);
            same(env, [&] {
                put32(self + cross, child);
                put32(child + 0x4cu, 0x3f800000u);
            }, [&] { Game_DrawOmakeCrossFade_C01199(gptr<void>(self)); },
               [&] { Common_DrawCrossFade_C01120(gptr<void>(child)); }, __LINE__);
            same(env, [&] {
                openPacket();
                put32(self + 8u, child);
                put32(child, list);
                put32(list, list);
                put32(child + 0x14u, 0xffffffffu);
            }, [&] { CScene_MatTest_vfn_3(gptr<void>(self)); },
               [&] { Game_DrawScrollList_C01403(gptr<void>(child)); }, __LINE__);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            same(env, [&] {
                openPacket();
                put32(self + 8u, list);
                put32(list, list);
            }, [&] { CScene_Tutorial_vfn_3(gptr<void>(self)); },
               [&] { Common_DrawSpriteList_C00557(gptr<void>(list)); }, __LINE__);
#endif
            for (uint32_t gate : {0u, 1u, 0xffffffffu})
            {
                clearState();
                fresh(env);
                put32(child + 0x24u, gate);
                put32(item, 0xffffffffu); // no quad for this kind
                Game_DrawSpriteIfWord24Zero_C01425(1u, 2u, 3u, gptr<void>(item), gptr<void>(child));
                GA2T_CHECK(get32(item) == 0xffffffffu);
            }
            fresh(env);
            Game_DrawSpriteFromArg3_C02315(1u, 2u, 3u, gptr<void>(item));
        }

        void rotate(Env &env)
        {
            for (uint32_t flags : {0u, 0x20u})
                same(env, [&] {
                    put32(self + 0x10u, child);
                    put32(kData_Ptr_2b68f4_t114, blend);
                    put32(child, flags);
                    put32(child + 8u, 0xffffffffu);
                    put32(child + slot - 4u, item);
                    put32(item + 8u, 1u);
                    put32(item + 0xcu, 1u);
                    put32(child + group, block);
                }, [&] { CScene_Omake_vfn_4(gptr<void>(self)); },
                   [&] { Game_RotateSelectedChild_C01151(gptr<void>(child)); }, __LINE__);
        }

        void audio(Env &env)
        {
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            for (uint64_t event : {0ull, 4ull, 0x100000004ull})
                same(env, [&] { put32(kData_Word_BgmManager_t215, block); }, [&] {
                    Game_FadeBgmReordered_C01363(11u, event, 22u);
                }, [&] { Game_FadeBgmOnEvent_C01364(22u, 11u, event); }, __LINE__);
#endif
            for (uint8_t clip : {uint8_t{0}, uint8_t{0x7f}, uint8_t{0x80}, uint8_t{0xff}})
                same(env, [&] {
                    put32(self, child);
                    put32(child + 8u, item);
                    mem(item + 2u)[0] = clip;
                    put32(kData_Word_VoiceManager_t227, block);
                    for (uint32_t i = 0; i < 24u; ++i) put32(block + 8u + 4u * i, list);
                    put32(list + 8u, 1u); // all slots busy
                }, [&] { GA2T_CHECK(Game_StartIndexedVoice_C02856(gptr<void>(self)) == 0u); }, [&] {
                    (void)Common_C00842(static_cast<int8_t>(clip));
                }, __LINE__);
        }

        void flags(Env &env)
        {
            for (uint32_t initial : {0u, 0x80u})
                for (uint32_t set : {0u, 1u})
                    same(env, [&] {
                        put32(kData_Holder_t148, self);
                        put32(self + current, initial);
                        put32(self + guard, 0x80u);
                        put32(self + sweep, 2u);
                        put32(self + step, 2u);
                        put32(self + notify, 2u);
                    }, [&] {
                        const uint64_t result = set ? Game_SetHolderFlag80_C02878() : Game_ClearHolderFlag80_C02879();
                        GA2T_CHECK(result == 0u);
                    }, [&] {
                        if (set) (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(self), 0x80u);
                        else (void)Game_ClearFlagAndRunHandlers_C01665(gptr<void>(self), 0x80u);
                    }, __LINE__);
            same(env, [&] {
                put32(kData_Holder_t148, self);
                put32(self + guard, 0u);
            }, [&] { (void)Game_SetHolderFlag80_C02878(); },
               [&] { (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(self), 0x80u); }, __LINE__);
        }

        void pool(Env &env)
        {
            for (uint32_t allocated : {0u, 1u})
            {
                clearState();
                fresh(env);
                stubs().reset();
                const uint32_t p = kData_Pool_Panels_t195;
                put32(p, allocated ? item : 0u);
                put32(p + 0x14u, allocated ? child : 0u);
                put32(child, block);
                put32(child + 8u, stubAddress(0u));
                Game_DestroyPanelPool_C03429();
                GA2T_CHECK(get32(p) == 0u && get32(p + 0x14u) == 0u);
                GA2T_CHECK(stubs().seen.size() == allocated);
                if (allocated && !stubs().seen.empty())
                {
                    GA2T_CHECK(stubs().seen[0].a0 == sx(block));
                    GA2T_CHECK(stubs().seen[0].a1 == sx(item));
                    GA2T_CHECK(stubs().seen[0].a3 == 0x70u);
                }
            }
        }
    }

    int runW260SceneCallbacks()
    {
        const int before = ::ga2test::counters().failures;
        t197test::EnvGuard guard;
        t197test::Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return ::ga2test::counters().failures - before;
        w260::draws(env);
        w260::rotate(env);
        w260::audio(env);
        w260::flags(env);
        w260::pool(env);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW260SceneCallbacks);
}
GA2_END_DISC_NS
