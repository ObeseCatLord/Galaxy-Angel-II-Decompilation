// t254: synthetic scene, ramp and resource states. The expected branches and stores follow the listings.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t117.h"
#include "ga2/data_addr_wave_t148.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/data_addr_wave_t254.h"
#include "w_t104_env.h"
#include "w_t197_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w254
    {
        using namespace t197test;
        using ::ga2::gptr;
        constexpr uint32_t obj = 0x00610000u, other = 0x00612000u, node = 0x00614000u, table = 0x00616000u,
                           sentinel = 0x00618000u, packet = 0x00c00000u;

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t word = 0x114u, fade = 0x48u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t word = 0x100u, fade = 0x38u;
#else
        constexpr uint32_t word = 0x100u, fade = 0x3cu;
#endif

        void ramps(Env &env)
        {
            fresh(env);
            const int64_t xs[] = {-0x100000000ll, -17, -1, 0, 1, 15, 16, 31, 128, 254, 255, 256, 0x100000000ll};
            for (int64_t x : xs)
            {
                const int32_t narrowed = static_cast<int32_t>(x);
                for (unsigned k = 0; k < 3; ++k)
                {
                    const float lo = k == 2 ? floatOf(0x3cccccccu) : 0.125f;
                    const float hi = k == 2 ? 0.125f : 1.0f;
                    const float expected = x >= 255 ? (k == 2 ? 0.25f : 2.0f)
                        : narrowed <= 0 ? 0.0f : static_cast<float>(narrowed / 16) * ((hi - lo) / 15.0f) + lo;
                    const float got = k == 0 ? Game_RampModelValue_C01843(x)
                        : k == 1 ? Game_RampModelValue_C02636(x) : Game_RampModelValue_C02658(x);
                    GA2T_CHECK(floatBitsOf(got) == floatBitsOf(expected));
                }
            }
        }

        void sprite(Env &env)
        {
            for (int32_t value : {-2, 0, 3})
            {
                fresh(env);
                std::memset(mem(obj), 0, 0x200u);
                std::memset(mem(other), 0x5a, 0x80u);
                put32(obj + word, static_cast<uint32_t>(value));
                put32(other, 0xffffffffu); // sprite kind not drawn
                Game_DrawOmakeSprite_C01198(gptr<void>(obj), 0u, 0u, 2, gptr<void>(other));
                GA2T_CHECK(mem(other + 0x10u)[0] == (value == 0 ? 0x5au : 0xa0u));
                GA2T_CHECK(mem(other + 0x11u)[0] == (value == 0 ? 0x5au : 0xc0u));
                GA2T_CHECK(mem(other + 0x12u)[0] == (value == 0 ? 0x5au : 0xffu));
                GA2T_CHECK(mem(other + 0x13u)[0] == 0x5au);
            }
        }

        void layers(Env &env)
        {
            for (uint32_t flags : {0u, 8u, 0x80000008u})
                for (uint32_t indirect : {0u, 1u})
                {
                    auto seed = [&] {
                        openPacket();
                        put32(obj + 0x10u, other);
                        const uint32_t scene = indirect ? other : obj;
                        put32(scene, flags);
                        put32(scene + 4u, sentinel);
                        put32(scene + fade, node);
                        put32(node + 0x18u + 0x38u, 0xbf800000u);
                        put32(node + 0x18u + 0x28u, 0xffffffffu);
                        put32(node + 0x38u, 0xbf800000u);
                        put32(node + 0x28u, 0xffffffffu);
                        put32(sentinel, sentinel);
                    };
                    same(env, seed, [&] {
                        if (indirect) CScene_Omake_vfn_3(gptr<void>(obj));
                        else Game_DrawOmakeLayers_C01223(gptr<void>(obj));
                    }, [&] {
                        const uint32_t scene = indirect ? other : obj;
                        if ((flags & 8u) != 0u)
                        {
                            Common_DrawFadeTextures_C01101(gptr<void>(node));
                            Common_DrawSpriteList_C00557(gptr<void>(sentinel));
                        }
                    }, __LINE__);
                }
        }

        void sceneState(Env &env)
        {
            same(env, [&] { openPacket(); }, [&] { Game_SetSceneZState_C01374(); },
                 [&] { (void)Gs_SetZStateContext(0u, 0u, 1u, 0u); }, __LINE__);
            same(env, [&] {
                put32(obj + 8u, other);
                put32(kData_Ptr_Bgm_t232, node);
                put32(node + 0x7844u, 0u);
                put32(node + 0x7878u, 0u);
            }, [&] { CScene_Result_vfn_4(gptr<void>(obj)); }, [&] {
                put32(other, 7u);
#if GA2_DISC_IS(ZETTAI)
                Game_FadeOutBgm_C06709(gptr<void>(node), 0.5f);
#else
                Common_BgmMgrStop_C00705(gptr<void>(node), 0.5f);
#endif
            }, __LINE__);
        }

        void releases(Env &env)
        {
            for (uint32_t present : {0u, 1u})
            {
                same(env, [&] {
                    put32(obj + 0x60u, present ? node : 0u);
                    put32(kData_Object_C01021, other);
                    put32(other + 4u, table);
                    put32(table + 0x2cu, sentinel);
                    put32(sentinel, sentinel); // empty owner list
                    put32(node + 0x1cu, table + 0x100u);
                    put16(table + 0x108u, 0u);
                    put32(table + 0x10cu, stubAddress(0u));
                }, [&] { Game_ReleaseWord60_C02266(gptr<void>(obj)); }, [&] {
                    if (present)
                    {
                        Common_RemoveWordAndRelease_C00426(gptr<void>(table), sx(node));
                        put32(obj + 0x60u, 0u);
                    }
                }, __LINE__);
                same(env, [&] {
                    put32(obj + 0x14u, present ? node : 0u);
                    put32(obj + 0x10u, table);
                    put32(node, sentinel);
                    put32(node + 4u, sentinel);
                    put32(node + 8u, 3u);
                    put32(sentinel, node);
                    put32(sentinel + 4u, node);
                    const uint32_t pool = kData_Pool_CgNodes_t173;
                    put32(pool, node);
                    put32(pool + 4u, 0x80u);
                    put32(pool + 8u, 1u);
                }, [&] { Game_ReleaseCgNode14_C04180(gptr<void>(obj)); }, [&] {
                    if (present)
                    {
                        Common_ReleaseCgNode_C00549(gptr<void>(table), gptr<void>(node));
                        put32(obj + 0x14u, 0u);
                    }
                }, __LINE__);
            }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            for (uint32_t present : {0u, 1u})
            {
                clearState();
                fresh(env);
                stubs().reset();
                put32(obj + 0x7cu, 2u); // storage already marked released
                put32(kData_Ptr_C02779_t254, present ? node : 0u);
                put32(node + 0x10u, table);
                put16(table + 8u, 0xfffcu);
                put32(table + 0xcu, stubAddress(0u));
                Game_ReleaseRangeAndCall_C02779(gptr<void>(obj));
                GA2T_CHECK(stubs().seen.size() == present);
                if (present && !stubs().seen.empty())
                {
                    GA2T_CHECK(stubs().seen[0].a0 == sx(node - 4u));
                    GA2T_CHECK(stubs().seen[0].a1 == 3u);
                }
            }
#endif
        }

        void flags(Env &env)
        {
            for (uint32_t wordValue : {0u, 0x10u, 0xbau, 0xffffffffu})
                for (uint64_t on : {0ull, 1ull, 0x100000000ull})
                {
                    same(env, [&] {
                        using namespace t104env;
                        buildTable();
                        presetHandleTable();
                        presetInterfaceMgr();
                        put32(kData_Word_2b64c0_t103, kHT);
                        put32(obj + 4u, wordValue);
                        put32(obj + 0x24u, handleOf(3));
                        put32(kMgr + 0x1cu, handleOf(7));
                    }, [&] { Game_SetFlag16AndRefresh_C03965(gptr<void>(obj), on); }, [&] {
                        const uint32_t patched = on ? wordValue | 0x10u : wordValue & 0xffffffefu;
                        put32(obj + 4u, patched);
                        Game_SetRaNodeAndInterfaceFlags_C03941(gptr<void>(obj));
                    }, __LINE__);
                }
        }

        void remaining(Env &env)
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kObject = 0x5e0u, kFlag = 0x198u;
#else
            constexpr uint32_t kObject = 0x540u, kFlag = 0x198u;
#endif
            same(env, [&] {
                put32(kData_Ptr_Game_t232, obj);
                put32(obj + kObject, other);
                put32(other + kFlag, 2u); // no CG start
            }, [&] { GA2T_CHECK(Game_StartCgAndResetFlag_C02917() == 0u); }, [&] {
                (void)Game_StartCgAndClearFlag_C01486(sx(other));
                Game_SetFlagBit1(gptr<void>(other), 0);
            }, __LINE__);
#endif
#if GA2_FAMILY_IS(A)
            for (uint32_t kind : {0u, 1u, 10u, 0xffffffffu})
            {
                clearState();
                fresh(env);
                put32(obj + 0x168u, kind);
                put32(obj + 0x658u, sentinel);
                put32(obj + 0x65cu, sentinel); // empty range
                const uint32_t got = Game_ProbeRangeIfKind10_C06919(gptr<void>(obj), gptr<void>(other));
                GA2T_CHECK(got == 0u);
            }
#endif
            same(env, [&] {
                put32(kData_Obj_PktState_t161 + 0x34u, 0xffffffffu);
                put32(kData_Pool_2b6490_t148 + 0xcu, 0u);
            }, [&] { Game_WaitAndExpireRecords_C04056(); }, [&] {
                (void)Axl_WaitPacketSlot_C04591(0u);
                (void)sceGsSyncPath(0u);
                (void)Common_ExpireDelayedRecords_C00019(gptr<void>(kData_Pool_2b6490_t148), 0);
            }, __LINE__);
        }
    }

    int runW254Scenes()
    {
        const int before = ::ga2test::counters().failures;
        t197test::EnvGuard guard;
        t197test::Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return ::ga2test::counters().failures - before;
        w254::ramps(env);
        w254::sprite(env);
        w254::layers(env);
        w254::sceneState(env);
        w254::releases(env);
        w254::flags(env);
        w254::remaining(env);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW254Scenes);
}
GA2_END_DISC_NS
