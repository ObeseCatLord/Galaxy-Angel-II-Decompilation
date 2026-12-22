// t209: the list tasks (C02607, C02616), the model task update (C02495) and the panel reset (C02678, C02679). The model
// runs the listing's callees and stores from the same state.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t112.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t209_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t209test;

    namespace
    {
        constexpr uint32_t kEntries = 0x00a00000u, kBlock = 0x00a10000u, kAllocator = 0x00a20000u,
                           kRenderer = 0x00a40000u, kRing = 0x00a50000u, kChunk = 0x00dc0000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes = 0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes = 0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes = 0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes = 0x304e58u;
#else
        constexpr uint32_t kModes = 0x2f7cd8u;
#endif
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kManagerAt = 0x458u;
#elif GA2_FAMILY_IS(B)
        constexpr uint32_t kManagerAt = 0x460u;
#else
        constexpr uint32_t kManagerAt = 0x500u;
#endif

        // ---------------------------------------------------------------- C02607, C02616
        // What the display list creation asks of its callees (as in the t200 test of C00548), with an empty ring as manager.
        void seedList(uint32_t table)
        {
            seedBase();
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
            put32(kRenderer + 0x3cu, stubAddress(2));
            put32(kRenderer + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes + 4u * i, i == 2u ? 0x12u : 2u + i);
            }
            AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197), kEntries, 0x400u, 0x200u);
            std::memset(mem(kBlock), 0x5a, 0x1000u);
            put32(kData_Ptr_DisplayListAlloc_t197, kAllocator);
            put32(kAllocator, 0x1234abcdu);
            put32(kAllocator + 4u, stubAddress(0));
            put32(kData_Word_DisplayListTag_t197, 0x44332211u);
            stubs().results[0] = {kBlock};
            stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
            put32(kRing, kRing);
            put32(kRing + 4u, kRing);
            put32(kOwner + kManagerAt, kRing);
            for (uint32_t i = 0; i < 7u; ++i)
            {
                putF(table + 8u * i, 10.5f * static_cast<float>(i + 1u));
                putF(table + 8u * i + 4u, -3.25f * static_cast<float>(i + 2u));
            }
        }

        void listModel(uint32_t handler, uint32_t update, uint32_t table, const uint32_t *value, uint32_t &want)
        {
            ::ga2::GuestFrame frame(0x90u);
            const uint32_t object = C00059(0x160u).addr;
            (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x95u, handler, 0u);
            vtables(object, update);
            if (value)
                put32(object + 0x80u, *value);
            put32(object + 0x64u, 1u);
            for (uint32_t i = 0; i < 7u; ++i)
            {
                put32(frame.addr() + 12u * i, get32(table + 8u * i));
                put32(frame.addr() + 12u * i + 4u, get32(table + 8u * i + 4u));
                put32(frame.addr() + 12u * i + 8u, i == 0u || i == 1u ? 0x00806040u : 0x80806040u);
            }
            const uint32_t list = Common_InsertSortedDisplayList_C00548(gptr<void>(kRing), 5, 7,
                                                                        gptr<const void>(frame.addr()), 0x17a3u)
                                      .addr;
            put32(object + 0x60u, list);
            (void)Cg_SetVisible(gptr<void>(kRing), gptr<void>(list), 1);
            (void)Cg_SetPosition(320.0f, 240.0f, gptr<void>(kRing), gptr<void>(list));
            want = object;
        }

        void listCases(Env &env)
        {
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t ha = 0x1a3a98u, ua = 0x1a4200u, hb = 0x1a4468u, ub = 0x1a4890u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t ha = 0x1b1560u, ua = 0x1b1b08u, hb = 0x1b1df0u, ub = 0x1b2150u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t ha = 0x1a5538u, ua = 0x1a5ca0u, hb = 0x1a5f08u, ub = 0x1a6330u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t ha = 0x1b7028u, ua = 0x1b75d0u, hb = 0x1b78b8u, ub = 0x1b7cc8u;
#else
            constexpr uint32_t ha = 0x1b20f8u, ua = 0x1b26a0u, hb = 0x1b2988u, ub = 0x1b2ce8u;
#endif
            for (const bool guest : {false, true})
            {
                uint32_t got = 0u, want = 1u;
                same(env, [] { seedList(kData_Tbl_SpritePointsA_t209); },
                     [&] {
                         got = static_cast<uint32_t>(invoke<&Game_CreateListTask_C02607>(env, guest,
                                                                                        kAddr_Game_CreateListTask_C02607));
                     },
                     [&] { listModel(ha, ua, kData_Tbl_SpritePointsA_t209, nullptr, want); }, __LINE__);
                GA2T_CHECK(got == want && inHeap(want));
                GA2T_CHECK(get32(want + 0x60u) >= kEntries && get32(want + 0x60u) < kEntries + 0x400u);
                GA2T_CHECK(get32(kRing) != kRing);
                for (const uint32_t value : {0u, 0x89abcdefu})
                {
                    same(env, [] { seedList(kData_Tbl_SpritePointsB_t209); },
                         [&] {
                             got = static_cast<uint32_t>(invoke<&Game_CreateListTask_C02616>(
                                 env, guest, kAddr_Game_CreateListTask_C02616, value));
                         },
                         [&] { listModel(hb, ub, kData_Tbl_SpritePointsB_t209, &value, want); }, __LINE__);
                    GA2T_CHECK(got == want && inHeap(want));
                    GA2T_CHECK(get32(want + 0x80u) == value && get32(want + 0x64u) == 1u);
                }
            }
        }

        // ---------------------------------------------------------------- C02495
        constexpr uint32_t kTask = 0x00650000u, kModel = 0x00651000u, kInfo = 0x00652000u, kNodes = 0x00653000u,
                           kData = 0x00654000u, kFollowed = 0x00655000u, kFree = 0x00660000u;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t kPlace = 0x180u;
