// t210 tests of the small game functions (C06773, C06978, C02039, C04118, C02962, C02263, C03922, C06738, C02300,
// C02308, C02764). Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t40.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kSelf210 = 0x00600000u, kGame210 = 0x00610000u, kModel210 = 0x00620000u,
                           kArr210 = 0x00621000u, kEntry210 = 0x00621100u, kTable210 = 0x00621200u,
                           kMatrix210 = 0x00622000u, kSprite210 = 0x00630000u, kTex210 = 0x00631000u,
                           kTarget210 = 0x00640000u, kNode210 = 0x00650000u, kNext210 = 0x00650100u,
                           kPrev210 = 0x00650200u, kBlock210 = 0x00660000u, kPoolNodes210 = 0x00680000u,
                           kRef210 = 0x00690000u, kHeap210 = 0x00900000u;

        // the handle tables of the object base
        void seedHandles210()
        {
            constexpr uint32_t kPool = 0x00700000u, kSlots = 0x00702000u, kTags = 0x00702100u, kFree = 0x00702200u;
            const uint32_t words[][2] = {{kPool + 4u, kSlots},      {kPool + 8u, kSlots + 0x10u}, {kPool + 0x14u, kTags},
                                         {kPool + 0x18u, kTags + 0x10u}, {kPool + 0x20u, kFree},  {kPool + 0x24u, kFree},
                                         {kPool + 0x28u, kFree + 0x10u}, {kPool + 0x2cu, kFree + 0x20u}};
            for (const auto &w : words)
                put32(w[0], w[1]);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
        }

        // a model whose motion entry names no object: the motion update returns at once
        void seedIdleModel210(uint32_t model)
        {
            put32(model + 0x24u, kTable210);
            put32(model + 0x44u, kArr210);
            put32(model + 0x50u, 0u);
            put32(kArr210, kEntry210);
            put32(kEntry210, 0u);
            put32(kTable210, 0u);
        }

        // a linked node of type 3: releasing it unlinks it and gives it back to the node pool (C00549), which keeps the free
        // count at +0xc and the free list head at +0x10 and links a freed block to the previous head by its first word
        void seedCgPool210(uint32_t first, uint32_t stride, uint32_t blocks)
        {
            const uint32_t pool = kData_Pool_CgNodes_t173;
            put32(pool, first);
            put32(pool + 4u, stride);
            put32(pool + 8u, blocks);
            put32(pool + 0xcu, 0u);
            put32(pool + 0x10u, 0u);
        }
        void seedCgNode210(uint32_t node, uint32_t next, uint32_t previous)
        {
            put32(node, next);
            put32(node + 4u, previous);
            put32(node + 8u, 3u);
            put32(previous, node);
            put32(next + 4u, node);
        }
        bool unlinked210(uint32_t node, uint32_t next, uint32_t previous, uint32_t olderFree)
        {
            return get32(previous) == next && get32(next + 4u) == previous && get32(node) == olderFree &&
                   get32(node + 4u) == 0u;
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void saveLoadCases210(Env &env)
        {
            clearState();
            fresh(env);
            put32(kData_Word_SaveLoadScene_t210, 0u);
            put32(kData_Word_SaveLoadList_t210, 0u);
            const std::vector<uint8_t> before(mem(0x00100000u), mem(0x00900000u));
            Game_ReleaseSaveLoadGlobals_C06773();
            GA2T_CHECK(std::memcmp(before.data(), mem(0x00100000u), before.size()) == 0);

            for (const uint32_t which : {1u, 2u, 3u})
            {
                uint32_t scene = 0u, list = 0u;
                const auto seed = [&] {
                    seedHeap(kData_Heap_Default, kHeap210, 0x20000u);
                    scene = (which & 1u) != 0u ? C00059(0x2000u).addr : 0u;
                    list = (which & 2u) != 0u ? C00059(0x20u).addr : 0u;
                    if (scene != 0u)
                        std::memset(mem(scene), 0, 0x2000u);
                    if (list != 0u)
                    {
                        put32(list, list);
                        put32(list + 4u, list);
                    }
                    put32(kData_Word_SaveLoadScene_t210, scene);
                    put32(kData_Word_SaveLoadList_t210, list);
                };
                same(env, seed, [] { Game_ReleaseSaveLoadGlobals_C06773(); },
                     [&] {
                         if (scene != 0u)
                         {
                             Game_ReleaseSaveLoadScene_C01343(gptr<void>(scene));
                             (void)C00060(gptr<void>(scene));
                             put32(kData_Word_SaveLoadScene_t210, 0u);
                         }
                         if (list != 0u)
                         {
                             Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
                             put32(kData_Word_SaveLoadList_t210, 0u);
                         }
                     },
                     __LINE__);
            }
        }
#endif

        void copyMatrixCases210(Env &env)
        {
            for (const float dt : {0.0f, 0.25f})
            {
                clearState();
                fresh(env);
                seedIdleModel210(kModel210);
                put32(kSelf210 + 0x58u, kModel210);
                for (uint32_t i = 0; i < 16u; ++i)
                    put32(kSelf210 + 0x70u + 4u * i, 0x40000000u + i);
                put32(kModel210 + 0xd0u, 0x55u);
                Game_CopyMatrixAndUpdateModel_C02039(gptr<void>(kSelf210), dt);
                for (uint32_t i = 0; i < 16u; ++i)
                    GA2T_CHECK(get32(kModel210 + 0x90u + 4u * i) == 0x40000000u + i);
                GA2T_CHECK(get32(kModel210 + 0x8cu) == 0u && get32(kModel210 + 0xd0u) == 0x55u);
            }
        }

        void rmbCharaCases210(Env &env)
        {
            const auto seed = [] {
                seedHandles210();
                std::memset(mem(kSelf210), 0xc3, 0x200u);
            };
            same(env, seed, [] { Game_ConstructRmbChara_C04118(gptr<void>(kSelf210), 0x87654321u); },
                 [] {
                     Game_ConstructRamblingObj_C03857(gptr<void>(kSelf210), 0x28u);
                     put32(kSelf210 + 0x24u, kData_Vtbl_RmbChara24_t210);
                     put32(kSelf210 + 0x74u, 0x87654321u);
                     put32(kSelf210 + 0x8u, kData_Vtbl_RmbChara8_t210);
                     put32(kSelf210 + 0x84u, 0xffffffffu);
                     put32(kSelf210 + 0x2cu, kData_Vtbl_RmbChara2c_t210);
                     put32(kSelf210 + 0x70u, 0u);
                     put32(kSelf210 + 0x78u, 0u);
                     put32(kSelf210 + 0x7cu, 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
                     put32(kSelf210 + 0x80u, 0u);
#endif
                 },
                 __LINE__);
            GA2T_CHECK(get32(kSelf210 + 0x34u) == 0x28u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(get32(kSelf210 + 0x80u) == 0xc3c3c3c3u);
#endif
        }

        void queueAndNodeCases210(Env &env)
        {
            for (const uint64_t flags : {0ull, 2ull, 1ull, 3ull})
                for (const bool withNode : {false, true})
                {
                    clearState();
                    stubs().reset();
                    fresh(env);
                    seedHeap(kData_Heap_Default, kHeap210, 0x10000u);
                    const uint32_t self = C00059(0x10u).addr;
                    put32(self, withNode ? kNode210 : 0u);
                    put32(self + 4u, 0u);
                    put32(kData_Ptr_Game_t210, kGame210);
                    seedCgPool210(kNode210, 0x400u, 2u);
                    if (withNode)
                        seedCgNode210(kNode210, kNext210, kPrev210);
                    const uint32_t used = get32(kData_Heap_Default + 0x34u);
                    const uint64_t result = Game_ReleaseQueueAndNode_C02962(gptr<void>(self), flags);
                    if (withNode)
                        GA2T_CHECK(unlinked210(kNode210, kNext210, kPrev210, 0u));
                    if ((flags & 1u) == 0u)
                    {
                        GA2T_CHECK(result == 0u && get32(kData_Heap_Default + 0x34u) == used);
                        GA2T_CHECK(get32(self) == 0u);
                    }
                    else
                        GA2T_CHECK(get32(kData_Heap_Default + 0x34u) != used);
                }
        }

        void slgSlotCases210(Env &env)
        {
            constexpr uint32_t draws[]{0x00188930u, 0x00195f68u, 0x0018a3d0u, 0x0019b618u, 0x00196ac8u};
            constexpr uint32_t tasks[]{0x001885c0u, 0x00195ab0u, 0x0018a060u, 0x0019b160u, 0x00196610u};
            clearState();
            stubs().reset();
            fresh(env);
            seedHeap(kData_Heap_Default, kHeap210, 0x10000u);
            seedHandles210();
            put32(kData_Word_ObjSerial_t210, 0xffffffffu);
            const uint32_t object = Game_NewSlgSlotObject_C02263(0x12345678u).addr;
            GA2T_CHECK(object >= kHeap210 && object < kHeap210 + 0x10000u);
            GA2T_CHECK(get32(object + 0x34u) == 0x8au && get32(object + 0x4cu) == tasks[GA2_DISC]);
            GA2T_CHECK(get32(object + 0x24u) == kData_Vtbl_SlgObj24_t210);
            GA2T_CHECK(get32(object + 0x8u) == kData_Vtbl_SlgObj8_t210);
            GA2T_CHECK(get32(object + 0x2cu) == kData_Vtbl_SlgObj2c_t210);
            GA2T_CHECK(get32(kData_Word_ObjSerial_t210) == 0u);
            GA2T_CHECK(get32(object + 0x50u) == draws[GA2_DISC] && get32(object + 0x68u) == 0x12345678u);
            GA2T_CHECK(get32(object + 0x6cu) == 7u && get32(object + 0x64u) == 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            GA2T_CHECK(get32(object + 0x70u) == 0xffffffffu);
#else
            GA2T_CHECK(get32(object + 0x70u) == 0u);
#endif
        }

        void ramblingEntriesCases210(Env &env)
        {
            // no entry set: nothing happens; with clump entries set: each is updated, in order
            for (const uint32_t mask : {0u, 1u, 0xau, 0xfu})
            {
                const auto seed = [mask] {
                    std::memset(mem(kSelf210), 0, 0x80u);
                    for (uint32_t i = 0; i < 4u; ++i)
                    {
                        const uint32_t entry = kEntry210 + 0x40u * i, object = kModel210 + 0x100u * i;
                        put32(entry, 0x3f800000u + i);
                        put32(entry + 4u, 0x40000000u + i);
                        put32(entry + 8u, 0x40400000u + i);
                        put32(entry + 0x10u, object);
                        put32(object + 4u, kTarget210 + 0x1000u * i);
                        if ((mask >> i & 1u) != 0u)
                            put32(kSelf210 + 4u + 4u * i, entry);
                    }
                };
                same(env, seed, [] { Game_UpdateRamblingEntries_C03922(gptr<void>(kSelf210), 0.5f); },
                     [mask] {
                         for (uint32_t i = 0; i < 4u; ++i)
                             if ((mask >> i & 1u) != 0u)
                                 (void)Game_UpdateClumpAt_C03691(gptr<void>(kEntry210 + 0x40u * i));
                     },
                     __LINE__);
            }
        }

#if !GA2_DISC_IS(EIGOU_1)
        void omakeCases210(Env &env)
        {
            clearState();
            stubs().reset();
            fresh(env);
            seedHeap(kData_Heap_Default, kHeap210, 0x10000u);
            const uint32_t block = C00059(0x60u).addr;
            std::memset(mem(block), 0, 0x60u);
            put32(block + 0x44u, 0x00abc100u);
            put32(block + 0x48u, 0x00abc200u);
            const uint32_t pool = kData_Obj_NodePool_C00038;
            put32(pool + 8u, kPoolNodes210);
            put32(pool + 0xcu, 0u);
            put32(pool + 0x10u, 0u);
            put32(pool + 0x14u, 0u);
            for (uint32_t i = 0; i < 40u; ++i)
                put32(kPoolNodes210 + 0x20u * i + 0x10u, i == 39u ? 0u : kPoolNodes210 + 0x20u * (i + 1u));
            put32(kSelf210 + 0x108u, 0u);
            put32(kSelf210 + 0x10cu, block);
            put32(kSelf210 + 4u, kTarget210);
            seedCgPool210(kNode210, 0x400u, 2u);
            seedCgNode210(kNode210, kNext210, kPrev210);
            seedCgNode210(kNode210 + 0x400u, kNext210 + 0x400u, kPrev210 + 0x400u);
            put32(kSelf210 + 0x14u, kNode210);
            put32(kSelf210 + 0x98u, kNode210 + 0x400u);
            for (uint32_t i = 0; i < 22u; ++i)
                put32(kSelf210 + 0x9cu + 4u * i, i == 5u ? 0u : 0x00abd000u + 0x10u * i);
            Game_ReleaseOmakeHoldings_C06738(gptr<void>(kSelf210));
            // +0x14 is released first, then +0x98
            GA2T_CHECK(unlinked210(kNode210, kNext210, kPrev210, 0u));
            GA2T_CHECK(unlinked210(kNode210 + 0x400u, kNext210 + 0x400u, kPrev210 + 0x400u, kNode210));
            GA2T_CHECK(get32(kData_Pool_CgNodes_t173 + 0xcu) == 2u &&
                       get32(kData_Pool_CgNodes_t173 + 0x10u) == kNode210 + 0x400u);
            // the pool's used list, newest first: the 21 set entries of +0x9c, then the block's two
            uint32_t node = get32(pool + 0xcu);
            for (int i = 21; i >= 0; --i)
            {
                if (i == 5)
                    continue;
                GA2T_CHECK(node != 0u && get32(node + 8u) == 0x00abd000u + 0x10u * static_cast<uint32_t>(i));
                node = node != 0u ? get32(node + 0x10u) : 0u;
            }
            GA2T_CHECK(node != 0u && get32(node + 8u) == 0x00abc200u);
            node = node != 0u ? get32(node + 0x10u) : 0u;
            GA2T_CHECK(node != 0u && get32(node + 8u) == 0x00abc100u && get32(node + 0x10u) == 0u);
        }
#endif

        void modelStateCases210(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kState = 0x448u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kState = 0x4f0u;
#else
            constexpr uint32_t kState = 0x450u;
#endif
            for (const uint32_t state : {0u, 1u, 7u, 0x80000000u})
            {
                clearState();
                fresh(env);
                seedIdleModel210(kModel210);
                put32(kData_Ptr_Game_t210, kGame210);
                put32(kGame210 + kState, state);
                put32(kSelf210 + 0x60u, kModel210);
                put32(kModel210 + 0xd0u, 0x55u);
                Game_SetModelStateAndUpdate_C02300(gptr<void>(kSelf210), 0.25f);
                GA2T_CHECK(get32(kModel210 + 0xd0u) == (state != 0u ? 1u : 0u));
            }
        }

        void seedSprite210()
        {
            seedTexture(kTex210, 64u, 64u);
            std::memset(mem(kSprite210), 0, 0x40u);
            put32(kSprite210 + 0xcu, kTex210);
            put32(kSprite210 + 0x10u, 0x80808080u);
            putF(kSprite210 + 0x14u, 10.0f);
            putF(kSprite210 + 0x18u, 20.0f);
            putF(kSprite210 + 0x1cu, 74.0f);
            putF(kSprite210 + 0x20u, 84.0f);
            putF(kSprite210 + 0x38u, 1.0f);
            putF(kSprite210 + 0x3cu, 1.0f);
        }
        void clearPacket210()
        {
            std::memset(mem(kPacket), 0, 0x200u);
            openPacket();
        }
        bool drawn210()
        {
            for (uint32_t i = 0; i < 0x200u; i += 4u)
                if (get32(kPacket + i) != 0u)
                    return true;
            return false;
        }

        void conditionCases210(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kA = 0x998u, kB = 0x990u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kA = 0xb78u, kB = 0xb70u;
#else
            constexpr uint32_t kA = 0xa78u, kB = 0xa70u;
#endif
            constexpr bool eigou = GA2_DISC == 3 || GA2_DISC == 4;
            clearState();
            fresh(env);
            seedSprite210();
            const uint32_t record = kSelf210 + 0x60u;
            const auto run = [&](uint32_t kind) {
                clearPacket210();
                Game_DrawSpriteOnCondition_C02308(1u, 2u, kind, gptr<void>(kSprite210), gptr<void>(kSelf210));
                return drawn210();
            };
            put32(record + 0x2cu, 5u);
            put32(record + 0x40u, kTarget210);
            put32(record + 0x3cu, 0u);
            GA2T_CHECK(run(8u)); // the detector works
            put32(record + 0x2cu, 4u);
            GA2T_CHECK(!run(8u));
            put32(record + 0x2cu, 5u);
            put32(record + 0x40u, 0u);
            GA2T_CHECK(!run(8u));
            put32(record + 0x40u, kTarget210);
            const int32_t counters[]{-1, 0, 1, 0x5e, 0x5f};
            const uint32_t kinds[]{0u, 7u, 8u, 9u, 10u, 32u, 33u, 34u, 35u, 36u, 37u, 38u, 39u, 40u, 41u, 0xffffffffu};
            for (const uint32_t kind : kinds)
                for (uint32_t state = 0; state < 5u; ++state)
                    for (const int32_t a : counters)
                        for (const int32_t b : counters)
                            for (const uint32_t special : {0u, 3u})
                            {
                                put32(record + 0x3cu, state);
                                put32(kTarget210 + kA, static_cast<uint32_t>(a));
                                put32(kTarget210 + kB, static_cast<uint32_t>(b));
                                put32(kTarget210 + 0x170u, special);
                                const bool skips = eigou && special == 3u;
                                bool want = false;
                                if (kind == 8u || kind == 9u)
                                    want = state == 0u;
                                if (kind == 33u || kind == 37u)
                                    want = state == 1u;
                                if (kind == 34u || kind == 38u)
                                    want = state == 2u;
                                if (kind == 35u)
                                    want = state == 3u && a > 0;
                                if (kind == 36u)
                                    want = state == 4u && (skips || b > 0);
                                if (kind == 39u)
                                    want = state == 3u && a < 0x5f;
                                if (kind == 40u)
                                    want = state == 4u && (skips || b < 0x5f);
                                GA2T_CHECK(run(kind) == want);
                            }
        }

        void timeDigitCases210(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kBlocked = 0x600u, kShown = 0x5fcu, kStart = 0x604u, kEnd = 0x608u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kBlocked = 0xb98u, kShown = 0xb94u, kStart = 0xb9cu, kEnd = 0xba0u;
#else
            constexpr uint32_t kBlocked = 0xa8cu, kShown = 0xa88u, kStart = 0xa90u, kEnd = 0xa94u;
#endif
            clearState();
            fresh(env);
            seedSprite210();
            put32(kData_Ptr_Game_t210, kGame210);
            const auto texture = [](uint32_t digit) { return kTex210 + 0x1000u + 0x100u * digit; };
            for (uint32_t i = 0; i < 10u; ++i)
                put32(kSelf210 + 0x84u + 4u * i, texture(i));
            const auto run = [&](uint32_t kind) {
                std::memset(mem(kRef210), 0, 0x40u);
                clearPacket210();
                Game_DrawRemainingTimeDigit_C02764(1u, kRef210, kind, gptr<void>(kSprite210), gptr<void>(kSelf210));
            };
            put32(kGame210 + kShown, 1u);
            // 754.375 seconds left: 12 minutes, 34 seconds, .375
            struct Case
            {
                float start, end;
                uint32_t digits[6];
            };
            const Case cases[]{{0.625f, 755.0f, {1u, 2u, 3u, 4u, 3u, 7u}},
                               {10.0f, 5.0f, {0u, 0u, 0u, 0u, 0u, 0u}},
                               {0.0f, 5999.5f, {9u, 9u, 5u, 9u, 5u, 0u}}};
            for (const Case &c : cases)
            {
                putF(kGame210 + kStart, c.start);
                putF(kGame210 + kEnd, c.end);
                for (uint32_t kind = 2u; kind < 8u; ++kind)
                {
                    run(kind);
                    GA2T_CHECK(get32(kRef210 + 0x28u) == texture(c.digits[kind - 2u]));
                    GA2T_CHECK(drawn210());
                }
                for (const uint32_t kind : {0u, 1u, 8u, 0xffffffffu})
                {
                    run(kind);
                    GA2T_CHECK(get32(kRef210 + 0x28u) == 0u && drawn210());
                }
            }
            put32(kGame210 + kBlocked, 1u);
            run(2u);
            GA2T_CHECK(get32(kRef210 + 0x28u) == 0u && !drawn210());
            put32(kGame210 + kBlocked, 0u);
            put32(kGame210 + kShown, 0u);
            run(2u);
            GA2T_CHECK(get32(kRef210 + 0x28u) == 0u && !drawn210());
            put32(kGame210 + kShown, 1u);
            // the word C01715 tests (bit 2), at +0x700 (zettai, mugen-2), +0xd90 (eigou-1), +0xba4 (mugen-1, eigou-2)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t kMasked = 0x700u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMasked = 0xd90u;
#else
            constexpr uint32_t kMasked = 0xba4u;
#endif
            put32(kGame210 + kMasked, 4u);
            run(2u);
            GA2T_CHECK(get32(kRef210 + 0x28u) == 0u && !drawn210());
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void modelByIndexCases210(Env &env)
        {
            // the descriptor is read from the game object's table by the number; the creation itself is C06975's
            constexpr uint32_t kSystem = 0x00710000u, kList = 0x00711000u, kSentinel = 0x00711100u, kOwner = 0x00720000u,
                               kDesc = 0x00800000u, kObjects = 0x00810000u, kAtoms = 0x00820000u;
            for (const int32_t index : {0, 3})
            {
                const auto seed = [index] {
                    seedHeap(kData_Heap_Default, kHeap210, 0x10000u);
                    seedHandles210();
                    put32(kData_Ptr_ModelSystem_t197, kSystem);
                    put32(kSystem + 4u, kList);
                    put32(kList + 0x2cu, kSentinel);
                    put32(kSentinel, kSentinel);
                    put32(kSentinel + 4u, kSentinel);
                    put32(kData_Ptr_ModelOwner_t197, kOwner);
                    put32(kData_Ptr_Game_t210, kGame210);
                    put32(kGame210 + 0x5b4u, kTable210);
                    put32(kTable210 + 4u * static_cast<uint32_t>(index), kDesc);
                    AxlFixedMemPool_Init(gptr<void>(kOwner + 0x5c0u), kObjects, 0x800u, 0x400u);
                    AxlFixedMemPool_Init(gptr<void>(kOwner + 0x5d8u), kAtoms, 0x2000u, 0x800u);
                    put32(kDesc + 0xcu, kDesc + 0x100u);
                    put32(kDesc + 0x1cu, kDesc + 0x200u);
                    for (uint32_t i = 0; i < 16u; ++i)
                        put32(kMatrix210 + 4u * i, 0x40000000u + i);
                };
                same(env, seed,
                     [index] {
                         (void)Common_CreateModelObjectByIndex_C06978(index, gptr<void>(kMatrix210), 5u, 0.5f);
                     },
                     [] { (void)Common_CreateModelObjectAt_C06975(gptr<void>(kDesc), gptr<void>(kMatrix210), 5u, 0.5f); },
                     __LINE__);
            }
        }
#endif
    }

    int runW210Game()
    {
        const int before = ::ga2test::counters().failures;
        const EnvGuard guard;
        installArena();
        Env env;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        saveLoadCases210(env);
        modelByIndexCases210(env);
#endif
        copyMatrixCases210(env);
        rmbCharaCases210(env);
        queueAndNodeCases210(env);
        slgSlotCases210(env);
        ramblingEntriesCases210(env);
#if !GA2_DISC_IS(EIGOU_1)
        omakeCases210(env);
#endif
        modelStateCases210(env);
        conditionCases210(env);
        timeDigitCases210(env);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW210Game);
}
GA2_END_DISC_NS
