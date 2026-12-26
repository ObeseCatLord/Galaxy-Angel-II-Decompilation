#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
gptr<void> history744()
{
    constexpr uint32_t slots[]={0x2d4818u,0x2f0e6cu,0x2d6318u,0x2feffcu,0x2f1f2cu};
    uint32_t p=load<uint32_t>(slots[GA2_DISC]);
    if(!p) {
        p=C00059(0x14u).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(gptr<void>(p));
        store<uint32_t>(slots[GA2_DISC],p);
    }
    return gptr<void>(p);
}
gptr<void> interface744(uint32_t index)
{
    const auto table=t104::handleTable();
    return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord4OrDefault(t104::interfaceMgr(),index)));
}
int32_t page744(uint32_t p,uint32_t sp,bool down)
{
    const int32_t pos=::ga2::cvtWS(::ga2::fdivS(load<float>(p+0xcc),22.0f));
    const auto list=history744();
    if(down) {
        const int32_t target=static_cast<int32_t>(static_cast<uint32_t>(pos)+20u);
        store<int32_t>(sp,target);
        if(Game_FindListNodeAtPosition_C03999(list,target,gptr<int32_t>(sp+4),gptr<int32_t>(sp)) &&
           Game_FindPrevListNodeByPosition_C04000(list,static_cast<int32_t>(load<uint32_t>(sp)+20u),sp+4,0)) {
            const int32_t index=load<int32_t>(sp+4);
            if(index<=load<int32_t>(p+0xa8)) return index;
        }
        return load<int32_t>(p+0xa8);
    }
    const auto node=Game_FindListNodeAtPosition_C03999(list,pos,gptr<int32_t>(sp),gptr<int32_t>(sp+4));
    if(!node) return 0;
    const uint32_t start=load<uint32_t>(sp+4);
    if(start==static_cast<uint32_t>(pos) && load<int32_t>(sp)<=0) return 0;
    const auto owner=history744();
    const uint32_t query=start==static_cast<uint32_t>(pos)?start-21u:start+C04015(node)-20u;
    return Game_FindListNodeByPosition_C04001(owner,static_cast<int32_t>(query),sp,0)?load<int32_t>(sp):0;
}
float advance744(float old,float step,float limit)
{
    const float v=old+step;
    return limit<v?limit:v;
}
}
// orig zettai 0x1e1a38, mugen-1 0x1fa018, mugen-2 0x1e34e0, eigou-1 0x2047c0, eigou-2 0x1fabf8; cluster C03641
// Move through the adventure log, dispatch interface actions and interpolate the history window.
void C03641(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x60u);
    for(unsigned i=0;i<7u;++i) w114::save(frame,0x10u+8u*i,16u+i);
    w114::save(frame,0x48u,31u);
    auto &fp=::ga2::g_env.ctx->f;
    store<float>(frame.addr()+0x50u,fp[20]);
    store<float>(frame.addr()+0x58u,fp[21]);
    fp[20]=dt;
    constexpr uint32_t fwSlots[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    uint32_t fw=load<uint32_t>(fwSlots[GA2_DISC]);
    if(!fw) {
        fw=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(fw));
        store<uint32_t>(fwSlots[GA2_DISC],fw);
    }
    const auto input=Common_ElementAddr50(gptr<void>(fw),0);
    const uint32_t p=self.addr;
    bool changed=false;
    switch(load<uint32_t>(p+0x4c)) {
    case 1:
        if(Game_IsWord1A8SetAndFloat1A4Negative(interface744(4)) || Game_C03296(interface744(4)))
            store<uint32_t>(p+0x4c,2u);
        break;
    case 2:
        store<uint32_t>(p+0x4c,0u);
        break;
    case 3: case 4:
        if(Game_IsWord1A8SetAndFloat1A4Negative(interface744(4))) {
            store<uint32_t>(p+0x4c,5u);
            (void)Cg_SetVisible(gptr<void>(load<uint32_t>(p+0x50)),gptr<void>(load<uint32_t>(p+0x5c)),1);
            Game_StepCgTimeFromCounters_C03654(self,1);
        } else if(load<uint32_t>(p+0x4c)==3u) store<uint32_t>(p+0x4c,4u);
        else if(Common_DispatchKeyToObjects_C00361(input,0x11)) Game_StopOrStartInterfaceCg_C03646(self,1);
        break;
    case 5: {
        if(Common_AnyChildVfn20ByIndex_C00363(input,1)) {
            if(load<int32_t>(p+0xa4)>0) {
                store<uint32_t>(p+0xa4,load<uint32_t>(p+0xa4)-1u);
                changed=true;
            }
        } else if(Common_AnyChildVfn20ByIndex_C00363(input,2)) {
            if(load<int32_t>(p+0xa4)<load<int32_t>(p+0xa8)) {
                store<uint32_t>(p+0xa4,load<uint32_t>(p+0xa4)+1u);
                changed=true;
            }
        } else {
            const bool up=Common_AnyChildSlot28_C00350(input,4)!=0;
            if(up || Common_AnyChildSlot28_C00350(input,8)) {
                const int32_t next=page744(p,frame.addr(),!up);
                changed=next!=load<int32_t>(p+0xa4);
                if(changed) store<int32_t>(p+0xa4,next);
            }
        }
        if(Common_DispatchKeyToObjects_C00361(input,0x11) || Common_DispatchKeyToObjects_C00361(input,6)) {
            Game_StopOrStartInterfaceCg_C03646(self,0);
            (void)Common_C00842(13);
        } else if(Common_DispatchKeyToObjects_C00361(input,0x12)) C03642(self);
        else if(load<uint32_t>(p+0xa4)!=load<uint32_t>(p+0x9c)-1u && Common_DispatchKeyToObjects_C00361(input,0x13)) {
            Game_BeginCgSlotChange_C01530(interface744(GA2_DISC_IS(EIGOU_1) ? 11u : 10u),0x1b,1,1);
            store<uint32_t>(p+0x4c,6u);
        }
        break;
    }
    case 6: {
        const auto target=interface744(GA2_DISC_IS(EIGOU_1) ? 11u : 10u);
        if(!Game_GetBit0OfWord1E8(target)) {
#if GA2_FAMILY_IS(A)
            const bool ready=Game_GetWord_C01540(target)==1;
#else
            const bool ready=Game_GetWord1F0(target)==1u;
#endif
            if(ready) store<uint32_t>(p+0x4c,5u);
            else {
                Game_StopOrStartInterfaceCg_C03646(self,0);
                const auto list=history744();
                C04002(list,load<int32_t>(p+0xa4));
            }
        }
        break;
    }
    default: break;
    }
    if(load<uint32_t>(p+0x4c)-5u<2u && load<float>(p+0xc4)<1.0f)
        store<float>(p+0xc4,advance744(load<float>(p+0xc4),dt*8.0f,1.0f));
    if(changed) {
        (void)Common_C00842(0);
        Game_StepHistoryCgTime_C03643(self,0);
    }
    if(load<float>(p+0xe4)<0.25f) {
        const float t=advance744(load<float>(p+0xe4),dt,0.25f);
        store<float>(p+0xe4,t);
        const float blend=Cg_SampleCurve(t*4.0f,6);
        store<float>(p+0xc8,load<float>(p+0xcc)*blend+load<float>(p+0xd0)*(1.0f-blend));
    }
    if(load<float>(p+0xe0)<0.25f) {
        const float t=advance744(load<float>(p+0xe0),dt,0.25f);
        store<float>(p+0xe0,t);
        fp[20]=1.0f;
        const float blend=Cg_SampleCurve(t*4.0f,6);
        const float inverse=1.0f-blend;
        fp[21]=blend;
        fp[20]=inverse;
        const float time=load<float>(p+0xd8)*blend+load<float>(p+0xdc)*inverse;
        store<float>(p+0xd4,time);
        (void)Cg_SetTime(time,gptr<void>(load<uint32_t>(p+0x50)),gptr<void>(load<uint32_t>(p+0x5c)));
        const float top=load<float>(p+0xbc)*blend+load<float>(p+0xc0)*inverse;
        store<float>(p+0xac,load<float>(p+0xb0)*blend+load<float>(p+0xb4)*inverse);
        store<float>(p+0xb8,32.0f<top?top:32.0f);
    }
    fp[20]=load<float>(frame.addr()+0x50u);
    fp[21]=load<float>(frame.addr()+0x58u);
}
GA2_END_DISC_NS
