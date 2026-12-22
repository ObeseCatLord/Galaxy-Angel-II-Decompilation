// t207: the list hiding routines, the shot object made once, and the constructors (C02681..3, C03046, C02775, C03195,
// C03096, C03120, C01759). Expected callee sequences come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t112.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/vu0.h"
#include "ga2/ee.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t34.h"
#include "w_strtod_env.h"
#include "w_t181_support.h"
#include "w_t207_support.h"
#include "w_t44_idx_env.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t207test;

    namespace
    {
        constexpr uint32_t kObj = 0x00a00000u, kHolder = 0x00a10000u, kOwner = 0x00a11000u, kSentinel = 0x00a12000u;

        void words207(uint32_t at, std::initializer_list<uint32_t> values)
        {
            for (const uint32_t w : values)
            {
                put32(at, w);
                at += 4u;
            }
        }

        // handle tables with free slots, the default heap and the scene's draw list
        void seedScene207()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            words207(kPool + 4u, {kSlots, kSlots + 0x40u});
            words207(kPool + 0x14u, {kTags, kTags + 0x40u});
            words207(kPool + 0x20u, {kFree, kFree, kFree + 0x40u, kFree + 0x80u});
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

        // ------------------------------------------------------------------------------------------------ C03046
        void shotCases207()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kSize = 0x240u, kScale = 0x218u;
#else
            constexpr uint32_t kSize = 0x270u, kScale = 0x228u;
#endif
            for (const uint32_t slot : {0u, 0x00a20000u, 1u})
            {
                const Seed207 seed = [&](World &) {
                    seedScene207();
                    std::memset(mem(kObj), 0x3c, 0x100u);
                    put32(kObj + 0x58u, slot);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kObj + 0x60u + 4u * i, i % 5u == 0u ? 0x3f800000u : 0x40000000u + i);
                };
                same207(
                    seed,
                    [](R5900Context &, PS2Runtime &) -> uint64_t {
                        Game_EnsureShotObject_C03046(gptr<void>(kObj));
                        return 0u;
                    },
                    [&](R5900Context &, PS2Runtime &) -> uint64_t {
                        if (slot != 0u)
                            return 0u;
                        words207(kScratch207, {0x41700000u, 0xffu, 0x10u, 0x80u, 1u, 1u, 0x20u, 0x10u, 0x3d4cccccu, 0u, 3u,
                                               0x447a0000u, 0x42480000u});
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
                        put32(kScratch207 + 0x34u, 1u);
#endif
                        const uint32_t made = C00059(kSize).addr;
                        Game_ConstructShotObject_C01900(gptr<void>(made), gptr<const void>(kScratch207), kObj + 0x60u, 0u);
                        put32(kObj + 0x58u, made);
                        Game_ResetMatrixBuffers(gptr<void>(made));
                        put32(made + kScale, 0x3f800000u);
                        Game_SetMatrixWithParent(gptr<void>(made), gptr<void>(kObj + 0x60u), 0.0f);
                        return 0u;
                    },
                    __LINE__);
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        // ------------------------------------------------------------------------------------- C02681, C02682, C02683
        constexpr uint32_t kLists = 0x00a30000u, kKeyTable = 0x00a50000u, kVtable = 0x00a58000u, kNodes = 0x00a59000u,
                           kSlotObjects = 0x00a5a000u, kRelease = 0x002bfc00u, kReleased = 0x00a5b000u;

        void releaseHandler207(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint32_t n = get32(kReleased);
            put32(kReleased, n + 1u);
            put32(kReleased + 4u + 8u * n, static_cast<uint32_t>(get(*ctx, 4u)));
            put32(kReleased + 8u + 8u * n, static_cast<uint32_t>(get(*ctx, 5u)));
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void listCases207()
        {
            using Fn = int32_t (*)(gptr<void>);
            struct Case
            {
                uint32_t none, first, second;
            };
            const Case cases[] = {{0x1234u, 0x1234u, 0x1234u}, {0x1234u, 0x205u, 0x1234u}, {0x1234u, 0x1234u, 0x406u},
                                  {0x80000001u, 0x205u, 0x406u}};
            for (const Fn fn : {+[](gptr<void> s) { return Game_HideListsReleaseBanks_C02681(s); },
                                +[](gptr<void> s) { return Game_HideListsReleaseBanks_C02682(s); },
                                +[](gptr<void> s) { return Game_HideListsReleaseBanks_C02683(s); }})
                for (const Case &k : cases)
                {
                    const uint32_t inline_[4]{kObj + 0x60u, kObj + 0x84u, kObj + 0xacu, kObj + 0xd8u};
                    const uint32_t pointed[6]{0x104u, 0x108u, 0xd0u, 0xd4u, 0xfcu, 0x100u};
                    const Seed207 seed = [&](World &w) {
                        std::memset(mem(kObj), 0, 0x200u);
                        std::memset(mem(kLists), 0, 0x400u);
                        for (const uint32_t list : inline_)
                            put32(list + 0x1cu, 0xffu);
                        for (uint32_t i = 0; i < 6u; ++i)
                        {
                            put32(kLists + 0x40u * i + 0x1cu, 0x31u);
                            put32(kObj + pointed[i], kLists + 0x40u * i);
                        }
                        put32(kObj + 0x130u, k.first);
                        put32(kObj + 0x134u, k.second);
                        put32(kData_Word_BankNone_t207, k.none);
                        put32(kData_Ptr_KeyedSlotTable_C00855, kKeyTable);
                        std::memset(mem(kKeyTable), 0, 0x2000u);
                        uint32_t n = 0u;
                        for (const uint32_t key : {0x205u, 0x406u})
                        {
                            const uint32_t slot = key & 0x1ffu, object = kSlotObjects + 0x20u * n, node = kNodes + 0x10u * n;
                            put32(kKeyTable + 0x82cu + 4u * slot, key);
                            put32(kKeyTable + 0x2cu + 4u * slot, object);
                            words207(object, {kVtable, node, node + 8u});
                            ++n;
                        }
                        words207(kVtable + 0x18u, {0u, kRelease});
                        put32(kReleased, 0u);
                        w.runtime.registerFunction(kRelease, &releaseHandler207);
                    };
                    uint32_t calls = 0u;
                    same207(
                        seed,
                        [&](R5900Context &, PS2Runtime &) {
                            const uint64_t v = sx207(static_cast<uint32_t>(fn(gptr<void>(kObj))));
                            calls = get32(kReleased);
                            GA2T_CHECK(get32(kObj + 0x130u) == k.none && get32(kObj + 0x134u) == k.none);
                            GA2T_CHECK(v == sx207(k.none));
                            for (const uint32_t list : inline_)
                                GA2T_CHECK(get32(list + 0x1cu) == 0xfeu);
                            for (uint32_t i = 0; i < 6u; ++i)
                                GA2T_CHECK(get32(kLists + 0x40u * i + 0x1cu) == 0x30u);
                            return v;
                        },
                        [&](R5900Context &, PS2Runtime &) {
                            for (const uint32_t list : inline_)
                                Game_SetCgListVisible(gptr<void>(list), 0);
                            for (uint32_t i = 0; i < 6u; ++i)
                                Game_SetCgListVisible(gptr<void>(kLists + 0x40u * i), 0);
                            for (const uint32_t at : {0x130u, 0x134u})
                                if (get32(kObj + at) != k.none)
                                {
                                    (void)Common_ReleaseBankSlot_C01875(sx207(get32(kObj + at)));
                                    put32(kObj + at, k.none);
                                }
                            return sx207(k.none);
                        },
                        __LINE__);
                    GA2T_CHECK(calls == (k.first != k.none ? 1u : 0u) + (k.second != k.none ? 1u : 0u));
                }
        }

        // ------------------------------------------------------------------------------------------ the constructors
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kUpdate75 = 0x001bd6d8u, kRelease75 = 0x001bda48u;
        constexpr uint32_t kUpdate96 = 0x001d18b8u, kRelease96 = 0x001d3530u, kDraw96 = 0x001d2460u;
        constexpr uint32_t kUpdate20 = 0x001d6038u, kRelease20 = 0x001d6e88u, kDraw20 = 0x001d6ba0u;
        constexpr uint32_t kUpdate59 = 0x00170b90u, kRelease59 = 0x00170638u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kUpdate75 = 0x001c3200u, kRelease75 = 0x001c3570u;
        constexpr uint32_t kUpdate96 = 0x001d9018u, kRelease96 = 0x001dacc8u, kDraw96 = 0x001d9bf8u;
        constexpr uint32_t kUpdate20 = 0x001dd828u, kRelease20 = 0x001de708u, kDraw20 = 0x001de420u;
        constexpr uint32_t kUpdate59 = 0x00174860u, kRelease59 = 0x00174308u;
#else
        constexpr uint32_t kUpdate75 = 0x001be270u, kRelease75 = 0x001be5e0u;
        constexpr uint32_t kUpdate96 = 0x001d2450u, kRelease96 = 0x001d40c8u, kDraw96 = 0x001d2ff8u;
        constexpr uint32_t kUpdate20 = 0x001d6bd0u, kRelease20 = 0x001d7a20u, kDraw20 = 0x001d7738u;
        constexpr uint32_t kUpdate59 = 0x001716b0u, kRelease59 = 0x00171158u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTicks = 0x21cu, kTime = 0x2e0u, kFlagA = 0x228u, kFlagB = 0x398u, kOwnerField = 0xd74u,
                           kPools = 0x734u, kModels = 0x728u, kCurrent = 0x5fcu;
#else
        constexpr uint32_t kTicks = 0x210u, kTime = 0x2ccu, kFlagA = 0x21cu, kFlagB = 0x378u, kOwnerField = 0xc74u,
                           kPools = 0x670u, kModels = 0x664u, kCurrent = 0x554u;
#endif

        float floatFromBits207(uint32_t bits) { return ::ga2::floatFromBits(bits); }

        uint32_t sprite207(uint32_t group, uint32_t update, uint32_t release)
        {
            const uint32_t object = C00059(0x160u).addr;
            (void)Common_ConstructObjBase_C01461(gptr<void>(object), group, update, 0u);
            put32(object + 0x8u, kData_Vtbl_ModelSpriteBase_t195);
            put32(object + 0x2cu, kData_Vtbl_ModelSpriteSecond_t195);
            put32(object + 0x24u, kData_Vtbl_ModelSpriteThird_t195);
            put32(kData_Word_ObjSerial_t195, get32(kData_Word_ObjSerial_t195) + 1u);
            put32(object + 0x50u, release);
            return object;
        }

        void plainCases207()
        {
            const Seed207 seed = [](World &) {
                seedScene207();
                put32(kData_Word_ObjSerial_t195, 0x100u);
                std::memset(mem(kObj), 0x5a, 0x2000u);
            };
            same207(
                seed, [](R5900Context &, PS2Runtime &) { return uint64_t{Game_CreateSpriteTask8C_C02775().addr}; },
                [](R5900Context &, PS2Runtime &) { return uint64_t{sprite207(0x8cu, kUpdate75, kRelease75)}; }, __LINE__);
            same207(
                seed,
                [](R5900Context &, PS2Runtime &) { return uint64_t{Game_ConstructTreeChild_C03195(gptr<void>(kObj))}; },
                [](R5900Context &, PS2Runtime &) {
                    (void)Common_ConstructTreeTask_C00087(gptr<void>(kObj));
                    put32(kObj + 0x24u, kData_Vtbl_TreeThird_t207);
                    put32(kObj + 0x8u, kData_Vtbl_TreeBase_t207);
                    put32(kObj + 0x2cu, kData_Vtbl_TreeSecond_t207);
                    words207(kObj + 0x16a8u, {0u, 0u, 1u, 1u});
                    return uint64_t{kData_Vtbl_TreeThird_t207};
                },
                __LINE__);
        }

        constexpr uint32_t kManager = 0x00a60000u, kTable = 0x00a68000u, kDesc = 0x00a70000u, kClump = 0x00a71000u,
                           kMotion = 0x00a72000u, kCloneObjects = 0x00810000u, kAtoms = 0x00820000u,
                           kParent = 0x00a74000u, kSource = 0x00a76000u, kModel = 0x00a77000u;

        void seedEffect207(uint32_t ticks, float factor, uint32_t sourceTime, uint32_t current)
        {
            seedScene207();
            put32(kData_Word_ObjSerial_t195, 0x100u);
            put32(kData_Ptr_ObjMgr_t195, kManager);
            put32(kData_Ptr_Game_t200, kManager);
            AxlFixedMemPool_Init(gptr<void>(kManager + kPools), kCloneObjects, 0x2000, 0x400);
            AxlFixedMemPool_Init(gptr<void>(kManager + kPools + 0x18u), kAtoms, 0x2000, 0x800);
            put32(kManager + kModels, kTable);
            put32(kManager + kCurrent, current);
            for (uint32_t i = 0; i < 0x80u; ++i)
                put32(kTable + 4u * i, kDesc);
            put32(kDesc + 0xcu, kClump);
            put32(kDesc + 0x1cu, kMotion);
            put32(kMotion + 0x10u, 0x5f544d41u);
            put32(kMotion + 0x14u, 1u);
            std::memset(mem(kParent), 0, 0x1000u);
            put32(kParent + 0x168u, 9u);
            put32(kParent + kTicks, ticks);
            put32(kParent + kTime, floatBitsOf(factor));
            put32(kParent + kFlagA, 7u);
            put32(kParent + kOwnerField, 0x00a78000u);
            std::memset(mem(kSource), 0, 0x100u);
            put32(kSource + 8u, kModel);
            put32(kSource + 0x20u, 0x33u);
            put32(kSource + 0x2cu, sourceTime);
            std::memset(mem(kModel), 0, 0x100u);
            words207(kModel + 0x30u, {0x3f800001u, 0x40000002u, 0x40400003u, 0x40800004u});
            put32(kData_Word_ModelColorA_t207, 0x80402010u);
            put32(kData_Word_ModelColorB_t207, 0x10204080u);
        }

        void addRecord207(uint32_t object)
        {
            const uint32_t record = C00059(0x28u).addr;
            words207(record, {3u, 0u, 0u, 0u});
            put32(record + 0x1cu, kData_Vtbl_DrawRecord_t195);
            put32(object + 0x60u, record);
            words207(record + 0x10u, {0u, 0u, 0u});
            words207(record + 0x20u, {0u, 0u});
            C00422(gptr<void>(kOwner), record);
        }

        void clone207(uint32_t slot, uint32_t descriptor)
        {
            const uint32_t clone = Common_CloneModel_C00641(gptr<void>(kManager + kPools), gptr<void>(descriptor)).addr;
            put32(slot, clone);
            Axl_SetFloat_4(gptr<void>(get32(clone + 4u)), 0.0f);
        }

        void identity207(uint32_t at)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                put32(at + 4u * i, i % 5u == 0u ? 0x3f800000u : 0u);
        }

        struct EffectCase
        {
            uint32_t ticks;
            float factor;
            uint32_t time, current, left;
        };
        const EffectCase kEffects[] = {
            {1000u, 1.5f, 10u, 9u, 985u},
            {5u, 0.75f, 0xfffffff6u, 8u, 12u}, // a negative time: -7.5 truncates to -7
            {0u, 2.0f, 3u, 0u, 0xfffffffau},
        };

        void effectCases207()
        {
            for (const EffectCase &k : kEffects)
            {
                const Seed207 seed = [&](World &) { seedEffect207(k.ticks, k.factor, k.time, k.current); };
                same207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) {
                        const uint32_t object =
                            Game_CreateEffectObject_C03096(gptr<void>(kParent), gptr<void>(kSource)).addr;
                        GA2T_CHECK(object != 0u && get32(kParent + kTicks) == k.left);
                        GA2T_CHECK(get32(object + 0xc8u) == 0x80402010u && get32(object + 0x9cu) == 2u);
                        return uint64_t{object};
                    },
                    [&](R5900Context &, PS2Runtime &) {
                        const uint32_t object = sprite207(0x82u, kUpdate96, kRelease96);
                        addRecord207(object);
                        const uint32_t record = get32(object + 0x60u);
                        put32(kParent + kFlagA, 0u);
                        put32(kParent + kFlagB, 1u);
                        put32(object + 0x6cu, 0x3f800001u);
                        put32(object + 0x78u, 0x3f800001u);
                        put32(object + 0x70u, 0x40000002u);
                        put32(object + 0x7cu, 0x40000002u);
                        put32(object + 0x74u, 0x40400003u);
                        put32(object + 0x80u, 0x40400003u);
                        put32(object + 0x84u, floatBitsOf(5.0f));
                        put32(object + 0x88u, floatBitsOf(100.0f));
                        put32(record + 0x20u, kDraw96);
                        put32(record + 0x24u, object);
                        put32(object + 0x8cu, kParent);
                        put32(object + 0x94u, kSource);
                        put32(kParent + kTicks, k.left);
                        words207(record + 0x10u, {1u, 0u, 1u});
                        put32(object + 0x98u, 0u);
                        words207(object + 0xa4u, {0u, 0u});
                        words207(object + 0xb0u, {0u, 0u, 0u, 0x3f800000u});
                        clone207(object + 0x64u, kDesc);
                        Axl_SetWord_0(gptr<void>(get32(get32(object + 0x64u) + 4u)), 1u);
                        put32(object + 0xa0u, 0u);
                        clone207(object + 0x68u, kDesc);
                        Axl_SetWord_0(gptr<void>(get32(get32(object + 0x68u) + 4u)), 1u);
                        identity207(get32(object + 0x64u) + 0x10u);
                        identity207(get32(object + 0x68u) + 0x10u);
                        put32(object + 0x9cu, 2u);
                        words207(object + 0xc0u, {0x80402010u, 0x80402010u, 0x80402010u, 0x80402010u});
                        identity207(object + 0xd0u);
                        const uint32_t sprite =
                            Game_NewIndexedCloneSprite_C02404(10, sx207(kModel), 1u, 0u, 0.0f, 0.0f, 0.0f).addr;
                        const uint32_t word = get32(sprite + 0x30u);
                        put32(object + 0x110u, 1u);
                        put32(object + 0xc0u, word);
                        return uint64_t{object};
                    },
                    __LINE__);
                same207(
                    seed,
                    [&](R5900Context &, PS2Runtime &) {
                        const uint32_t object =
                            Game_CreateEffectObject_C03120(gptr<void>(kParent), 0xabcdef01u, gptr<void>(kSource)).addr;
                        GA2T_CHECK(object != 0u && get32(kParent + kTicks) == k.left);
                        GA2T_CHECK(get32(object + 0xb4u) == (k.current == 9u ? 0x00a78000u : 0u));
                        GA2T_CHECK(get32(object + 0x6cu) == 0xabcdef01u && get32(object + 0x104u) == 0x10204080u);
                        return uint64_t{object};
                    },
                    [&](R5900Context &, PS2Runtime &) {
                        const uint32_t object = sprite207(0x87u, kUpdate20, kRelease20);
                        addRecord207(object);
                        const uint32_t record = get32(object + 0x60u);
                        words207(record + 0x10u, {1u, 0u, 1u});
                        words207(record + 0x20u, {kDraw20, object});
                        clone207(object + 0x64u, kDesc);
                        std::memcpy(mem(object + 0x80u), mem(kModel + 0x30u), 16u);
                        put32(object + 0x6cu, 0xabcdef01u);
                        put32(object + 0xb0u, 0x33u);
                        put32(kParent + kFlagB, 1u);
                        put32(kParent + kFlagA, 0u);
                        put32(object + 0x68u, kParent);
                        put32(object + 0x70u, kSource);
                        words207(object + 0xa0u, {0u, 0u, 0u, 0u});
                        put32(object + 0xb4u, k.current == 9u ? 0x00a78000u : 0u);
                        put32(kParent + kTicks, k.left);
                        const uint32_t sprite =
                            Game_NewIndexedCloneSprite_C02404(0x4f, sx207(kModel), 1u, 0u, 0.0f, 0.0f, 0.0f).addr;
                        put32(object + 0x100u, get32(sprite + 0x30u));
                        put32(object + 0x108u, 0u);
                        put32(object + 0x10cu, 1u);
                        put32(object + 0x104u, 0x10204080u);
                        return uint64_t{object};
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C01759
        void cameraCases207()
        {
            const uint32_t names[6]{kData_Str_MapViewCamera_t207,    kData_Str_RearViewCamera_t207,
                                    kData_Str_CockpitViewCamera_t207, kData_Str_CameraViewCamera_t207,
                                    kData_Str_DemoViewCamera_t207,    kData_Str_HyperWeaponCamera_t207};
            const char *const sections[6]{"MAPVIEW_CAMERA",    "REARVIEW_CAMERA", "COCKPITVIEW_CAMERA",
                                          "CAMERAVIEW_CAMERA", "DEMOVIEW_CAMERA", "HYPERWEAPON_CAMERA"};
            constexpr uint32_t kList = 0x00a80000u;
            const Seed207 seed = [&](World &) {
                seedScene207();
                put32(kData_Word_ObjSerial_t195, 0x100u);
                put32(kHolder + 0xcu, kList);
                std::memset(mem(kList), 0, 0x40u);
                t44idx::setupLibc();
                strtodenv::seedDivisionTables();
                t44idx::buildTable({
                    {sections[0], {{"FOVV", "90"}, {"NEARZ", "2.5"}, {"FARZ", "500.0"}}},
                    {sections[1], {{"FOVV", "-30"}}},
                    {sections[2], {{"NEARZ", "0.25"}}},
                    {sections[3], {{"FARZ", "12.0"}}},
                    {sections[4], {{"FOVV", "180"}, {"NEARZ", "3.0"}, {"FARZ", "4.0"}}},
                    {sections[5], {{"FOVV", "1"}}},
                });
                for (uint32_t i = 0; i < 6u; ++i)
                    std::strcpy(reinterpret_cast<char *>(mem(names[i])), sections[i]);
                std::strcpy(reinterpret_cast<char *>(mem(kData_Str_Fovv_t207)), "FOVV");
                std::strcpy(reinterpret_cast<char *>(mem(kData_Str_Nearz_t207)), "NEARZ");
                std::strcpy(reinterpret_cast<char *>(mem(kData_Str_Farz_t207)), "FARZ");
            };
            same207(
                seed,
                [&](R5900Context &, PS2Runtime &) {
                    const uint32_t object = Game_CreateBattleCameras_C01759(
                                                gptr<::ga2::types::CIdxRead>(t44idx::kReader))
                                                .addr;
                    for (uint32_t i = 0; i < 6u; ++i)
                        GA2T_CHECK(get32(kList + 4u * i) != 0u);
                    return uint64_t{object};
                },
                [&](R5900Context &, PS2Runtime &) {
                    const uint32_t object = sprite207(0x86u, kUpdate59, kRelease59);
                    const gptr<::ga2::types::CIdxRead> reader(t44idx::kReader);
                    using Construct = void (*)(gptr<void>, float, float, float);
                    const uint32_t sizes[6]{0x190u, 0x170u, 0x160u, 0x1d0u, 0x1b0u, 0x1c0u};
                    const Construct construct[6]{
                        [](gptr<void> s, float a, float b, float c) { Game_ConstructMapViewCamera_C02583(s, a, b, c); },
                        [](gptr<void> s, float a, float b, float c) { Game_ConstructRearViewCamera_C02637(s, a, b, c); },
                        [](gptr<void> s, float a, float b, float c) { Game_ConstructCockpitViewCamera_C02668(s, a, b, c); },
                        [](gptr<void> s, float a, float b, float c) { Game_ConstructCameraViewCamera_C02712(s, a, b, c); },
                        [](gptr<void> s, float a, float b, float c) { Game_ConstructDemoViewCamera_C02943(s, a, b, c); },
                        [](gptr<void> s, float a, float b, float c) { Game_ConstructHyperWeaponCamera_C02750(s, a, b, c); },
                    };
                    for (uint32_t i = 0; i < 6u; ++i)
                    {
                        (void)CIdxRead_OpenSection(reader, gptr<const char>(names[i]));
                        const uint32_t made = C00059(sizes[i]).addr;
                        const int32_t degrees =
                            CIdxRead_GetIntFromKey(reader, gptr<const char>(kData_Str_Fovv_t207), 0x2d);
                        const float nearPlane =
                            CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(kData_Str_Nearz_t207), 1.0f);
                        const float farPlane =
                            CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(kData_Str_Farz_t207), 100000.0f);
                        const float angle =
                            ::ga2::fdivS(static_cast<float>(degrees) * floatFromBits207(0x40490fdau), 180.0f);
                        construct[i](gptr<void>(made), angle, nearPlane, farPlane);
                        Common_ReplaceSlotObject_C00464(gptr<void>(kList), static_cast<int32_t>(i), gptr<void>(made));
                    }
                    return uint64_t{object};
                },
                __LINE__);
        }
#endif
    }

    int runW207Obj()
    {
        const int before = counters().failures;
        shotCases207();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        listCases207();
        plainCases207();
        effectCases207();
        cameraCases207();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW207Obj);
}
GA2_END_DISC_NS
