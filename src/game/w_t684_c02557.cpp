#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;

namespace
{
constexpr uint32_t kRootSlot[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kC02597Ra[5] = {0x001a0994u,0x001ae63cu,0x001a2434u,0x001b40bcu,0x001af1c4u};
constexpr uint32_t kLookupOffset[5] = {0x3f4u, 0x3fcu, 0x3f4u, 0x49cu, 0x3fcu};
constexpr uint32_t kText[5][15] = {
    {0x002e2f00u,0x002e2f08u,0x002e2f10u,0x002e2f30u,0x002e2f38u,0x002e2f58u,0x002e2f78u,0x002e2f98u,0x002e2fb8u,0x002e2fd8u,0x002e2ff0u,0x002e2f30u,0x002e3008u,0x002e2fd8u,0x002e2ff0u},
    {0x00300470u,0x00300478u,0x00300480u,0x003004a0u,0x003004a8u,0x003004c8u,0x003004e8u,0x00300508u,0x00300528u,0x00300548u,0x00300560u,0x003004a0u,0x00300578u,0x00300548u,0x00300560u},
    {0x002e4ba0u,0x002e4ba8u,0x002e4bb0u,0x002e4bd0u,0x002e4bd8u,0x002e4bf8u,0x002e4c18u,0x002e4c38u,0x002e4c58u,0x002e4c78u,0x002e4c90u,0x002e4bd0u,0x002e4ca8u,0x002e4c78u,0x002e4c90u},
    {0x0030ea10u,0x0030ea18u,0x0030ea20u,0x0030ea40u,0x0030ea48u,0x0030ea68u,0x0030ea88u,0x0030eaa8u,0x0030eac8u,0x0030eae8u,0x0030eb00u,0x0030ea40u,0x0030eb18u,0x0030eae8u,0x0030eb00u},
    {0x003018a0u,0x003018a8u,0x003018b0u,0x003018d0u,0x003018d8u,0x003018f8u,0x00301918u,0x00301938u,0x00301958u,0x00301978u,0x00301990u,0x003018d0u,0x003019a8u,0x00301978u,0x00301990u}
};
}

// orig zettai 0x1a0820, mugen-1 0x1ae4c8, mugen-2 0x1a22c0, eigou-1 0x1b3f48, eigou-2 0x1af050; cluster C02557
// Build the map view manager's configured tasks and bind available indexed list entries.
void CSLGMapViewManager_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<8;++i)w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,30);
    w114::save(frame,0x48,31);
    const uint32_t root = load<uint32_t>(kRootSlot[GA2_DISC]);
    const uint64_t pathRegister = w114::reg(5u);
    const auto lookup = gptr<CIdxRead>(Game_LoadIdxLookupByKey_C06323(gptr<void>(root + kLookupOffset[GA2_DISC]), pathRegister).addr);
    const auto reader = gptr<CIdxRead>(Game_LoadIdxForSection_C01739(gptr<void>(root), lookup, gptr<const char>(kText[GA2_DISC][0])).addr);

    if (CIdxRead_OpenSection(lookup, gptr<const char>(kText[GA2_DISC][1])) != 0)
    {
        const auto task = Game_NewTask88_C02575();
        store<uint32_t>(self.addr + 0x10u, task.addr);
        (void)Common_MoveHandleNodeToList_C00092(gptr<void>(root), load<uint32_t>(task.addr + 0x30u));
        const auto path = CIdxRead_GetStrPtrFromKey(lookup, gptr<const char>(kText[GA2_DISC][2]), gptr<const char>(0u));
        C02573(task, path);
    }

    (void)CIdxRead_OpenSection(reader, gptr<const char>(kText[GA2_DISC][3]));
    const auto mapPath = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kText[GA2_DISC][4]), gptr<const char>(0u));
    gptr<void> configured(0u);
    if (mapPath.addr != 0u)
    {
        configured = Game_NewTask95_C02596();
        (void)Common_MoveHandleNodeToList_C00092(gptr<void>(root), load<uint32_t>(configured.addr + 0x30u));
        const auto path0 = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kText[GA2_DISC][5]), gptr<const char>(0u));
        const auto path1 = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kText[GA2_DISC][6]), gptr<const char>(0u));
        const auto path2 = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kText[GA2_DISC][7]), gptr<const char>(0u));
        const auto path3 = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kText[GA2_DISC][8]), gptr<const char>(0u));
        const uint64_t callerRa = w114::reg(w114::kRa);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[8], path2.addr);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[9], path3.addr);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[w114::kRa], kC02597Ra[GA2_DISC]);
        C02597(configured, mapPath, path0, path1);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[w114::kRa], callerRa);
    }

    const auto listTask = Game_CreateListTask_C02607();
    store<uint32_t>(self.addr + 0x18u, listTask.addr);
    (void)Common_MoveHandleNodeToList_C00092(gptr<void>(root), load<uint32_t>(listTask.addr + 0x30u));
    const int32_t value0 = CIdxRead_GetIntFromKey(reader, gptr<const char>(kText[GA2_DISC][9]), 0);
    Game_SetWord_C02610(listTask, static_cast<uint32_t>(value0));
    const int32_t value1 = CIdxRead_GetIntFromKey(reader, gptr<const char>(kText[GA2_DISC][10]), 0);
    Game_SetWord_C02611(listTask, static_cast<uint32_t>(value1));

    const auto optionalPath = CIdxRead_GetStrPtrFromKey(reader, gptr<const char>(kText[GA2_DISC][12]), gptr<const char>(0u));
    if (optionalPath.addr != 0u)
    {
        const auto task = Game_NewTask94_C02589();
        store<uint32_t>(self.addr + 0x14u, task.addr);
        (void)Common_MoveHandleNodeToList_C00092(gptr<void>(root), load<uint32_t>(task.addr + 0x30u));
        C02590(task, optionalPath);
        Game_StoreWord90_C02593(task, configured.addr);
    }

