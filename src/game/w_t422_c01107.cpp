#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t422.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
uint32_t scene422()
{
    uint32_t object=load<uint32_t>(kData_Ptr_ChapterScene_t422);
    if(!object) {
        object=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(object));
        store<uint32_t>(kData_Ptr_ChapterScene_t422,object);
    }
    return object;
}
uint32_t framework422()
{
    uint32_t object=load<uint32_t>(kData_Ptr_ChapterFramework_t422);
    if(!object) {
        object=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(object));
        store<uint32_t>(kData_Ptr_ChapterFramework_t422,object);
    }
    return object;
}
int32_t wrapAdd422(uint32_t v,uint32_t add,int32_t divisor)
{
    return static_cast<int32_t>(v+add)%divisor;
}
void navigate422(uint32_t self,uint32_t input)
{
    const uint32_t category=load<uint32_t>(self+0x94u);
    const int32_t count=(category==0 || category==1)?6:9;
    if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),1)) {
        (void)Common_C00842(0); store<int32_t>(self+0x94u,wrapAdd422(load<uint32_t>(self+0x94u),2,3));
    } else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),2)) {
        (void)Common_C00842(0); store<int32_t>(self+0x94u,wrapAdd422(load<uint32_t>(self+0x94u),1,3));
    } else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),3)) {
        (void)Common_C00842(0);
        const uint32_t current=load<uint32_t>(self+0x94u);
        if(current==2u) {
            const uint32_t word=self+0xa0u;
            store<int32_t>(word,wrapAdd422(load<uint32_t>(word),static_cast<uint32_t>(count-2),count)+1);
        } else {
            const uint32_t word=self+0x98u+4u*current;
            store<int32_t>(word,wrapAdd422(load<uint32_t>(word),static_cast<uint32_t>(count-1),count));
        }
    } else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),4)) {
        (void)Common_C00842(0);
        const uint32_t current=load<uint32_t>(self+0x94u);
        if(current==2u) {
            const uint32_t word=self+0xa0u;
            store<int32_t>(word,static_cast<int32_t>(load<uint32_t>(word))%count+1);
        } else {
            const uint32_t word=self+0x98u+4u*current;
            store<int32_t>(word,wrapAdd422(load<uint32_t>(word),1,count));
        }
    }
}
void confirm422(uint32_t self)
{
    (void)Common_C00842(1);
    uint32_t scene=scene422();
    const uint32_t selected=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1cu))).addr;
    scene=scene422();
    Game_ResetSaveLoadState(gptr<void>(load<uint32_t>(scene+0x1cu)+0x1b3cu));
    for(uint32_t i=6;i<=11;++i) Game_C01610(gptr<void>(selected),i,1);
    const uint32_t first=load<uint32_t>(self+0x98u), second=load<uint32_t>(self+0x9cu);
    Game_SetWordAt(gptr<void>(selected),0x18,load<uint32_t>(self+0xa4u+4u*first));
    Game_SetWordAt(gptr<void>(selected),0x2a,load<uint32_t>(self+0xbcu+4u*second));
    Game_SetWordAt(gptr<void>(selected),0x34,1);
    Game_StoreWords_C01388(load<uint32_t>(self+0xa0u),0);
    Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(self)),11,6,0);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self+4u)),gptr<void>(load<uint32_t>(self+0x18u)),0);
}
void cancel422(uint32_t self)
{
    (void)Common_C00842(5);
    (void)Cg_Start(0.f,gptr<void>(load<uint32_t>(self+4u)),gptr<void>(load<uint32_t>(self+0x18u)),2);
    (void)Cg_SetBits(gptr<void>(load<uint32_t>(self+4u)),gptr<void>(load<uint32_t>(self+0x18u)),0);
    store<uint32_t>(self+0xdcu,3);
}
}

// orig eigou-1 0x1425b8; cluster C01107
// COmakeChapterSelectPage::vfn_2 (vtable hint): advance chapter selection and confirmation.
// UNVERIFIED: singleton construction and confirmation resource effects require original comparison.
void COmakeChapterSelectPage_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    for(unsigned i=0;i<5;++i) w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x28u,w114::kRa);
    const uint32_t s=self.addr;
    if(!load<uint32_t>(s+8u)) return;
    const uint32_t root=load<uint32_t>(scene422()+0x1cu);
    if(Game_TestVisibleOfSelectedRecord(gptr<void>(load<uint32_t>(s+0xb60u)))) return;
    const uint32_t input=Common_ElementAddr50(gptr<void>(framework422()),0).addr;
    const uint32_t state=load<uint32_t>(s+0xdcu);
    if(state==0) {
        if(!(load<uint32_t>(root+0xcu)&0x200000u)) {
            store<uint32_t>(root+0xcu,load<uint32_t>(root+0xcu)|0x200000u);
            Game_BeginCgSlotChange_C01530(gptr<void>(load<uint32_t>(s+0xb60u)),0x31,0,1);
        } else if(Cg_TestFlag4(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)))) store<uint32_t>(s+0xdcu,1);
        return;
    }
    if(state==1) {
        navigate422(s,input);
        if(Common_DispatchKeyToObjects_C00361(gptr<void>(input),5)) {
            (void)Common_C00842(1);
            (void)Cg_Start(0.f,gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x18u)),1);
            (void)Cg_SetVisible(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),0);
            store<uint32_t>(s+0xdcu,2);
        } else if(Common_DispatchKeyToObjects_C00361(gptr<void>(input),6)) {
            (void)Common_C00842(5);
            Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(s)),2,6,0);
        }
        Game_UpdateReferencesAndColors_C01109(self);
        return;
    }
    if(state==2) {
        if(!Cg_TestFlag4(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x18u)))) return;
        if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),3) && !load<uint32_t>(s+0xb64u)) {
            (void)Common_C00842(0); store<uint32_t>(s+0xb64u,1);
        } else if(Common_AnyChildVfn20ByIndex_C00363(gptr<void>(input),4) && load<uint32_t>(s+0xb64u)) {
            (void)Common_C00842(0); store<uint32_t>(s+0xb64u,0);
        }
        if(Common_DispatchKeyToObjects_C00361(gptr<void>(input),5)) {
            if(load<uint32_t>(s+0xb64u)) confirm422(s); else cancel422(s);
        } else if(Common_DispatchKeyToObjects_C00361(gptr<void>(input),6)) cancel422(s);
        Game_UpdateReferencesAndColors_C01109(self);
        return;
    }
    if(state==3 && !Cg_TestKind4Bit8(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x18u)))) {
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),1);
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x18u)),0);
        store<uint32_t>(s+0xdcu,1);
    }
}
#endif
GA2_END_DISC_NS
