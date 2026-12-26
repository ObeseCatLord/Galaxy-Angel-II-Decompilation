// orig mugen-1 0x15b490, eigou-1 0x15d488, eigou-2 0x15bec0; cluster C01453
// Load tutorial scene data, initialize its part handles, and start its two BGM transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C01453(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame,0x30u,16u); w114::save(frame,0x38u,17u);
    w114::save(frame,0x40u,18u); w114::save(frame,0x48u,19u); w114::save(frame,0x50u,31u);
    auto &f20=::ga2::g_env.ctx->f[20]; const float old20=f20; store<float>(frame.addr()+0x58u,old20);
    const uint32_t p=self.addr;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t pre=0x002fb868u,file=0x002fb878u,section=0x002fb890u,baseKey=0x002fb898u,partSection=0x002fb8a0u,key0=0x002fb8a8u,key1=0x002fb8b0u,sceneSlot=0x002f01e8u,lookup=0x9d94u,fadeSlot=0x002d2df4u,bgmSlot=0x002d2df0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pre=0x00309c18u,file=0x00309c28u,section=0x00309c40u,baseKey=0x00309c48u,partSection=0x00309c50u,key0=0x00309c58u,key1=0x00309c60u,sceneSlot=0x002fe2e8u,lookup=0xaea8u,fadeSlot=0x002e0e74u,bgmSlot=0x002e0e70u;
#else
    constexpr uint32_t pre=0x002fcc80u,file=0x002fcc90u,section=0x002fcca8u,baseKey=0x002fccb0u,partSection=0x002fccb8u,key0=0x002fccc0u,key1=0x002fccc8u,sceneSlot=0x002f12a8u,lookup=0x9d98u,fadeSlot=0x002d3e74u,bgmSlot=0x002d3e70u;
#endif
    (void)C00225(gptr<uint32_t>(frame.addr()),gptr<const char>(pre),gptr<void>(0u),1u,0u);
    const auto list=C00059(8u); Common_ListInit(list); store<uint32_t>(p+8u,list.addr);
    const auto reader=gptr<::ga2::types::CIdxRead>(frame.addr()+0x10u);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    (void)C00234(gptr<void>(reader.addr),gptr<const char>(file),1u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(section));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(baseKey),gptr<const char>(0u));
    const auto path=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
    if(path.addr) store<uint32_t>(p+0x0cu,C00581(list,path,base,0u,0u).addr);
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(partSection));
    store<uint32_t>(p+0x84u,static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(key0),0)));
    store<uint32_t>(p+0x88u,static_cast<uint32_t>(CIdxRead_GetIntFromKey(reader,gptr<const char>(key1),200)));
    CIdxRead_CloseSection(reader);
    CIdxRead_Delete_C00251(gptr<void>(reader.addr),2u);
    for(int32_t i=1;i<0x1bu;++i){
        const auto part=Cg_FindPart(list,gptr<void>(load<uint32_t>(p+0x0cu)),i);
        store<uint32_t>(p+0x14u+4u*static_cast<uint32_t>(i-1),part.addr);
    }
#if GA2_DISC_IS(EIGOU_1)
    (void)Cg_SetBit30(list,gptr<void>(load<uint32_t>(p+0x64u)),0);
#endif
    (void)Cg_GetRect(list,gptr<void>(load<uint32_t>(p+0x44u)),gptr<float>(p+0x8cu));
    (void)Cg_Start(0.0f,list,gptr<void>(load<uint32_t>(p+0x0cu)),1);
    uint32_t scene=load<uint32_t>(sceneSlot);
    if(!scene){
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot,scene);
    }
    const uint32_t sub=load<uint32_t>(scene+0x1cu);
    const uint32_t packed=load<uint32_t>(sub+lookup);
    if(static_cast<int32_t>(packed)>>16==1) store<uint32_t>(p+0x7cu,(packed&0xffffu)-1u);
    else store<uint32_t>(p+0x7cu,0u);
    store<uint32_t>(p+0x80u,0u);
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(fadeSlot)),1,1u);
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(bgmSlot)),static_cast<int64_t>(load<uint32_t>(p+0x84u)),1u,0.5f,0.0f);
    Common_SetTailVolumeBoth_C00701(gptr<void>(load<uint32_t>(bgmSlot)),static_cast<int32_t>(load<uint32_t>(p+0x88u)),0.0f);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(frame.addr()),2u);
    f20=old20;
}

#endif
GA2_END_DISC_NS