#if GA2_DISC_IS(EIGOU_1)
    uint32_t index = 0u;
    do
    {
        const uint32_t tableWord = Game_GetTableWord174(gptr<void>(root), static_cast<int32_t>(index));
        if (tableWord == 0u)
        {
            const uint32_t found = Game_GetIndexedWord30C(gptr<void>(root), static_cast<int32_t>(index));
            if (found != 0u && load<uint32_t>(found + 0x174u) == 0u)
            {
                const auto task = Game_CreateListTask_C02616(index);
                store<uint32_t>(self.addr + 0x1cu, task.addr);
                (void)Common_MoveHandleNodeToList_C00092(gptr<void>(root), load<uint32_t>(task.addr + 0x30u));
                const int32_t v0 = CIdxRead_GetIntFromKey(reader, gptr<const char>(kText[GA2_DISC][13]), 0);
                Game_SetWord78(task, static_cast<uint32_t>(v0));
                const int32_t v1 = CIdxRead_GetIntFromKey(reader, gptr<const char>(kText[GA2_DISC][14]), 0);
                Game_SetWord7C(task, static_cast<uint32_t>(v1));
            }
        }
        ++index;
    } while (index < 100u);
#else
    for (int32_t index = 1; index <= 5; ++index)
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t tableWord = Game_GetTableWord178(gptr<void>(root), index);
#else
        const uint32_t tableWord = Game_GetTableWord174(gptr<void>(root), index);
#endif
        if (tableWord != 0u)
        {
            const auto task = Game_CreateListTask_C02616(static_cast<uint32_t>(index));
            store<uint32_t>(self.addr + 0x1cu, task.addr);
            (void)Common_MoveHandleNodeToList_C00092(gptr<void>(root), load<uint32_t>(task.addr + 0x30u));
            const int32_t v0 = CIdxRead_GetIntFromKey(reader, gptr<const char>(kText[GA2_DISC][13]), 0);
            Game_SetWord78(task, static_cast<uint32_t>(v0));
            const int32_t v1 = CIdxRead_GetIntFromKey(reader, gptr<const char>(kText[GA2_DISC][14]), 0);
            Game_SetWord7C(task, static_cast<uint32_t>(v1));
        }
    }
#endif
}
GA2_END_DISC_NS
