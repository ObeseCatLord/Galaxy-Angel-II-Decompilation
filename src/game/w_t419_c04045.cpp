#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "ga2/data_addr_wave_t108.h"
#include "ga2/data_addr_wave_t232.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

uint32_t history419()
{
    uint32_t history=load<uint32_t>(kData_Ptr_HistoryMgr_t232);
    if (!history) {
        history=C00059(0x14).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(history));
        store<uint32_t>(kData_Ptr_HistoryMgr_t232,history);
    }
    return history;
}
uint32_t window419()
{
    uint32_t window=load<uint32_t>(kData_Ptr_RmbInfoWinMgr_t108);
    if (!window) {
        window=C00059(GA2_FAMILY_IS(A)?0x84:0x88).addr;
        Game_InitObject2D6308(gptr<void>(window));
        store<uint32_t>(kData_Ptr_RmbInfoWinMgr_t108,window);
    }
    return window;
}
uint32_t interface419(uint32_t index)
{
    const auto table=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    const uint32_t handle=Game_GetTableWord4OrDefault(manager,index);
    return HandleTable_GetValue(table,handle);
}
uint64_t signed419(uint32_t word)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
}
}

// orig zettai 0x1fd770, mugen-1 0x216e30, mugen-2 0x1ff218, eigou-1 0x223878, eigou-2 0x217c68; cluster C04045
// Reset the adventure managers, selected interface objects and music.
// UNVERIFIED: lazy allocation and active interface effects need original comparisons.
void C04045(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x28,31);
    (void)Game_MakeRoomForWholeRingAndClear_C04021(gptr<void>(history419()));
    C03719(t104::eventMode());
    Game_ReleaseSceneInterfaceHandles_C03931(gptr<void>(window419()));
#if GA2_DISC_IS(EIGOU_1)
    Game_EndEventParticle_C03675(gptr<void>(interface419(12)),1);
#else
    Game_EndEventParticle_C03675(gptr<void>(interface419(11)),1);
#endif
    (void)Game_StartCgSlotObject_C01518(signed419(interface419(9)));
#if GA2_DISC_IS(EIGOU_1)
    (void)Game_StartCgSlotObject_C01518(signed419(interface419(10)));
    Game_EndCgSlotChange_C01531(gptr<void>(interface419(11)));
#else
    Game_EndCgSlotChange_C01531(gptr<void>(interface419(10)));
#endif
    const gptr<void> bgm(load<uint32_t>(kData_Ptr_Bgm_t232));
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(bgm,0.5f);
#else
    Common_BgmMgrStop_C00705(bgm,0.5f);
#endif
    Game_SetBit0AndNotifyMgr_C04060(self,0);
    Game_SetWord50(self,0);
}
GA2_END_DISC_NS
