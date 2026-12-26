#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t30.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
struct C04053Data { uint32_t handleTableSlot, flagObjectSlot, interfaceMgrSlot, flagObjectSize, interfaceMgrSize, sceneSlot; };
constexpr C04053Data kData[5]={
    {0x2b64c0u,0x2d4810u,0x2d481cu,0x84u,0x48u,0x2d3be8u},
    {0x2d29c0u,0x2f0e64u,0x2f0e60u,0x88u,0x48u,0x2f01e8u},
    {0x2b7fc0u,0x2d6310u,0x2d631cu,0x84u,0x48u,0x2d56e8u},
    {0x2e0a40u,0x2feff4u,0x2feff0u,0x88u,0x4cu,0x2fe2e8u},
    {0x2d3a40u,0x2f1f24u,0x2f1f20u,0x88u,0x48u,0x2f12a8u}
};
uint32_t interfaceTable()
{
    uint32_t table=load<uint32_t>(kData[GA2_DISC].handleTableSlot);
    if(table==0u){table=C00059(0x144cu).addr;Common_InitRaHandleTables_C00077(gptr<void>(table));store<uint32_t>(kData[GA2_DISC].handleTableSlot,table);}
    return table;
}
uint32_t interfaceManager()
{
    uint32_t manager=load<uint32_t>(kData[GA2_DISC].interfaceMgrSlot);
    if(manager==0u){manager=C00059(kData[GA2_DISC].interfaceMgrSize).addr;AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));store<uint32_t>(kData[GA2_DISC].interfaceMgrSlot,manager);}
    return manager;
}
uint32_t interfaceObject(uint32_t index)
{
    const uint32_t table=interfaceTable();
    const uint32_t manager=interfaceManager();
    return HandleTable_GetValue(gptr<void>(table),Game_GetTableWord4OrDefault(gptr<void>(manager),index));
}
void playMode(uint32_t index,uint64_t mode)
{
    const uint32_t slot=interfaceObject(index);
    Game_StartSlotAndNotify_C01517(gptr<void>(slot),0u);
    const uint32_t selected=interfaceObject(index);
    (void)Game_ReplaceReferencesByModeBit_C01521(gptr<void>(selected),mode);
}
uint32_t sceneIndex33()
{
    uint32_t scene=load<uint32_t>(kData[GA2_DISC].sceneSlot);
    if(scene==0u){scene=C00059(0x20u).addr;Game_InitGalaxyScene_C00986(gptr<void>(scene));store<uint32_t>(kData[GA2_DISC].sceneSlot,scene);}
    const uint32_t words=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1cu))).addr;
    return Game_GetIndexedWord(gptr<void>(words),0x33);
}
}

// orig zettai 0x1fe6f8, mugen-1 0x217d40, mugen-2 0x2001a0, eigou-1 0x2248f0, eigou-2 0x218d18; cluster C04053
// Advance the post-effect state, play its interface slot, and clear the pending state.
void C04053(gptr<void> self,uint64_t argument)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4);w114::save(frame,0x28u,w114::kRa);
    const int32_t state=load<int32_t>(self.addr+0xa0u);
    if(state==2){
        if(C04047(self)!=0u){store<uint32_t>(self.addr+0xa0u,0u);return;}
        playMode(9u,0u);
    } else if(state==1){
        if(argument!=0u){
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t index=sceneIndex33()!=0u?10u:9u;
            playMode(index,2u);
#else
            playMode(9u,2u);
#endif
        } else {
            const uint32_t flags=load<uint32_t>(self.addr+0x48u);
            if((flags&1u)!=0u){
                store<uint32_t>(self.addr+0x48u,flags&0xfffffffeu);
                uint32_t object=load<uint32_t>(kData[GA2_DISC].flagObjectSlot);
                if(object==0u){object=C00059(kData[GA2_DISC].flagObjectSize).addr;Game_InitObject2D6308(gptr<void>(object));store<uint32_t>(kData[GA2_DISC].flagObjectSlot,object);}
                Game_SetFlag8AndRefresh_C03964(gptr<void>(object),0u);
            }
        }
    } else if(state==3){
        playMode(9u,1u);
    }
    store<uint32_t>(self.addr+0xa0u,0u);
}
GA2_END_DISC_NS
