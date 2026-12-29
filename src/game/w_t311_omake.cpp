// t311: top page input and transition handling.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t banks311[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t selectors311=0x2dd6e0, selector311=0x8c;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t selectors311=0x2df2e0, selector311=0x30;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t selectors311=0x2fa150, selector311=0x8c;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selector311=0x74;
#else
    constexpr uint32_t selectors311=0x2fb480, selector311=0x3c;
#endif
    uint32_t bank311()
    {
        uint32_t bank=load<uint32_t>(banks311[GA2_DISC]);
        if(!bank) {
            bank=C00059(0xc8).addr;
            CFramework_Init_C00296(gptr<void>(bank));
            store<uint32_t>(banks311[GA2_DISC],bank);
        }
        return bank;
    }
    int32_t rotate311(uint32_t value,uint32_t delta)
    {
        return static_cast<int32_t>(value+delta)%5;
    }
}

// orig zettai 0x13fbd8, mugen-1 0x141ea0, mugen-2 0x140720, eigou-1 0x141b28, eigou-2 0x142c70; cluster C01103
void COmakeTopPage_vfn_2(gptr<void> self)
{
    bool tail=false;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17);
        w114::save(frame,0x10,18); w114::save(frame,0x18,31);
        auto rd=[&](uint32_t off) { return load<uint32_t>(self.addr+off); };
        if(!rd(8)) return;
#if GA2_FAMILY_IS(B) || GA2_FAMILY_IS(C)
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t record=0x90;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t record=0x78;
#else
        constexpr uint32_t record=0x40;
#endif
        if(Game_TestVisibleOfSelectedRecord(gptr<void>(rd(record)))) return;
#endif
        const uint32_t child=Common_ElementAddr50(gptr<void>(bank311()),0).addr;
        auto dispatch=[&](int32_t key) { return Common_DispatchKeyToObjects_C00361(gptr<void>(child),key)!=0; };
        constexpr int32_t keys[]{1,2,4,3}, states[]{0,2,1,3};
        int32_t selected=-1;
        for(unsigned i=0;i<4;++i) if(dispatch(keys[i])) { selected=states[i]; break; }
#if !GA2_DISC_IS(EIGOU_1)
        if(selected>=0) {
            const uint32_t index=(rd(selector311)*4u+static_cast<uint32_t>(selected))*4u;
            const int32_t value=load<int32_t>(selectors311+index);
            if(value>=0) {
                (void)Common_C00842(0);
                store<uint32_t>(self.addr+selector311,static_cast<uint32_t>(value));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
                (void)Game_RefreshObjectReferences_C01113(self);
#else
                (void)Game_ReplaceReferencesBySelector_C01167(self);
#endif
            }
#if !GA2_DISC_IS(EIGOU_2)
            else if(value==-2) {
                (void)Common_C00842(0);
                tail=true;
            }
#endif
        }
#else
        if(selected==0) {
            (void)Common_C00842(0);
            store<int32_t>(self.addr+selector311,rotate311(rd(selector311),4));
            (void)Game_ReplaceReferencesBySelector_C01167(self);
        }
        if(selected==2) {
            (void)Common_C00842(0);
            store<int32_t>(self.addr+selector311,rotate311(rd(selector311),1));
            (void)Game_ReplaceReferencesBySelector_C01167(self);
        }
#endif
        if(!tail && Cg_TestFlag4(gptr<void>(rd(4)),gptr<void>(rd(0x14)))) {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t phase=0x94;
            if(static_cast<int32_t>(rd(phase))>=0) {
                (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),7,3,1);
                (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),6,3,0);
                Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,2,rd(phase));
                store<uint32_t>(self.addr+phase,0xffffffffu);
            } else if(dispatch(5)) {
                (void)Common_C00842(1);
                const uint32_t selection=rd(selector311);
                if(selection<6) Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,1,selection);
                else if(selection==6) Game_BeginCgSlotChange_C01530(gptr<void>(rd(record)),0x28,0,1);
            } else if(dispatch(6)) {
                (void)Common_C00842(5);
                (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),6,3,0);
                Game_StoreThreeWords_C01224(gptr<void>(rd(0)),2,4,0);
            }
#elif GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t phase=0x7c;
#else
            constexpr uint32_t phase=0x44;
#endif
            if(static_cast<int32_t>(rd(phase))>=0) {
#if GA2_DISC_IS(EIGOU_1)
                Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,5,rd(phase));
#else
                Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,2,rd(phase));
#endif
                store<uint32_t>(self.addr+phase,0xffffffffu);
            } else if(dispatch(5)) {
                (void)Common_C00842(1);
                const uint32_t p=rd(selector311);
#if GA2_DISC_IS(EIGOU_1)
                if(p<3) {
                    constexpr uint32_t counts[]{1,2,4};
                    Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,counts[p],0);
                } else if(p==3) Game_BeginCgSlotChange_C01530(gptr<void>(rd(record)),0x28,0,1);
                else if(p==4) (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),0xc,5,0);
#else
                if(p==0) Game_StoreThreeWords_C01224(gptr<void>(rd(0)),0xc,3,0);
                if(p==1) Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,1,0);
                if(p==2) Game_BeginCgSlotChange_C01530(gptr<void>(rd(record)),0x28,0,1);
#endif
            } else if(dispatch(6)) {
                (void)Common_C00842(5);
#if GA2_DISC_IS(EIGOU_1)
                (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),2,6,0);
#else
                Game_StoreThreeWords_C01224(gptr<void>(rd(0)),2,3,0);
#endif
            }
#else
            if(dispatch(5)) {
                (void)Common_C00842(1);
                const uint32_t p=rd(selector311);
#if GA2_DISC_IS(ZETTAI)
                if(p<6) Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,1,p);
                else if(p==6) {
#else
                if(p==0) {
                    const uint32_t a3=static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[7]));
                    Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,1,a3);
                } else if(p==1) {
#endif
                    (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),7,3,1);
                    (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),6,3,0);
                    Game_StoreThreeWords_C01224(gptr<void>(rd(0)),1,2,0);
                }
#if !GA2_DISC_IS(ZETTAI)
                else if(dispatch(6)) {
                    (void)Common_C00842(5);
                    (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),6,3,0);
                    Game_StoreThreeWords_C01224(gptr<void>(rd(0)),2,4,0);
                }
#endif
            }
#if GA2_DISC_IS(ZETTAI)
            else if(dispatch(6)) {
                (void)Common_C00842(5);
                (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),6,3,0);
                Game_StoreThreeWords_C01224(gptr<void>(rd(0)),2,4,0);
            }
#else
            else if(dispatch(6)) {
                (void)Common_C00842(5);
                (void)Game_CallSlotObjectMethod_C01225(gptr<void>(rd(0)),6,3,0);
                Game_StoreThreeWords_C01224(gptr<void>(rd(0)),2,4,0);
            }
#endif
#endif
        }
    }
    if(tail) Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(self.addr)),4,4,0);
}
GA2_END_DISC_NS
