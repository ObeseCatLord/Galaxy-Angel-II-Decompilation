#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t bgm406[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t resources406[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t movie406[]={0x2d3d84,0x2f0384,0x2d5884,0x2fe484,0x2f1444};
constexpr uint32_t framework406[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t scene406[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t lists406[]={0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
constexpr uint32_t status406[]={0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t formats406[]={0x2e5828,0x302f28,0x2e74c8,0x311750,0x3043a8};

gptr<void> eventMovie406(uint32_t index)
{
    const auto table=t104::handleTable();
    const auto event=t104::eventMode();
    const uint32_t handle=Game_GetTableWord14(event,index);
    return gptr<void>(HandleTable_GetValue(table,handle));
}
#if GA2_DISC_IS(EIGOU_1)
gptr<void> interfaceMovie406(uint32_t index)
{
    const auto table=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t handle=Game_GetTableWord4OrDefault(manager,index);
    return gptr<void>(HandleTable_GetValue(table,handle));
}
#endif
gptr<void> movieManager406()
{
    const uint32_t slot=movie406[GA2_DISC];
    uint32_t manager=load<uint32_t>(slot);
    if (!manager) {
        manager=C00059(0xc).addr;
        Common_InitMovieManager(gptr<void>(manager));
        store<uint32_t>(slot,manager);
    }
    return gptr<void>(manager);
}
gptr<void> inputMovie406()
{
    const uint32_t slot=framework406[GA2_DISC];
    uint32_t framework=load<uint32_t>(slot);
    if (!framework) {
        framework=C00059(0xc8).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(slot,framework);
    }
    return Common_ElementAddr50(gptr<void>(framework),0);
}
uint32_t sceneMovie406()
{
    const uint32_t slot=scene406[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
}

// orig zettai 0x1ec548, mugen-1 0x2055b8, mugen-2 0x1edff0, eigou-1 0x211718, eigou-2 0x206220; cluster C03776
// Prepare, start, and poll an event movie.
uint32_t C03776(gptr<void> self,uint64_t unused,uint64_t poll,int64_t count,gptr<uint32_t> args)
{
    (void)unused;
    ::ga2::GuestFrame frame(0xc0);
    for (uint32_t i=0;i<6;++i) w114::save(frame,0x80+8*i,16+i);
    w114::save(frame,0xb0,31);
    if (count!=1) return 4;
    if (!poll) {
#if !GA2_DISC_IS(EIGOU_1)
        Game_StopAllSounds_C03552(eventMovie406(4));
#endif
        Game_ReleaseFinishedSlots16_C03489(eventMovie406(2));
        Game_ClearFloatsAndSetRaHandleNodePairs_C03733(self);
        const gptr<void> bgm(load<uint32_t>(bgm406[GA2_DISC]));
#if GA2_DISC_IS(ZETTAI)
        if (static_cast<int32_t>(Common_GetWord7864Or7840(bgm))>=0) Game_FadeOutBgm_C06709(bgm,0.5f);
#else
        if (static_cast<int32_t>(Common_SelectTailWord(bgm))>=0) Common_BgmMgrStop_C00705(bgm,0.5f);
#endif
#if GA2_DISC_IS(EIGOU_1)
        C03609(interfaceMovie406(0),0,0);
        Game_ReleaseSlotPanels_C03416(eventMovie406(1));
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)|8u);
        return 1;
#else
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)|8u);
#endif
    }
    if (load<uint32_t>(self.addr+4)&8u) {
        const gptr<void> bgm(load<uint32_t>(bgm406[GA2_DISC]));
#if GA2_DISC_IS(ZETTAI)
        if (Common_GetNotSignBit7840_C06707(bgm)) return 1;
#else
        if (Common_WordTailNonNegative(bgm)) return 1;
#endif
        if (!Game_AllListedNodesStateOnePair(gptr<void>(load<uint32_t>(lists406[GA2_DISC])),-1)) return 1;
        store<uint32_t>(self.addr+4,load<uint32_t>(self.addr+4)&~8u);
        const int32_t index=load<int32_t>(args.addr);
        const uint32_t slot=resources406[GA2_DISC];
        uint32_t db=load<uint32_t>(slot);
        if (!db) {
            db=C00059(0x154).addr;
            Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
            store<uint32_t>(slot,db);
        }
        const auto record=Game_AddressOfRecord38(gptr<void>(db),4);
        const auto path=Game_ElementAddr28(record,index);
        if (!path) return 4;
        constexpr uint32_t flagBase=GA2_DISC_IS(ZETTAI)?0:GA2_DISC_IS(EIGOU_2)?0xc:8;
        Game_SetOrClearFlagBit_C01573(gptr<void>(sceneMovie406()+flagBase),static_cast<uint64_t>(static_cast<int64_t>(index)),1);
        const uint64_t base=Game_ReturnArg0(static_cast<uint64_t>(record.addr));
        (void)Libc_sprintf_C05663(gptr<char>(frame.addr()),gptr<const char>(formats406[GA2_DISC]),
            base,static_cast<uint64_t>(path.addr),0,0,0,0,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);
        C00468(movieManager406(),gptr<const char>(frame.addr()),0x280,0x1e0);
        Common_UpdateStateWord8(movieManager406());
        Game_SetWord50(gptr<void>(load<uint32_t>(status406[GA2_DISC])),1);
        Game_SetFlag100(gptr<void>(load<uint32_t>(status406[GA2_DISC])),0);
        return 1;
    }
    const auto manager=movieManager406();
    bool finish=Common_GetWord30OfWord4(manager)!=1;
    if (!finish) finish=Common_DispatchKeyToObjects_C00361(inputMovie406(),0xa)!=0;
    if (!finish) return 1;
    Common_ReleaseMovieRequest_C00469(movieManager406());
    Game_SetWord50(gptr<void>(load<uint32_t>(status406[GA2_DISC])),0);
    Game_SetFlag100(gptr<void>(load<uint32_t>(status406[GA2_DISC])),1);
    return 0;
}
GA2_END_DISC_NS
