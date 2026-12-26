// orig zettai 0x14daa8, mugen-1 0x150fd0, mugen-2 0x14e310, eigou-1 0x1528e8, eigou-2 0x151be8; cluster C01309
// Construct the game-over index resources, display rectangle, music transition and two scene parts.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C01309(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    for(unsigned i=0;i<5u;++i) w114::save(frame,0x30u+8u*i,16u+i);
    w114::save(frame,0x58u,31u);
    auto &f20=::ga2::g_env.ctx->f[20]; const float old20=f20;
    store<float>(frame.addr()+0x60u,old20);
    const uint32_t p=self.addr;
    constexpr uint32_t prefixes[]={0x2ddea8,0x2fa9c8,0x2dfa58,0x308db8,0x2fbcd8};
    constexpr uint32_t fades[]={0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
    constexpr uint32_t pre=prefixes[GA2_DISC], file=pre+0x10u, section=pre+0x28u;
    constexpr uint32_t baseKey=pre+0x30u, ints=pre+0x38u, fadeSlot=fades[GA2_DISC], bgmSlot=fadeSlot-4u;
    (void)C00225(gptr<uint32_t>(frame.addr()),gptr<const char>(pre),gptr<void>(0u),1u,0u);
    Common_InitFade(gptr<void>(load<uint32_t>(fadeSlot)));
    const auto list=C00059(8u); Common_ListInit(list); store<uint32_t>(p+0x0cu,list.addr);
    const auto reader=gptr<::ga2::types::CIdxRead>(frame.addr()+0x10u);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    (void)C00234(gptr<void>(reader.addr),gptr<const char>(file),0u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(section));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(baseKey),gptr<const char>(0u));
    for(int32_t i=0;i<3;++i){
        const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
        store<uint32_t>(p+0x10u+4u*static_cast<uint32_t>(i),C00581(gptr<void>(load<uint32_t>(p+0xcu)),path,base,0u,0u).addr);
    }
    f20=0.f;
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(ints));
    const int32_t tail=CIdxRead_GetIntFromIdx(reader,0,0); store<uint32_t>(p+0x20u,static_cast<uint32_t>(tail));
#if !GA2_FAMILY_IS(A)
    const int32_t volume=CIdxRead_GetIntFromIdx(reader,1,0); store<uint32_t>(p+0x24u,static_cast<uint32_t>(volume));
#endif
    CIdxRead_CloseSection(reader);
    CIdxRead_Delete_C00251(gptr<void>(reader.addr),2u);
    const gptr<void> rect=Common_AddDisplayRect_C00582(gptr<void>(load<uint32_t>(p+0xcu)),0x80000000u,1000u,0.0f,0.0f,640.0f,480.0f);
    store<uint32_t>(p+0x1cu,rect.addr);
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(bgmSlot)),load<int32_t>(p+0x20u),0u,0.f,0.f);
#if !GA2_FAMILY_IS(A)
    Common_SetTailVolumeBoth_C00701(gptr<void>(load<uint32_t>(bgmSlot)),load<int32_t>(p+0x24u),0.f);
#endif
    for(uint32_t off : {0x10u,0x14u})
        (void)Cg_Start(0.f,gptr<void>(load<uint32_t>(p+0xcu)),gptr<void>(load<uint32_t>(p+off)),1);
    store<uint32_t>(p+8u,1u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(frame.addr()),2u);
    f20=old20;
}
GA2_END_DISC_NS
