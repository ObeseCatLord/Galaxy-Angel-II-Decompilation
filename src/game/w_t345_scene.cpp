// Scene initialization and updates for the current SLG scene.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t framework345[] = {0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    constexpr uint32_t scene345[] = {0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
    constexpr uint32_t root345[] = {0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
    gptr<void> framework345ptr()
    {
        const uint32_t slot=framework345[GA2_DISC];
        uint32_t p=load<uint32_t>(slot);
        if(!p)
        {
            p=C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(p));
            store<uint32_t>(slot,p);
        }
        return gptr<void>(p);
    }
    gptr<void> scene345ptr()
    {
        const uint32_t slot=scene345[GA2_DISC];
        uint32_t p=load<uint32_t>(slot);
        if(!p)
        {
            p=C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(p));
            store<uint32_t>(slot,p);
        }
        return gptr<void>(p);
    }
    gptr<void> sceneChild345()
    {
        return gptr<void>(load<uint32_t>(scene345ptr().addr+0x1cu));
    }
}

// orig zettai 0x15d380, mugen-1 0x1645d0, mugen-2 0x15ee20, eigou-1 0x166c30, eigou-2 0x165048; cluster C01643
// Update the scene's timed word and the three scene components, then reset its owner.
void Game_UpdateSceneComponents_C01643(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x30u);
    for(unsigned i=0;i<4;++i) w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x20u,31u);
#else
    ::ga2::GuestFrame frame(0x40u);
    for(unsigned i=0;i<5;++i) w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x28u,31u);
    store<float>(frame.addr()+0x30u,::ga2::g_env.ctx->f[20]);
#endif
    (void)Common_ExchangeWord20AndSetAxlWord(framework345ptr(),1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const bool reset=load<uint32_t>(self.addr+0x5fcu)==0u;
    constexpr uint32_t before=0x604u,after=0x608u;
#else
    const bool reset=Game_ScanSlotsSetState1659(self)==2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t before=0xb9cu,after=0xba0u;
#else
    constexpr uint32_t before=0xa90u,after=0xa94u;
#endif
#endif
    float remaining=0.0f;
    if(!reset)
    {
        // Allocation precedes the loads in the nonzero path.
        const auto child=sceneChild345();
        remaining=load<float>(self.addr+after)-load<float>(self.addr+before);
        if(remaining<0.0f) remaining=0.0f;
        C01554(remaining,child);
    }
    else
        C01554(0.0f,sceneChild345());
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    ShortC1_C01553(sceneChild345().addr,reset ? 0.0f : load<float>(self.addr+before));
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t lookup[]={0x2cca6cu,0u,0x2ce58cu,0u,0u};
    const uint32_t owner=load<uint32_t>(lookup[GA2_DISC]);
    const uint32_t record=Game_GetTableWord174(gptr<void>(owner),static_cast<int32_t>(load<uint32_t>(owner+0x544u)));
    constexpr uint32_t timing=0x1ccu, first=0x614u,second=0x618u,third=0x61cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t timing=0x200u, first=0x754u,second=0x758u,third=0x75cu;
    const int32_t index=static_cast<int32_t>(load<uint32_t>(self.addr+0x5fcu));
    const uint32_t initial=index>0 ? Game_GetTableWord174(self,index) : 0u;
    const uint32_t state=Game_GetIndexedWord(Game_AddressOf5C54(sceneChild345()),0x31);
    const uint32_t record=state==1u ? initial : (state==2u ? Game_FindRecordByWord170(self,7) : 0u);
#else
    constexpr uint32_t timing=0x200u, first=0x674u,second=0x678u,third=0x67cu;
    uint32_t record=0;
    const int32_t index=static_cast<int32_t>(load<uint32_t>(self.addr+0x554u));
    if(index>0) record=Game_GetTableWord178(self,index);
#endif
#if GA2_DISC_IS(EIGOU_1)
    if(state==3u)
    {
        const int32_t ratio=Game_AverageSlotRatio_C01676();
        Game_StoreWord_C01556(sceneChild345(),static_cast<uint32_t>(ratio));
        const int32_t mean=Game_MeanOfFoundEntryWords_C01677();
        Game_StoreWord_C01557(sceneChild345(),static_cast<uint32_t>(mean));
        Game_StoreWord_C01558(sceneChild345(),0u);
    }
    else if((state==1u || state==2u) && record)
    {
        Game_StorePercentageWord_C01555(sceneChild345(),static_cast<int32_t>(load<uint32_t>(record+timing)),static_cast<int32_t>(load<uint32_t>(record+first)));
        Game_StoreWord_C01557(sceneChild345(),load<uint32_t>(record+second));
        Game_StoreWord_C01558(sceneChild345(),state==2u?load<uint32_t>(record+third):0u);
    }
    else if(state==0u)
    {
        Game_StorePercentageWord_C01555(sceneChild345(),0,0);
        Game_StoreWord_C01557(sceneChild345(),0u);
        Game_StoreWord_C01558(sceneChild345(),0u);
    }
#else
    if(record)
    {
        Game_StorePercentageWord_C01555(sceneChild345(),static_cast<int32_t>(load<uint32_t>(record+timing)),static_cast<int32_t>(load<uint32_t>(record+first)));
#if !GA2_DISC_IS(MUGEN_1)
        Game_StoreWord_C01556(sceneChild345(),load<uint32_t>(record+second));
        Game_StoreWord_C01557(sceneChild345(),load<uint32_t>(record+third));
#else
        Game_StoreWord_C01557(sceneChild345(),load<uint32_t>(record+second));
        Game_StoreWord_C01556(sceneChild345(),load<uint32_t>(record+third));
#endif
    }
    else
    {
        Game_StorePercentageWord_C01555(sceneChild345(),0,0);
#if !GA2_DISC_IS(MUGEN_1)
        Game_StoreWord_C01556(sceneChild345(),0);
        Game_StoreWord_C01557(sceneChild345(),0);
#else
        Game_StoreWord_C01557(sceneChild345(),0);
        Game_StoreWord_C01556(sceneChild345(),0);
#endif
    }
#endif
    Game_ReleaseTwoVectorSingleton_C01870();
    Common_SetDeviceFlagWord(0,1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t objects=0x53cu,words=0x538u,last=0x530u;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t objects=0x5ecu,words=0x5e8u,last=0x5e0u;
#else
    constexpr uint32_t objects=0x54cu,words=0x548u,last=0x540u;
#endif
    const auto scene=sceneChild345();
    Game_SetWordAt(scene,0x1au,load<uint32_t>(self.addr+0x164u));
#endif
    const gptr<void> object(load<uint32_t>(self.addr+objects));
    Game_SetWordPair1FC(object,0u,0u);
    Game_ReleaseNodeTable_C01535(object);
    Game_SetWords78And7C(gptr<void>(load<uint32_t>(self.addr+words)),0u,0u);
    Game_SetWordPair_C01501(gptr<void>(load<uint32_t>(self.addr+last)),0u,0u);
    const uint32_t root=load<uint32_t>(root345[GA2_DISC]);
    store<uint32_t>(load<uint32_t>(root+0xcu)+0x18u,0xffffffffu);
}
GA2_END_DISC_NS