#else
        constexpr uint32_t kPlace = 0x190u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFreeHead = 0x814u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFreeHead = 0xeb8u;
#else
        constexpr uint32_t kFreeHead = 0xcccu;
#endif

        void seedUpdate(uint32_t shown, float time, uint32_t infoWord, bool tables)
        {
            seedBase();
            if (!tables)
                put32(kData_Ptr_HandleTables_t105, 0u);
            put32(kTask + 0x64u, kModel);
            put32(kTask + 0x68u, kFollowed);
            putF(kTask + 0x6cu, 2.5f);
            putF(kTask + 0x70u, time);
            put32(kTask + 0x74u, shown);
            for (uint32_t i = 0; i < 16u; ++i)
                put32(kModel + 0x10u + 4u * i, 0x41000000u + i);
            put32(kModel + 4u, kInfo);
            put32(kModel + 8u, kNodes);
            put32(kInfo, infoWord);
            putF(kInfo + 4u, 1.0f);
            put32(kInfo + 0x1cu, kData);
            put32(kData + 4u, 0u);
            put32(kData + 0x14u, 2u);
            putHalf(kData + 0x20u, 600u);
            putF(kFollowed + 0x180u, 11.0f);
            putF(kFollowed + 0x184u, 12.0f);
            putF(kFollowed + 0x188u, 13.0f);
            putF(kFollowed + 0x190u, 21.0f);
            putF(kFollowed + 0x194u, 22.0f);
            putF(kFollowed + 0x198u, 23.0f);
            // the sprite's object manager, slot 2 with one node
            put32(kData_Table_ModelSlots_t195 + 32u * 2u + 0xcu, 1u);
            put32(kData_Ptr_ObjMgr_t195, kOwner);
            put32(kOwner + kFreeHead, kFree);
            put32(kFree + 0x74u, kFree + 0x100u);
        }

        void updateModel(float dt)
        {
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kModel + 0x10u + 4u * i, i % 5u == 0u ? 1.0f : 0.0f);
            for (const uint32_t o : {0x10u, 0x24u, 0x38u})
                putF(kModel + o, 2.5f);
            std::memcpy(mem(kModel + 0x40u), mem(kFollowed + kPlace), 12u);
            EffectModelAnimUpdate(gptr<void>(kModel), dt);
            Common_UpdateObjectFrames(gptr<void>(kModel));
            float time = getF(kTask + 0x70u);
            if (get32(kTask + 0x74u) == 0u && time >= 2.0f)
            {
                (void)Game_NewSlotSprite_C02970(2u, kFollowed, getF(kFollowed + kPlace), getF(kFollowed + kPlace + 4u),
                                                getF(kFollowed + kPlace + 8u));
                put32(kTask + 0x74u, 1u);
                time = getF(kTask + 0x70u);
            }
            putF(kTask + 0x70u, time + dt);
            if (Axl_GetBit0OfWord0(gptr<void>(kInfo)) == 0u)
                Common_QueueTreeOfWord30_C00090(gptr<void>(kTask));
        }

        void updateCases(Env &env)
        {
            static_assert(kData_Ptr_ObjMgr_t195 == kData_Ptr_Owner_t209);
            static_assert(kData_Ptr_HandleTables_t105 == kData_Word_C00090_HandleTable_t131);
            const float dt = 0.25f;
            struct Case
            {
                uint32_t shown;
                float time;
                bool fires;
            };
            const Case cases[] = {{0u, 1.75f, false},
                                  {0u, 2.0f, true},
                                  {0u, 2.5f, true},
                                  {1u, 2.5f, false},
                                  {0x100u, 2.5f, false},
                                  {0u, floatOf(0x7fc00000u), false}};
            for (const Case &c : cases)
                for (const uint32_t info : {1u, 2u})
                {
                    const bool queues = info == 2u;
                    // without handle tables the queueing has to build them: that shows the tail call
                    const bool tables = c.fires;
                    for (const bool guest : {false, true})
                    {
                        same(env, [&] { seedUpdate(c.shown, c.time, info, tables); },
                             [&] {
                                 invoke<&Game_UpdateModelTask_C02495>(env, guest, kAddr_Game_UpdateModelTask_C02495,
                                                                      gptr<void>(kTask), dt);
                                 if (guest)
                                     GA2T_CHECK(env.preserved());
                             },
                             [&] { updateModel(dt); }, __LINE__);
                        GA2T_CHECK(get32(kTask + 0x74u) == (c.fires ? 1u : c.shown));
                        if (c.time == c.time)
                            GA2T_CHECK(getF(kTask + 0x70u) == c.time + dt);
                        GA2T_CHECK(getF(kModel + 0x10u) == 2.5f && getF(kModel + 0x14u) == 0.0f &&
                                   getF(kModel + 0x4cu) == 1.0f);
                        GA2T_CHECK(getF(kModel + 0x40u) == (kPlace == 0x180u ? 11.0f : 21.0f));
                        GA2T_CHECK((get32(kOwner + kFreeHead) != kFree) == c.fires);
                        if (!tables)
                            GA2T_CHECK((get32(kData_Ptr_HandleTables_t105) != 0u) == queues);
                    }
                }
        }

        // ---------------------------------------------------------------- C02678, C02679
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlagAt = 0xb90u;
#else
        constexpr uint32_t kFlagAt = 0xa84u;
