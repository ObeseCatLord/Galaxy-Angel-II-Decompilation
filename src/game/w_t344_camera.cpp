// Update the selected slot's panel, input actions and CG list visibility.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t root344[]={0x2b6640,0,0x2b8140,0,0};
constexpr uint32_t systemSlots344[]={0x2cca6c,0,0x2ce58c,0,0};
constexpr uint32_t frameworkSlots344[]={0x2d3be4,0,0x2d56e4,0,0};
constexpr uint32_t blocked344[]={0x2cd4e8,0,0x2cf008,0,0};
constexpr uint32_t armed344[]={0x2cd4c8,0,0x2cefe8,0,0};
constexpr uint32_t click344[]={0x2cd4d4,0,0x2ceff4,0,0};
constexpr uint32_t timer344[]={0x2cd4cc,0,0x2cefec,0,0};
constexpr uint32_t stop344[]={0x2cd4dc,0,0x2ceffc,0,0};
constexpr uint32_t flag344[]={0x2cd4d0,0,0x2ceff0,0,0};
constexpr uint32_t active344[]={0x2cd4e0,0,0x2cf000,0,0};
constexpr uint32_t end344[]={0x2cd4ec,0,0x2cf00c,0,0};
constexpr uint32_t held344[]={0x2cd4e4,0,0x2cf004,0,0};
constexpr uint32_t pulse344[]={0x7eb780,0,0x7ed410,0,0};
constexpr uint32_t effectName344[]={0x7eb700,0,0x7ed390,0,0};
constexpr uint32_t clearName344[]={0x7eb6e0,0,0x7ed370,0,0};
gptr<void> p344(uint32_t p) { return gptr<void>(p); }
uint32_t frameworkCamera344() {
    const uint32_t slot=frameworkSlots344[GA2_DISC];
    uint32_t p=load<uint32_t>(slot);
    if(!p) {
        p=C00059(0xc8u).addr;
        CFramework_Init_C00296(p344(p));
        store<uint32_t>(slot,p);
    }
    return p;
}
bool cameraKey344(uint32_t elem,uint32_t sys,int32_t key) {
    return Common_AnyChildVfn08ByIndex_C00360(p344(elem),
        Game_GetIndexIfWord71C(p344(sys),key))!=0;
}
float cameraRamp344(uint32_t elem,uint32_t sys,int32_t key) {
    const uint32_t input=static_cast<uint32_t>(Common_BroadcastSlot40_C00353(p344(elem),key));
    const uint32_t scale=Game_GetWord7A4ByIndex4To7(p344(sys),key);
    const uint32_t invert=Game_GetWord7A4ByIndex4To7(p344(sys),key);
    return Common_RampAroundCentre(static_cast<int32_t>(input*scale+((1u-invert)<<7)),0x28,0x10,1.f,16.f);
}
void cameraClamp344(uint32_t p,float delta,float upper) {
    float x=load<float>(p);
    if(-32.f<=x && x<=upper) x+=delta;
    if(x < -32.f) x=-32.f;
    if(upper<x) x=upper;
    store<float>(p,x);
}

}
 // orig zettai 0x1a9150, mugen-2 0x1aabf0; cluster C07023
