// t203: the constructors (C03677, C02123, C02299, C02305, C04041, C02247). Each native is compared with a model that
// makes the same calls from the same seeded state; the words it sets are also checked directly.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t181_support.h"
#include "w_t197_support.h"

#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kObj = 0x00600000u, kHolder = 0x00601000u, kOwner = 0x00602000u, kSentinel = 0x00603000u,
                           kParent = 0x00604000u, kTarget = 0x00606000u, kMaker = 0x00608000u, kManagerAt = 0x00609000u,
                           kTableAt = 0x00680000u, kList = 0x0060c000u, kThing = 0x00690000u;

        void words(uint32_t at, std::initializer_list<uint32_t> list)
        {
            for (const uint32_t w : list)
            {
                put32(at, w);
                at += 4u;
            }
        }
        // handle tables with free slots, the default heap and the scene's draw list
        void seedScene()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            words(kPool + 4u, {kSlots, kSlots + 0x40u});
            words(kPool + 0x14u, {kTags, kTags + 0x40u});
            words(kPool + 0x20u, {kFree, kFree, kFree + 0x40u, kFree + 0x80u});
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
            t181test::seedDefaultHeap();
            put32(kData_Ptr_SceneHolder_t195, kHolder);
            put32(kData_Word_C01905, kHolder);
            put32(kHolder + 4u, kOwner);
            put32(kOwner + 0x2cu, kSentinel);
            put32(kSentinel, kSentinel);
            put32(kSentinel + 4u, kSentinel);
        }

        void valueTaskCases(Env &env)
        {
            for (const bool guest : {false, true})
                for (const uint32_t value : {0u, 0x89abcdefu})
                {
                    same(
                        env,
                        [] {
                            seedScene();
                            std::memset(mem(kObj), 0xc3, 0x80u);
                        },
                        [&] {
                            (void)invoke<&Common_ConstructValueTask_C03677>(
                                env, guest, kAddr_Common_ConstructValueTask_C03677, gptr<void>(kObj), value);
                            GA2T_CHECK(!guest || env.preserved());
                            GA2T_CHECK(get32(kObj + 0x34u) == 0x11u && get32(kObj + 0x48u) == value);
                            GA2T_CHECK(get32(kObj + 0x8u) == kData_VTab_Task8_t203 &&
                                       get32(kObj + 0x24u) == kData_VTab_Task24_t203 &&
                                       get32(kObj + 0x2cu) == kData_VTab_Task2c_t203);
                            GA2T_CHECK(get32(kObj + 0x4cu) == 0u && get32(kObj + 0x50u) == 0u &&
                                       get32(kObj + 0x5cu) == 0u && get32(kObj + 0x54u) == 0xc3c3c3c3u &&
                                       get32(kObj + 0x58u) == 0xc3c3c3c3u && get32(kObj + 0x60u) == 0xc3c3c3c3u);
                        },
                        [&] {
                            (void)Common_ConstructTaskBase_C00086(gptr<void>(kObj), 0x11u, 0u);
                            words(kObj + 0x48u, {value, 0u, 0u});
                            put32(kObj + 0x5cu, 0u);
                            put32(kObj + 0x8u, kData_VTab_Task8_t203);
                            put32(kObj + 0x24u, kData_VTab_Task24_t203);
                            put32(kObj + 0x2cu, kData_VTab_Task2c_t203);
                        },
                        __LINE__);
                }
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kA = 0x189d38u, kB = 0x189da0u, kC = 0x189dc8u, kD = 0x18a3c0u, kCall = 0x1fee80u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kA = 0x197368u, kB = 0x1973b8u, kC = 0x1973e0u, kD = 0x1979d8u, kCall = 0x218520u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kA = 0x18b7d8u, kB = 0x18b840u, kC = 0x18b868u, kD = 0x18be60u, kCall = 0x200928u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kA = 0x19ca18u, kB = 0x19ca68u, kC = 0x19ca90u, kD = 0x19d088u, kCall = 0x225120u;
#else
        constexpr uint32_t kA = 0x197ec8u, kB = 0x197f18u, kC = 0x197f40u, kD = 0x198538u, kCall = 0x219590u;
#endif

        uint32_t effectModel(uint32_t handler, uint32_t second)
        {
            const uint32_t object = C00059(0x160u).addr;
            (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x89u, handler, 0u);
            put32(object + 0x8u, kData_VTab_Obj8_t203);
            put32(object + 0x24u, kData_VTab_Obj24_t203);
            put32(object + 0x2cu, kData_VTab_Obj2c_t203);
            put32(kData_Word_ObjSerial_t203, get32(kData_Word_ObjSerial_t203) + 1u);
            put32(object + 0x50u, second);
            return object;
        }

        void effectCases(Env &env)
        {
            for (const bool guest : {false, true})
                for (const uint32_t serial : {41u, 0xffffffffu})
                    for (const bool other : {false, true})
                    {
                        uint32_t got = 0u, want = 1u;
                        same(
                            env,
                            [&] {
                                seedScene();
                                put32(kData_Word_ObjSerial_t203, serial);
                            },
                            [&] {
                                got = static_cast<uint32_t>(
                                    other ? invoke<&Game_NewEffectObjectB_C02305>(env, guest,
                                                                                  kAddr_Game_NewEffectObjectB_C02305)
                                          : invoke<&Game_NewEffectObjectA_C02299>(env, guest,
                                                                                  kAddr_Game_NewEffectObjectA_C02299));
                                GA2T_CHECK(!guest || env.preserved());
                                GA2T_CHECK(get32(kData_Word_ObjSerial_t203) == serial + 1u);
                                GA2T_CHECK(get32(got + 0x34u) == 0x89u);
                                GA2T_CHECK(get32(got + 0x4cu) == (other ? kC : kA) &&
                                           get32(got + 0x50u) == (other ? kD : kB));
                                GA2T_CHECK(get32(got + 0x8u) == kData_VTab_Obj8_t203 &&
                                           get32(got + 0x24u) == kData_VTab_Obj24_t203 &&
                                           get32(got + 0x2cu) == kData_VTab_Obj2c_t203);
                            },
                            [&] { want = effectModel(other ? kC : kA, other ? kD : kB); }, __LINE__);
                        GA2T_CHECK(got == want && got != 0u);
                    }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kUnitBytes = 0xc94u, kVectors = 0xb60u, kCleared = 0xb50u, kTargets = 0xb64u;
#else
        constexpr uint32_t kUnitBytes = 0xae0u, kVectors = 0xa60u, kCleared = 0xa50u, kTargets = 0xa64u;
#endif

        void unitCases(Env &env)
        {
            for (const bool guest : {false, true})
            {
                const auto seed = [] {
                    seedScene();
                    std::memset(mem(kObj), 0xc3, kUnitBytes);
                    put32(kData_AxlBss + 0x1da0u, 4u);
                    put32(kData_AxlBss + 0x1da0u + 4u * 6u, 0x12345678u);
                    words(kData_Table_UnitWords_t195, {0x77770001u, 0x77770002u});
                    put32(kData_Word_UnitTime_t203, 0x42360000u);
                };
                same(
                    env, seed,
                    [&] {
                        (void)invoke<&CUnitEnemy_CUnitEnemy>(env, guest, kAddr_CUnitEnemy_CUnitEnemy, gptr<void>(kObj));
                        GA2T_CHECK(!guest || env.preserved());
                        GA2T_CHECK(get32(kObj + 0x8u) == kData_VTab_Unit8_t203 &&
                                   get32(kObj + 0x24u) == kData_VTab_Unit24_t203 &&
                                   get32(kObj + 0x2cu) == kData_VTab_Unit2c_t203);
                        for (uint32_t i = 0; i < 32u; ++i)
                            GA2T_CHECK(get32(kObj + kVectors + 4u * i) == (i % 4u == 3u ? 0x3f800000u : 0u));
                        GA2T_CHECK(get32(kObj + kCleared) == 0u);
#if GA2_DISC_IS(EIGOU_1)
                        GA2T_CHECK(get32(kObj + 0xc8cu) == 0x42360000u && get32(kObj + 0xc90u) == 0x42360000u);
                        for (uint32_t off = 0xc78u; off < 0xc8cu; off += 4u)
                            GA2T_CHECK(get32(kObj + off) == 0u);
#endif
                    },
                    [] {
                        CUnit_CUnit(gptr<void>(kObj));
                        put32(kObj + 0x8u, kData_VTab_Unit8_t203);
                        put32(kObj + 0x24u, kData_VTab_Unit24_t203);
                        put32(kObj + 0x2cu, kData_VTab_Unit2c_t203);
#if GA2_DISC_IS(EIGOU_1)
                        words(kObj + 0xc78u, {0u, 0u, 0u, 0u, 0u, 0x42360000u, 0x42360000u});
#endif
                        Game_ResetLargeObjectAndClear_C02131(gptr<void>(kObj));
                        for (uint32_t i = 0; i < 8u; ++i)
                            words(kObj + kVectors + 0x10u * i, {0u, 0u, 0u, 0x3f800000u});
                        put32(kObj + kCleared, 0u);
                    },
                    __LINE__);
            }
        }

#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kUpdate = 0x194088u, kDraw = 0x195158u, kRecordCall = 0x194cf0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kUpdate = 0x199728u, kDraw = 0x19a808u, kRecordCall = 0x19a3a0u;
#else
        constexpr uint32_t kUpdate = 0x194be8u, kDraw = 0x195cb8u, kRecordCall = 0x195850u;
#endif

        uint32_t shotModel(int32_t index, float speed)
        {
            const uint32_t object = C00059(0x160u).addr;
            (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, kUpdate, 0u);
            put32(object + 0x8u, kData_VTab_Obj8_t203);
            put32(object + 0x24u, kData_VTab_Obj24_t203);
            put32(object + 0x2cu, kData_VTab_Obj2c_t203);
            put32(kData_Word_ObjSerial_t203, get32(kData_Word_ObjSerial_t203) + 1u);
            put32(object + 0x50u, kDraw);
            const uint32_t record = C00059(0x28u).addr;
            words(record, {3u, 0u, 0u, 0u});
            put32(record + 0x1cu, kData_VTab_ShotRecord_t203);
            put32(object + 0x60u, record);
            words(record + 0x10u, {0u, 0u, 0u});
            words(record + 0x20u, {0u, 0u});
            C00422(gptr<void>(kOwner), record);
            const uint32_t target = get32(kParent + kTargets + 4u * static_cast<uint32_t>(index));
            words(record + 0x10u, {1u, 0u, 1u});
            words(record + 0x20u, {kRecordCall, object});
            put32(object + 0x110u, 0u);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(target + 0x90u + 4u * i, i % 5u == 0u ? 0x3f800000u : 0u);
            words(object + 0x70u, {kParent, 0u});
            words(object + 0x80u, {0u, 0u, 0u, 0x3f800000u});
            putF(object + 0x90u, speed);
            putF(object + 0x94u, speed);
            put32(object + 0x98u, 0x417fae14u);
            std::memcpy(mem(object + 0xa0u), mem(target + 0x90u), 0x40u);
            words(object + 0xd0u, {0u, 0u, 0u, 0x3f800000u});
            put32(object + 0xe0u, static_cast<uint32_t>(index));
            putF(object + 0x118u, static_cast<float>(index));
            words(object + 0x120u, {0u, 0x3f800000u, 0u, 0x3f800000u});
            const uint32_t block = kScratch;
            words(block, {0x41700000u, 0x80u, 0xffu, 0x80u, 1u, 1u, 0x40u, 0x40u, 0u, 1u, 3u, 0x453b8000u, 0x42480000u, 1u});
            const uint32_t shot = C00059(0x270u).addr;
            Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(block), target + 0x90u, 0u);
            put32(object + 0x114u, shot);
            put32(shot + 0x248u, 0u);
            put32(shot + 0x250u, 0u);
            words(object + 0x68u, {get32(kData_Word_ShotPair_t203), get32(kData_Word_ShotPair_t203)});
            const uint32_t counts = kParent + kTargets + 0x2cu; // +0xa90 (+0xb90)
            put32(counts, 0u);
            put32(counts + 4u, get32(counts + 4u) + 1u);
            put32(counts + 8u, 0u);
            return object;
        }

        void shotCases(Env &env)
        {
            // the block's words as the listing stores them
            constexpr uint32_t kWords[14] = {0x41700000u, 0x80u, 0xffu, 0x80u, 1u, 1u, 0x40u, 0x40u, 0u, 1u, 3u,
                                             0x453b8000u, 0x42480000u, 1u};
            for (const bool guest : {false, true})
                for (const int32_t index : {0, 7})
                    for (const float speed : {2.5f, -0.0f})
                    {
                        uint32_t got = 0u, want = 1u;
                        const auto seed = [&] {
                            seedScene();
                            put32(kData_Ptr_Scene_t203, kHolder);
                            put32(kData_Word_ObjSerial_t203, 100u);
                            std::memset(mem(kParent), 0xc3, 0xc00u);
                            put32(kParent + kTargets + 4u * static_cast<uint32_t>(index), kTarget);
                            put32(kParent + kTargets + 0x30u, 5u);
                            std::memset(mem(kTarget), 0xc3, 0x100u);
                            put32(kData_Word_ShotPair_t203, 0x3f123456u);
                            put32(kData_Word_ShotScale_t195, 0x41234567u);
                        };
                        same(
                            env, seed,
                            [&] {
                                got = static_cast<uint32_t>(invoke<&Game_NewShotEffect_C02247>(
                                    env, guest, kAddr_Game_NewShotEffect_C02247, gptr<void>(kParent), index, speed));
                                GA2T_CHECK(!guest || env.preserved());
                                GA2T_CHECK(get32(kData_Word_ObjSerial_t203) >= 101u);
                                GA2T_CHECK(get32(got + 0x4cu) == kUpdate && get32(got + 0x50u) == kDraw);
                                GA2T_CHECK(get32(got + 0x94u) == floatBitsOf(speed) &&
                                           get32(got + 0x90u) == floatBitsOf(speed));
                                GA2T_CHECK(get32(got + 0x118u) == floatBitsOf(static_cast<float>(index)));
                                const uint32_t record = get32(got + 0x60u), shot = get32(got + 0x114u);
                                GA2T_CHECK(get32(record) == 3u && get32(record + 0x20u) == kRecordCall &&
                                           get32(record + 0x24u) == got);
                                GA2T_CHECK(get32(got + 0x68u) == 0x3f123456u && get32(got + 0x6cu) == 0x3f123456u);
                                GA2T_CHECK(get32(kParent + kTargets + 0x30u) == 6u);
                                GA2T_CHECK(get32(kParent + kTargets + 0x2cu) == 0u &&
                                           get32(kParent + kTargets + 0x34u) == 0u);
                                GA2T_CHECK(get32(kTarget + 0x90u) == 0x3f800000u && get32(kTarget + 0x94u) == 0u &&
                                           get32(kTarget + 0xccu) == 0x3f800000u);
                                // the shot object's copy of the parameter block
                                for (uint32_t i = 0; i < 13u; ++i)
                                    GA2T_CHECK(i == 6u || get32(shot + 0x164u + 4u * i) == kWords[i]);
                            },
                            [&] { want = shotModel(index, speed); }, __LINE__);
                        GA2T_CHECK(got == want && got != 0u);
                    }
        }
#endif

#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kManagerBytes = 0x4cu;
#else
        constexpr uint32_t kManagerBytes = 0x48u;
#endif

        // A handle table, and two objects in it whose handles are the interface manager's words 9 and 10.
        struct Targets
        {
            uint32_t table = 0u, nine = 0u, ten = 0u;
        };
        Targets g_targets;

        void seedAdv(bool haveTable, bool haveManager)
        {
            seedScene();
            AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690), kThing, 0x80 * 8, 0x80);
            put32(kList, kList);
            put32(kList + 4u, kList);
            std::memset(mem(kObj), 0xc3, 0x100u);
            g_targets = {};
            put32(kData_Word_RaTables_t203, 0u);
            put32(kData_Ptr_AdvInterfaceMgr_t203, 0u);
            if (haveTable)
            {
                Common_InitRaHandleTables_C00077(gptr<void>(kTableAt));
                g_targets.table = kTableAt;
                put32(kData_Word_RaTables_t203, kTableAt);
            }
            if (haveManager)
            {
                std::memset(mem(kManagerAt), 0, 0x60u);
                put32(kData_Ptr_AdvInterfaceMgr_t203, kManagerAt);
                if (haveTable)
                {
                    g_targets.nine = Common_LinkObjectIntoGroup_C00079(gptr<void>(kTableAt), gptr<void>(kTarget), 1u, 0u);
                    g_targets.ten =
                        Common_LinkObjectIntoGroup_C00079(gptr<void>(kTableAt), gptr<void>(kTarget + 0x100u), 1u, 0u);
                    put32(kManagerAt + 4u + 4u * 9u, g_targets.nine);
                    put32(kManagerAt + 4u + 4u * 10u, g_targets.ten);
                }
            }
        }

        void advModel(uint32_t source)
        {
            (void)Common_ConstructTaskBase_C00086(gptr<void>(kObj), 0xbu, 0u);
            uint32_t table = get32(kData_Word_RaTables_t203);
            put32(kObj + 0x8u, kData_VTab_AdvCtrl8_t203);
            put32(kObj + 0x24u, kData_VTab_AdvCtrl24_t203);
            put32(kObj + 0x2cu, kData_VTab_AdvCtrl2c_t203);
            words(kObj + 0x48u, {0u, 0u, 0u});
            words(kObj + 0x9cu, {0u, 0u});
            put32(kData_Word_AdvCurrentCtrl_t203, kObj);
#if GA2_DISC_IS(EIGOU_1)
            for (const uint32_t word : {9u, 10u})
#else
            for (const uint32_t word : {9u})
#endif
            {
                if (word == 10u)
                    table = get32(kData_Word_RaTables_t203);
                if (table == 0u)
                {
                    table = C00059(0x144cu).addr;
                    Common_InitRaHandleTables_C00077(gptr<void>(table));
                    put32(kData_Word_RaTables_t203, table);
                }
                uint32_t manager = get32(kData_Ptr_AdvInterfaceMgr_t203);
                if (manager == 0u)
                {
                    manager = C00059(kManagerBytes).addr;
                    AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
                    put32(kData_Ptr_AdvInterfaceMgr_t203, manager);
                }
                const uint32_t target =
                    HandleTable_GetValue(gptr<void>(table), get32(manager + 4u + 4u * word));
                put32(target + 0x7cu, kObj);
                put32(target + 0x78u, kCall);
            }
            const uint32_t maker = C00059(0x68u).addr;
            (void)AdvMode_CThumbnailMaker_Construct_C04170(gptr<void>(maker), 0xffu, source);
            put32(kObj + 0x9cu, get32(maker + 0x30u));
        }

        void advCases(Env &env)
        {
            for (const bool guest : {false, true})
                for (const bool haveTable : {false, true})
                    for (const bool haveManager : {false, true})
                    {
                        same(
                            env, [&] { seedAdv(haveTable, haveManager); },
                            [&] {
                                (void)invoke<&AdvMode_CAdvCtrl_CAdvCtrl>(env, guest, kAddr_AdvMode_CAdvCtrl_CAdvCtrl,
                                                                          gptr<void>(kObj), static_cast<uint32_t>(kList));
                                GA2T_CHECK(!guest || env.preserved());
                                GA2T_CHECK(get32(kData_Word_AdvCurrentCtrl_t203) == kObj);
                                GA2T_CHECK(get32(kObj + 0x34u) == 0xbu);
                                GA2T_CHECK(get32(kObj + 0x8u) == kData_VTab_AdvCtrl8_t203 &&
                                           get32(kObj + 0x24u) == kData_VTab_AdvCtrl24_t203 &&
                                           get32(kObj + 0x2cu) == kData_VTab_AdvCtrl2c_t203);
                                GA2T_CHECK(get32(kObj + 0x48u) == 0u && get32(kObj + 0x4cu) == 0u &&
                                           get32(kObj + 0x50u) == 0u && get32(kObj + 0xa0u) == 0u);
                                GA2T_CHECK(get32(kData_Word_RaTables_t203) != 0u &&
                                           get32(kData_Ptr_AdvInterfaceMgr_t203) != 0u);
                                if (haveTable && haveManager)
                                {
                                    const uint32_t nine =
                                        HandleTable_GetValue(gptr<void>(kTableAt), g_targets.nine);
                                    GA2T_CHECK(nine != 0u && get32(nine + 0x78u) == kCall && get32(nine + 0x7cu) == kObj);
#if GA2_DISC_IS(EIGOU_1)
                                    const uint32_t ten = HandleTable_GetValue(gptr<void>(kTableAt), g_targets.ten);
                                    GA2T_CHECK(ten != nine && get32(ten + 0x78u) == kCall && get32(ten + 0x7cu) == kObj);
#endif
                                }
                            },
                            [&] { advModel(kList); }, __LINE__);
                    }
        }
    }

    int runW203Objects()
    {
        const int before = counters().failures;
        EnvGuard guard;
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                valueTaskCases(env);
                effectCases(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                unitCases(env);
                shotCases(env);
#endif
                advCases(env);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW203Objects);
}
GA2_END_DISC_NS