#endif
        constexpr uint32_t kPanels = 0x00660000u, kSets = 0x00661000u, kArrays = 0x00662000u, kCg = 0x00663000u,
                           kDescs = 0x00668000u, kBank = 0x00670000u, kReleased = 0x00672000u, kVtable = 0x00674000u;
        constexpr uint32_t kKeyA = 0x0205u, kKeyB = 0x0406u, kNone = 0x7777u;

        uint32_t setAt(uint32_t i)
        {
            const uint32_t own[] = {kPanels + 0x60u, kPanels + 0x84u, kPanels + 0xacu, kPanels + 0xd8u};
            return i < 4u ? own[i] : kSets + 0x40u * (i - 4u);
        }

        void seedPanels(uint32_t flag, uint32_t slotA, uint32_t slotB)
        {
            seedBase();
            const uint32_t links[] = {0x104u, 0x108u, 0xd0u, 0xd4u, 0xfcu, 0x100u};
            for (uint32_t i = 0; i < 6u; ++i)
                put32(kPanels + links[i], setAt(4u + i));
            for (uint32_t i = 0; i < 10u; ++i)
            {
                const uint32_t set = setAt(i), list = kArrays + 0x20u * i;
                put32(set + 4u, list);
                put32(set + 8u, list + 8u); // two entries
                put32(set + 0x10u, 1u);
                put32(set + 0x1cu, 0x0fu);
                for (uint32_t j = 0; j < 2u; ++j)
                {
                    const uint32_t object = kCg + 0x40u * (2u * i + j);
                    put32(list + 4u * j, object);
                    put32(object + 8u, 4u); // kind
                    put32(object + 0x10u, 0x20000007u);
                    put32(object + 0x28u, kDescs);
                    putF(object + 0x30u, 9.0f);
                }
            }
            putHalf(kDescs + 0xeu, 120u);
            putF(kPanels + 0xa8u, 5.0f);
            put32(kOwner + kFlagAt, flag);
            put32(kOwner + 0x460u, 0x00610000u);
            put32(kOwner + 0x500u, 0x00610000u);
            put32(kPanels + 0x130u, slotA);
            put32(kPanels + 0x134u, slotB);
            put32(kData_Word_BankSlotNone_t209, kNone);
            // the bank: two keyed slots whose objects are released through a stub
            put32(kData_Ptr_2badf0_t119, kBank);
            for (const uint32_t key : {kKeyA, kKeyB})
            {
                const uint32_t slot = key & 0x1ffu, node = kReleased + 0x300u * (slot - 5u);
                put32(kBank + 0x82cu + 4u * slot, key);
                put32(kBank + 0x2cu + 4u * slot, node);
                put32(node, kVtable - 0x18u);
                put32(node + 4u, node + 0x100u);
                put32(node + 8u, node + 0x200u);
            }
            put32(kVtable + 4u, stubAddress(0));
        }

        void panelModel(uint32_t flag)
        {
            for (const uint32_t i : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u})
                Game_SetCgListVisible(gptr<void>(setAt(i)), 0);
            if (flag != 0u)
            {
                put32(kPanels + 0xa8u, 0u);
                putF(kPanels + 0x110u, 288.0f);
                putF(kPanels + 0x114u, 208.0f);
                (void)Cg_SetTime(0.0f, gptr<void>(0x00610000u), gptr<void>(get32(kArrays + 0x20u + 4u)));
            }
            for (const uint32_t at : {kPanels + 0x130u, kPanels + 0x134u})
            {
                const uint32_t slot = get32(at);
                if (slot == kNone)
                    continue;
                (void)Common_ReleaseBankSlot_C01875(slot);
                put32(at, kNone);
            }
        }

        template <auto Fn>
        void panelCases(Env &env, uint32_t entry)
        {
            const uint32_t slots[][2] = {{kNone, kNone}, {kKeyA, kNone}, {kNone, kKeyB}, {kKeyA, kKeyB}};
            for (const uint32_t flag : {0u, 1u, 0x80000000u})
                for (const auto &pair : slots)
                {
                    const bool guest = (flag ^ pair[0]) & 1u;
                    size_t released = 9u, wanted = 8u;
                    same(env, [&] { seedPanels(flag, pair[0], pair[1]); },
                         [&] {
                             invoke<Fn>(env, guest, entry, gptr<void>(kPanels));
                             released = stubs().seen.size();
                         },
                         [&] {
                             panelModel(flag);
                             wanted = stubs().seen.size();
                         },
                         __LINE__);
                    const size_t count = (pair[0] != kNone) + (pair[1] != kNone);
                    GA2T_CHECK(released == count && wanted == count);
                    GA2T_CHECK(get32(kPanels + 0x130u) == kNone && get32(kPanels + 0x134u) == kNone);
                    for (uint32_t i = 0; i < 10u; ++i)
                        GA2T_CHECK(get32(setAt(i) + 0x1cu) == 0x0eu);
                    GA2T_CHECK(getF(kCg + 0x40u * 3u + 0x30u) == (flag != 0u ? 0.0f : 9.0f));
                    GA2T_CHECK(getF(kPanels + 0x110u) == (flag != 0u ? 288.0f : 0.0f));
                }
        }
#endif
    }

    int runW209Misc()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        listCases(env);
        updateCases(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        panelCases<&Game_ResetPanels_C02678>(env, kAddr_Game_ResetPanels_C02678);
        panelCases<&Game_ResetPanels_C02679>(env, kAddr_Game_ResetPanels_C02679);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW209Misc);
}
GA2_END_DISC_NS