// Move the cursor and handle the timed actions for its selected model.
void C07023(float dt,gptr<void> self) {
    ::ga2::GuestFrame frame(0x60);
    w114::save(frame,0x0,16);
    w114::save(frame,0x8,17);
    w114::save(frame,0x10,18);
    w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,21);
    w114::save(frame,0x30,22);
    w114::save(frame,0x38,31);
    for(unsigned i=0;i<3;++i) store<float>(frame.addr()+0x40+8*i,::ga2::g_env.ctx->f[20+i]);
    struct Restore {
        uint32_t sp;
        ~Restore() { for(unsigned i=0;i<3;++i) ::ga2::g_env.ctx->f[20+i]=load<float>(sp+0x40+8*i); }
    } restore{frame.addr()};
    ::ga2::g_env.ctx->f[22]=dt;
    const uint32_t s=self.addr+0x60, sys=load<uint32_t>(systemSlots344[GA2_DISC]);
    const uint32_t slot=Game_GetTableWord174(p344(sys),static_cast<int32_t>(load<uint32_t>(sys+0x544)));
    store<uint32_t>(s+0xdc,slot);
    if(load<uint32_t>(sys+0x5f8)) {
        const uint32_t part=load<uint32_t>(slot+0x2fc);
        const float limit=::ga2::fdivS(static_cast<float>(load<int32_t>(part+0xa94))*2.f,120.f);
        const float old=load<float>(s+0x48);
        store<float>(s+0x48,old<limit?old+dt:limit);
    }
    const uint32_t elem=Common_ElementAddr50(p344(frameworkCamera344()),0).addr;
    float dx=0.f,dy=0.f;
    if(load<uint32_t>(sys+0x60c) && !load<uint32_t>(blocked344[GA2_DISC]) && load<uint32_t>(sys+0x5f8)) {
        Common_SetWord4C(p344(elem),0);
        if(cameraKey344(elem,sys,3)) dx=-8.5f;
        else if(cameraKey344(elem,sys,4)) dx=8.5f;
        else { Common_SetWord4C(p344(elem),1); dx=cameraRamp344(elem,sys,6); }
        Common_SetWord4C(p344(elem),0);
        if(cameraKey344(elem,sys,1)) dy=-8.5f;
        else if(cameraKey344(elem,sys,2)) dy=8.5f;
        else { Common_SetWord4C(p344(elem),1); dy=cameraRamp344(elem,sys,7); }
    }
    cameraClamp344(s+0xe0,dx,608.f);
    cameraClamp344(s+0xe4,dy,448.f);
    if(load<int32_t>(slot+0x1d0)>0 && load<uint32_t>(sys+0x5f8)) {
        if(cameraKey344(elem,sys,0x1a) && !load<uint32_t>(blocked344[GA2_DISC]) &&
           load<int32_t>(slot+0xac8)<=10 && !load<uint32_t>(armed344[GA2_DISC])) {
            const float t=load<float>(pulse344[GA2_DISC])+dt;
            store<float>(pulse344[GA2_DISC],t);
            const float interval=::ga2::floatFromBits(0x3d4cccccu);
            if(interval<=t) {
                store<uint32_t>(armed344[GA2_DISC],1);
                Game_CreateTimedEffectsForList_C01938(p344(slot),p344(effectName344[GA2_DISC]),load<float>(s+0xe0),load<float>(s+0xe4));
                store<float>(pulse344[GA2_DISC],t-interval);
            }
        } else store<uint32_t>(pulse344[GA2_DISC],0);
        if(cameraKey344(elem,sys,0x1b) && !load<uint32_t>(blocked344[GA2_DISC])) {
            store<float>(click344[GA2_DISC],load<uint32_t>(held344[GA2_DISC])?
                load<float>(click344[GA2_DISC])+dt : ::ga2::floatFromBits(0x3727c5acu));
        } else {
            if(1.f<=load<float>(click344[GA2_DISC])) store<uint32_t>(stop344[GA2_DISC],1);
            else { store<uint32_t>(held344[GA2_DISC],0); store<uint32_t>(flag344[GA2_DISC],1); }
            store<uint32_t>(click344[GA2_DISC],0);
            store<uint32_t>(active344[GA2_DISC],1);
        }
        const uint32_t part=load<uint32_t>(slot+0x2fc);
        if(load<uint32_t>(blocked344[GA2_DISC])) {
            store<uint32_t>(blocked344[GA2_DISC],0);
        } else if(load<uint32_t>(slot+0x5ec)==9 && part && load<uint32_t>(part+0x364) &&
                  load<int32_t>(part+0x1d0)>0 &&
                  load<uint32_t>(slot+0x1e8)==load<uint32_t>(slot+0x1e4)) {
            const uint32_t state=load<uint32_t>(slot+0x168);
            if(state>=1 && state<=5) {
                const int32_t key=state==3?0x1d:0x1c;
                if(Common_DispatchKeyToObjects_C00361(p344(elem),
                    Game_GetIndexIfWord71C(p344(sys),key))) {
                    const uint32_t sound=load<uint32_t>(load<uint32_t>(load<uint32_t>(root344[GA2_DISC])+0xcu)+0x14u);
                    store<uint32_t>(sound+0x174,state==3?1:0);
                    if(state!=3) {
                        store<uint32_t>(blocked344[GA2_DISC],1);
                        Game_SetWordMember_C01697(p344(sys),5);
                    }
                }
            }
        }
    }
    if(load<uint32_t>(armed344[GA2_DISC])) {
        const float t=load<float>(timer344[GA2_DISC])+dt;
        store<float>(timer344[GA2_DISC],t);
        if(::ga2::floatFromBits(0x3dcccccdu)<=t) {
            store<uint32_t>(timer344[GA2_DISC],0);
            store<uint32_t>(armed344[GA2_DISC],0);
        }
    }
    if(load<uint32_t>(stop344[GA2_DISC])) {
        const uint32_t held=load<uint32_t>(held344[GA2_DISC]);
        store<uint32_t>(stop344[GA2_DISC],0);
        Game_UpdateUnitModelTasks_C06841(p344(slot),p344(effectName344[GA2_DISC]),static_cast<int32_t>(held));
        Game_ClearWordsIfRange10_C06924(p344(load<uint32_t>(slot+0x2fc)),
            p344(clearName344[GA2_DISC]),static_cast<int32_t>(load<uint32_t>(slot+0xad4)));
        store<uint32_t>(held344[GA2_DISC],0);
    }
    if(load<uint32_t>(end344[GA2_DISC])) {
        if(15.f<=load<float>(sys+0xae8)) {
            Game_ResetSlotCgLists_C06867(p344(sys));
            store<uint32_t>(end344[GA2_DISC],0);
        } else Game_UpdatePulsingPanel_C01976(p344(s),dt);
    }
    for(uint32_t off:{0u,0x24u,0x4cu,0x70u,0x94u,0xb8u})
        Game_SetCgListVisibleW458(p344(s+off),1);
}
#endif
GA2_END_DISC_NS
