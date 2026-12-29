#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct C01043Data { uint32_t stateSlot, frameworkSlot, indexPath, indexFile, section, altSection, key, vtable0, vtable2, vtable3, sceneName, sceneSize; };
constexpr C01043Data c01043Data[5] = {
    {0x2bceacu,0x2d3be4u,0x2dd5f8u,0x2dd600u,0x2dd618u,0x2dd5e0u,0x2dd590u,0x2d44d8u,0x2d4438u,0u,0x13f1f8u,0x204u},
    {0x2d93acu,0x2f01e4u,0x2fa058u,0x2fa060u,0x2fa078u,0x2f9d90u,0x2fa050u,0x2f0b28u,0x2f0a88u,0x2f0a38u,0x141438u,0x208u},
    {0x2be9acu,0x2d56e4u,0x2df1f8u,0x2df200u,0x2df218u,0x2df190u,0x2df1f0u,0x2d5fd8u,0x2d5f38u,0u,0x13fda8u,0x204u},
    {0x2e742cu,0x2fe2e4u,0x3082c8u,0x3082d0u,0x3082e8u,0x308000u,0x3082c0u,0x2fec28u,0x2feb88u,0x2feb38u,0x141048u,0x278u},
    {0x2da454u,0x2f12a4u,0x2fb388u,0x2fb390u,0x2fb3a8u,0x2fb0c0u,0x2fb380u,0x2f1be8u,0x2f1b48u,0x2f1af8u,0x142268u,0x208u}
};
}

// orig zettai 0x13d8c0, mugen-1 0x13f898, mugen-2 0x13e470,
// eigou-1 0x13f4a8, eigou-2 0x1406c8; cluster C01043
// Create the configuration scene and its optional secondary window.
void C01043(gptr<void> self)
{
    const auto &d=c01043Data[GA2_DISC];
    ::ga2::GuestFrame frame(0x70u);
    for(uint32_t i=0;i<6u;++i) w114::save(frame,0x30u+8u*i,16u+i);
    w114::save(frame,0x60u,31u);
    if(load<uint32_t>(d.stateSlot)!=0u) return;

    const auto state=C00059(0x14u);
    store<uint32_t>(d.stateSlot,state.addr);
    const auto list=C00059(8u);
    Common_ListInit(list);
    store<uint32_t>(state.addr,list.addr);
    store<uint32_t>(state.addr+0x10u,0u);

    (void)C00225(gptr<uint32_t>(frame.addr()),gptr<const char>(d.indexPath),gptr<void>(0u),1u,0u);
    const auto reader=gptr<::ga2::types::CIdxRead>(frame.addr()+0x10u);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    (void)C00234(gptr<void>(reader.addr),gptr<const char>(d.indexFile),1u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(d.section));
    const auto key=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.key),gptr<const char>(0u));
    const auto first=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
    if(self.addr==0u) {
        const auto rect=Common_AddDisplayRect_C00582(list,0x40000000u,0u,0.f,0.f,640.f,480.f);
        store<uint32_t>(state.addr+4u,rect.addr);
        (void)Cg_SetVisible(list,rect,0);
    } else {
        store<uint32_t>(state.addr+4u,C00581(list,first,key,0u,0u).addr);
    }
    CIdxRead_CloseSection(reader);
    const auto scene=C00059(d.sceneSize);
    uint32_t framework=load<uint32_t>(d.frameworkSlot);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(d.frameworkSlot,framework);
    }
    const uint32_t element=Common_ElementAddr50(gptr<void>(framework),0).addr;
    Game_ConstructSceneParts_C01533(scene,0u,load<uint32_t>(state.addr),element);
    C01527(scene,2u);
    Game_SetWordPair1FC(scene,d.sceneName,0u);
    store<uint32_t>(state.addr+0x10u,load<uint32_t>(scene.addr+0x30u));

    // Family B uses one dedicated panel for battle settings. Normal settings
    // have a primary panel and a second panel for sound.
