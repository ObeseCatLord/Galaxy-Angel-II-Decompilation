// orig mugen-1 0x15a1f8, mugen-2 0x156b80, eigou-1 0x15c1f0, eigou-2 0x15b098; cluster C01435
// Load disc-change labels and routes, then construct and initialize the scene's task object.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if !GA2_DISC_IS(ZETTAI)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C01435(gptr<void> self, uint64_t variant)
{
#if GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame,0x30u,16u); w114::save(frame,0x38u,17u); w114::save(frame,0x40u,18u);
    w114::save(frame,0x48u,19u); w114::save(frame,0x50u,20u); w114::save(frame,0x58u,21u); w114::save(frame,0x60u,31u);
#else
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame,0x30u,16u); w114::save(frame,0x38u,17u); w114::save(frame,0x40u,18u);
    w114::save(frame,0x48u,19u); w114::save(frame,0x50u,20u); w114::save(frame,0x58u,21u); w114::save(frame,0x60u,31u);
#endif
    const uint32_t p=self.addr;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t pre=0x2fb750u,file=0x2fb758u,section=0x2fb770u,keys[]={0x2fb780u,0x2fb798u,0x2fb7a8u,0x2fb7b8u},baseKey=0x2fb7c8u;
    constexpr uint32_t stateSlot=0x2d947cu,frameworkSlot=0x2f01e4u,blendSlot=0x2d2df4u,taskString=0x15b318u;
    constexpr uint32_t pathOffsets[]={0x6cu,0xacu,0xecu,0x12cu}; constexpr uint32_t pathCount=4u, indexCount=12u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t pre=0x2e0760u,file=0x2e0768u,section=0x2e0780u,keys[]={0x2e0790u,0x2e07a0u,0x2e07b0u,0u},baseKey=0x2e07c0u;
    constexpr uint32_t stateSlot=0x2bea7cu,frameworkSlot=0x2d56e4u,blendSlot=0x2b83f4u,taskString=0x157ba8u;
    constexpr uint32_t pathOffsets[]={0x58u,0x98u,0xd8u,0u}; constexpr uint32_t pathCount=3u,indexCount=6u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pre=0x309b00u,file=0x309b08u,section=0x309b20u,keys[]={0x309b30u,0x309b48u,0x309b58u,0x309b68u},baseKey=0x309b78u;
    constexpr uint32_t stateSlot=0x2e751cu,frameworkSlot=0x2fe2e4u,blendSlot=0x2e0e74u,taskString=0x15d310u;
    constexpr uint32_t pathOffsets[]={0x6cu,0xacu,0xecu,0x12cu}; constexpr uint32_t pathCount=4u,indexCount=12u;
#else
    constexpr uint32_t pre=0x2fcb70u,file=0x2fcb78u,section=0x2fcb90u,keys[]={0x2fcba0u,0x2fcbb8u,0x2fcbc8u,0x2fcbd8u},baseKey=0x2fcbe8u;
    constexpr uint32_t stateSlot=0x2da524u,frameworkSlot=0x2f12a4u,blendSlot=0x2d3e74u,taskString=0x15bd48u;
    constexpr uint32_t pathOffsets[]={0x6cu,0xacu,0xecu,0x12cu}; constexpr uint32_t pathCount=4u,indexCount=12u;
#endif
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t stateOffset=0x48u;
    store<uint32_t>(p+0x4cu,variant==1u?0u:1u);
#else
    constexpr uint32_t stateOffset=0x60u;
    store<uint32_t>(p+0x64u,0u);
#endif
    (void)C00225(gptr<uint32_t>(frame.addr()),gptr<const char>(pre),gptr<void>(0u),1u,0u);
    if(load<uint32_t>(stateSlot)==0u){Game_C01444();store<uint32_t>(p+stateOffset,1u);}else store<uint32_t>(p+stateOffset,0u);
    const auto reader=gptr<::ga2::types::CIdxRead>(frame.addr()+0x10u);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    (void)C00234(gptr<void>(reader.addr),gptr<const char>(file),1u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(section));
    for(uint32_t i=0;i<pathCount;++i){
        const auto text=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(keys[i]),gptr<const char>(0u));
        if(text.addr) Libc_strcpy(gptr<char>(p+pathOffsets[i]),text);
    }
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(baseKey),gptr<const char>(0u));
    for(uint32_t i=0;i<indexCount;++i){
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));
        store<uint32_t>(p+0x2cu+4u*i,C00191(path,base.addr).addr);
    }
    CIdxRead_CloseSection(reader);
    C00235(gptr<void>(reader.addr));
    const uint32_t task=C00059(GA2_DISC_IS(MUGEN_2)?0x204u:GA2_DISC_IS(EIGOU_1)?0x278u:0x208u).addr;
    uint32_t framework=load<uint32_t>(frameworkSlot);
    if(!framework){framework=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(framework));store<uint32_t>(frameworkSlot,framework);}
    const uint32_t element=Common_ElementAddr50(gptr<void>(framework),0).addr;
    Game_ConstructSceneParts_C01533(gptr<void>(task),0u,load<uint32_t>(stateSlot),element);
    store<uint32_t>(p+8u,task);
#if GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(p+0x0cu,4u);store<uint32_t>(p+0x10u,4u);
#else
    store<uint32_t>(p+0x0cu,4u);store<uint32_t>(p+0x10u,4u);
#endif
    store<uint32_t>(p+0x14u,0xffffffffu);store<uint32_t>(p+0x18u,0xffffffffu);store<uint32_t>(p+0x20u,0xffffffffu);
    C01527(gptr<void>(task),10u);
    Game_SetWordPair1FC(gptr<void>(load<uint32_t>(p+8u)),taskString,p);
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(blendSlot)),1,0u);
    (void)Game_ResetCgSlotState_C01451(self);
    CIdxRead_Delete_C00251(gptr<void>(reader.addr),2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(frame.addr()),2u);
}
GA2_END_DISC_NS
#endif
