#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t91.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, model=0x910000, animation=0x920000, unit=0x930000;
constexpr uint32_t owner=0x940000, params=0x950000, game=0x960000, root=0x970000, sceneTable=0x980000;
constexpr uint32_t scene=0x990000, bank=0x9a0000, list=0x9b0000, empty=0x9c0000;
constexpr uint32_t handles=0x9d0000, slots=0x9e0000, gens=0x9e1000, node=0x9f0000, object=0xa00000, vt=0xa10000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t ownerState=0xb90, busy=0x398, mode=0x4f0, unitKind=0x14, sizeOff=0x7c0, listOff=0x764, sceneIndex=0x760;
#else
constexpr uint32_t ownerState=0xa90, busy=0x378, mode=0x450, unitKind=0x0a, sizeOff=0x6e0, listOff=0x684, sceneIndex=0x680;
#endif
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,animation); put32(animation,1);
    put32(self+0x68,owner); put32(self+0x6c,unit); put32(self+0x70,params);
    put32(unit+0x16c,unitKind); put32(unit+sizeOff,floatBitsOf(224.f));
    put32(unit+listOff,list); put32(list+8,empty); put32(list+0xc,empty);
    put32(unit+0x2cc,1); put32(params+0x20,12);
    put32(owner+0x168,7); put32(owner+busy,0x12345678); put32(owner+sceneIndex,0xffffffffu);
    put32(kData_Ptr_GameSystem_t196,game); put32(kData_Ptr_DrawRoot_t196,root);
    put32(root+0xc,sceneTable); put32(sceneTable,scene); put32(sceneTable+4,scene);
    put32(kData_TwoVectorObjectPtr_2ccfac_t91,bank);
    for(uint32_t i=0;i<4;++i) put32(scene+0x60+i*0x14,floatBitsOf(1.f));
    put32(kData_Ptr_HandleTable_t104,handles); put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,gens);
    put32(slots,node); put32(slots+4,object); put32(gens,0x40); put32(gens+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vt); put16(vt+0x18,0x20); put32(vt+0x1c,stubAddress(0));
}
void handshake(bool guest,uint32_t ownerMode,bool requested)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+ownerState,ownerMode); put32(self+0x90,requested?1:0); put32(self+0x94,requested?1:0);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner+0x170,4); put32(game+0x5fc,7); put32(game+0xb80,2); put32(game+0xb8c,9);
#endif
    invoke<&C03162>(env,guest,kAddr_C03162,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(owner+ownerState)==(ownerMode==0?1u:ownerMode));
    GA2T_CHECK(get32(self+0x74)==(ownerMode==3?1u:0u));
    GA2T_CHECK(get32(self+0x90)==(ownerMode==1 && requested?0u:static_cast<uint32_t>(requested)));
    GA2T_CHECK(get32(self+0x94)==(ownerMode==2 && requested?0u:static_cast<uint32_t>(requested)));
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(game+0xb80)==(ownerMode==3?18u:2u));
    GA2T_CHECK(get32(game+0xb8c)==(ownerMode==3?0u:9u));
#endif
    GA2T_CHECK(get32(owner+busy)==0x12345678 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void active(bool guest,bool smallMode,bool advance)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x74,1); put32(self+0x78,1); put32(owner+ownerState,3);
    put32(owner+0x160,advance?1:0); put32(animation+4,floatBitsOf(1.f));
    put32(game+mode,smallMode?0:1);
    const float pos[]={1.f,2.f,3.f};
    for(uint32_t i=0;i<3;++i) put32(unit+0x190+4*i,floatBitsOf(pos[i]));
    invoke<&C03162>(env,guest,kAddr_C03162,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(owner+ownerState)==4 && get32(self+0x7c)==(smallMode?0u:1u));
    if(smallMode) {
        GA2T_CHECK(get32(model+0x10)==0x3a83126e && get32(model+0x24)==0x3a83126e && get32(model+0x38)==0x3a83126e);
        GA2T_CHECK(get32(model+0x40)==0x3a83126e && get32(model+0x44)==0);
    } else {
        for(uint32_t i=0;i<3;++i) GA2T_CHECK(get32(model+0x40+4*i)==floatBitsOf(pos[i]));
        GA2T_CHECK(get32(model+0x10)==floatBitsOf(1.f) && get32(model+0x24)==floatBitsOf(1.f));
    }
    GA2T_CHECK(get32(self+0x80)==0 && get32(self+0x84)==0 && get32(self+0x88)==0);
    GA2T_CHECK(get32(animation+4)==floatBitsOf(1.f));
    GA2T_CHECK(!guest || env.preserved());
}
void damageEvent(bool guest,unsigned event)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x74,1); put32(self+0x78,1); put32(owner+ownerState,4);
    const float time[]={4.f,6.f,7.f}; put32(animation+4,floatBitsOf(time[event]));
    if(event>0) put32(self+0x80,1); if(event>1) put32(self+0x84,1);
    invoke<&C03162>(env,guest,kAddr_C03162,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x80+4*event)==1);
    for(unsigned i=event+1;i<3;++i) GA2T_CHECK(get32(self+0x80+4*i)==0);
    const uint32_t request=kStack-0x290u+(event==0?0x80u:event==1?0x110u:0x1a0u);
    GA2T_CHECK(get32(request+0x20)==4 && get32(request+0x24)==7);
    GA2T_CHECK(get32(request+0x30)==2 && get32(request+0x38)==1);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(request+0x34)==1 && get32(request+0x3c)==1);
#else
    GA2T_CHECK(get32(request+0x34)==0 && get32(request+0x3c)==0);
#endif
    GA2T_CHECK(get32(list+8)==empty && get32(list+0xc)==empty);
    GA2T_CHECK(!guest || env.preserved());
}
void expired(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0x74,1); put32(self+0x78,1); put32(owner+ownerState,3);
    put32(animation,0); put32(animation+4,floatBitsOf(1.f));
    invoke<&C03162>(env,guest,kAddr_C03162,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(owner+ownerState)==4 && get32(owner+busy)==0);
    GA2T_CHECK(get32(object+0x3c)==2 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+0x20);
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW411C03162()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) {
        for(uint32_t state=0;state<=4;++state) { handshake(guest,state,false); handshake(guest,state,true); }
        active(guest,true,false); active(guest,false,false); active(guest,false,true);
        for(unsigned i=0;i<3;++i) damageEvent(guest,i);
        expired(guest);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW411C03162);
}
GA2_END_DISC_NS