#if !GA2_FAMILY_IS(A)
    if(self.addr==0u) {
        const uint32_t win3=C00059(0xf8u).addr;
        store<uint32_t>(win3,0u); store<uint32_t>(win3+4u,scene.addr);
        store<uint32_t>(win3+8u,0u); store<uint32_t>(win3+0xcu,0u);
        store<uint32_t>(win3+0x10u,0u); store<uint32_t>(win3+0x14u,0u);
        store<uint32_t>(win3+0x18u,d.vtable3); store<uint32_t>(win3+0x1cu,0u);
        store<uint32_t>(win3+0x20u,load<uint32_t>(state.addr));
        store<uint32_t>(win3+0xecu,0u);
        C01038(gptr<void>(win3),reader);
        store<uint32_t>(state.addr+8u,win3);
        store<uint32_t>(state.addr+0xcu,0u);
    } else
#endif
    {
        const uint32_t win0=C00059(GA2_FAMILY_IS(A)?0x15cu:0xd0u).addr;
        store<uint32_t>(win0,0u); store<uint32_t>(win0+4u,scene.addr);
        store<uint32_t>(win0+8u,0u); store<uint32_t>(win0+0xcu,0u);
        store<uint32_t>(win0+0x10u,self.addr); store<uint32_t>(win0+0x14u,0u);
        store<uint32_t>(win0+0x18u,d.vtable0); store<uint32_t>(win0+0x1cu,0u);
        store<uint32_t>(win0+0x20u,load<uint32_t>(state.addr));
        store<uint32_t>(win0+(GA2_FAMILY_IS(A)?0x150u:0xc4u),0u);
        C01026(gptr<void>(win0),reader);
        store<uint32_t>(state.addr+8u,win0);
        if(self.addr==0u) {
            store<uint32_t>(state.addr+0xcu,0u);
        } else {
#if !GA2_FAMILY_IS(A)
            const uint32_t win1=C00059(0x120u).addr;
            store<uint32_t>(win1,0u); store<uint32_t>(win1+4u,scene.addr);
            store<uint32_t>(win1+8u,0u); store<uint32_t>(win1+0xcu,0u);
            store<uint32_t>(win1+0x10u,1u); store<uint32_t>(win1+0x14u,0u);
            store<uint32_t>(win1+0x18u,d.vtable2); store<uint32_t>(win1+0x1cu,0u);
            store<uint32_t>(win1+0x20u,load<uint32_t>(state.addr));
            store<uint32_t>(win1+0x114u,0u);
            C01033(gptr<void>(win1),reader);
            store<uint32_t>(state.addr+0xcu,win1);
#else
            const uint32_t win2=C00059(0x40u).addr;
            store<uint32_t>(win2,0u); store<uint32_t>(win2+4u,scene.addr);
            store<uint32_t>(win2+8u,0u); store<uint32_t>(win2+0xcu,0u);
            store<uint32_t>(win2+0x10u,1u); store<uint32_t>(win2+0x14u,0u);
            store<uint32_t>(win2+0x18u,d.vtable2); store<uint32_t>(win2+0x1cu,0u);
            store<uint32_t>(win2+0x20u,load<uint32_t>(state.addr));
            (void)CIdxRead_OpenSection(reader,gptr<const char>(d.altSection));
            const auto altKey=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(d.key),gptr<const char>(0u));
            const auto altFirst=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));
            const uint32_t child=C00581(gptr<void>(load<uint32_t>(win2+0x20u)),altFirst,altKey,1u,0u).addr;
            store<uint32_t>(win2+0x24u,child);
            CIdxRead_CloseSection(reader);
            for(int32_t i=0;i<5;++i)
                store<uint32_t>(win2+0x28u+4u*static_cast<uint32_t>(i),
                    Cg_FindPart(gptr<void>(load<uint32_t>(win2+0x20u)),gptr<void>(child),i).addr);
            store<uint32_t>(state.addr+0xcu,win2);
#endif
        }
    }

    CIdxRead_Delete_C00251(gptr<void>(reader.addr),2u);
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(frame.addr()),2u);
}
GA2_END_DISC_NS
