// C03071: owner gate, retirement countdown, and delayed retirement boundaries.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n5_d.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace salvo410 {
void updateFreeFrame(uint32_t data,uint32_t sp);
void updateVisual(uint32_t data,uint32_t sp,float dt);
}
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t task=0x900000,owner=0x910000,animator=0x920000,table=0x930000,handles=0x940000;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x1ceff8, pending=0x2e9f60, animationSet=0x2e9f70;
constexpr uint32_t invalidHandle=0x509360, handleTable=0x2d29c0, busyOffset=0x378, animatorOffset=0x684;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry=0x1d66a8, pending=0x2f8050, animationSet=0x2f8060;
constexpr uint32_t invalidHandle=0x517be8, handleTable=0x2e0a40, busyOffset=0x398, animatorOffset=0x764;
#else
constexpr uint32_t entry=0x1cfb90, pending=0x2eb010, animationSet=0x2eb020;
constexpr uint32_t invalidHandle=0x50a7e0, handleTable=0x2d3a40, busyOffset=0x378, animatorOffset=0x684;
#endif
void seed410(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(task+0x64,owner); put32(handleTable,handles);
    put32(invalidHandle,0xffffffffu); put32(task+0x140,0xffffffffu);
    put32(owner+animatorOffset,animator); vtableSlot(animator,table,0x28,-8,stubAddress(0));
    vtableSlot(animator,table,0x38,4,stubAddress(1));
}
void freeFlightLanes410() {
    Env env; if(!env.ok) return; seed410(env);
    constexpr uint32_t data=task+0x60, shot=0x960000, frame=kStack-0x400;
    constexpr uint32_t coefficients[]={0x362e9c5a,0xb94fb222,0x3c08873d,0xbe2aaaa3};
    for(uint32_t i=0;i<4;++i) put32(kData_AxlSinCoefs+4*i,coefficients[i]);
    for(uint32_t i=0;i<4;++i) put32(data+0x20+0x14*i,floatBitsOf(1.f));
    put32(data+0x28,floatBitsOf(-0.375f));
    put32(data+0xd4,floatBitsOf(1.f)); put32(data+0xdc,shot);
    put32(data+0x18,floatBitsOf(0.5f)); put32(data+0xa0,floatBitsOf(1.f));
    env.ctx.r[8]=_mm_setzero_si128();
    salvo410::updateFreeFrame(data,frame);
    uint32_t words[4];
    std::memcpy(words,&env.ctx.r[8],sizeof words);
    for(unsigned i=0;i<4;++i) GA2T_CHECK(words[i]==get32(data+0x20+4*i));
    salvo410::updateVisual(data,frame,0.25f);
    std::memcpy(words,&env.ctx.vu0_vf[6],sizeof words);
    GA2T_CHECK(words[2]==floatBitsOf(-0.375f));
    GA2T_CHECK(get32(data+0x18)==floatBitsOf(0.75f));
}
void ownerGate410(bool guest) {
    Env env; if(!env.ok) return; seed410(env);
    put32(owner+0x160,0); put32(pending,5); put32(task+0x130,floatBitsOf(0.75f));
    invoke<&C03071>(env,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(pending)==5 && get32(task+0x130)==floatBitsOf(0.75f));
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
void retire410(bool guest,uint32_t count,bool alreadySet) {
    Env env; if(!env.ok) return; seed410(env);
    put32(owner+0x160,1); put32(owner+busyOffset,0);
    put32(pending,count); put32(animationSet,alreadySet?1:0);
    invoke<&C03071>(env,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(get32(pending)==count-1 && get32(owner+busyOffset)==0);
    GA2T_CHECK(stubs().seen.size()==(alreadySet?0u:1u));
    if(stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==animator-8);
        GA2T_CHECK(stubs().seen[0].a1==6 && stubs().seen[0].a2==animator);
    }
    GA2T_CHECK(!guest || env.preserved());
}
uint64_t waitS0=0,waitS1=0,waitS2=0,waitS3=0,waitS5=0;
void captureWait410(unsigned,R5900Context *ctx) {
    waitS0=get(*ctx,16); waitS1=get(*ctx,17); waitS2=get(*ctx,18);
    waitS3=get(*ctx,19); waitS5=get(*ctx,21);
}
void waitForAnimation410(bool guest) {
    Env env; if(!env.ok) return; seed410(env);
    put32(owner+0x160,1); put32(owner+busyOffset,1); put32(task+0x12c,0);
    put32(invalidHandle+8,0xffffffffu); put32(pending+0x18,42);
    put32(task+0x78,floatBitsOf(0.75f)); put32(pending,5);
    stubs().results[1]={1}; stubs().effect=&captureWait410;
    invoke<&C03071>(env,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==animator+4 && stubs().seen[0].a1==animator);
        GA2T_CHECK(waitS0==pending+0x18 && waitS1==invalidHandle+8);
        GA2T_CHECK(waitS2==0x510000 && waitS3==0x510000 && waitS5==task+0x60);
    }
    GA2T_CHECK(get32(pending+0x18)==42 && get32(pending)==5);
    GA2T_CHECK(get32(task+0x78)==floatBitsOf(0.75f));
    GA2T_CHECK(!guest || env.preserved());
}
void waitForSharedEffect410(bool guest) {
    constexpr uint32_t slots=0x950000,generations=0x960000,node=0x970000;
    Env env; if(!env.ok) return; seed410(env);
    put32(owner+0x160,1); put32(owner+busyOffset,1); put32(task+0x12c,0);
    put32(invalidHandle+8,0x10001); put32(handles+4,slots); put32(handles+8,slots+8);
    put32(handles+0x14,generations); put32(generations+4,1); put32(slots+4,node);
    put32(task+0x78,floatBitsOf(0.75f)); put32(pending,5);
    invoke<&C03071>(env,guest,entry,gptr<void>(task),0.25f);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(get32(task+0x78)==floatBitsOf(0.75f) && get32(pending)==5);
    GA2T_CHECK(get32(invalidHandle+8)==0x10001);
    GA2T_CHECK(!guest || env.preserved());
}
// An already attached shot uses the attached unit's matrix and advances its visual.
void attachedFlight410(bool guest,bool active) {
    constexpr uint32_t attached=0x980000,target=0x990000,actor=0x9a0000;
    constexpr uint32_t actorTable=0x9b0000,shot=0x9c0000,matrix=0x9d0000;
    Env env; if(!env.ok) return; seed410(env);
    constexpr uint32_t coefficients[]={0x362e9c5a,0xb94fb222,0x3c08873d,0xbe2aaaa3};
    for(uint32_t i=0;i<4;++i) put32(kData_AxlSinCoefs+4*i,coefficients[i]);
    put32(owner+0x160,1); put32(owner+busyOffset,1); put32(pending,5);
    put32(invalidHandle+8,1); put32(task+0x140,2);
    put32(pending+8,active?1:0); // active salvo count, separate from the pending count
    put32(task+0x68,target); put32(task+0x6c,attached); put32(task+0x13c,shot);
#if GA2_DISC_IS(EIGOU_1)
    put32(target+0x3ec,1); put32(target+0x208,1);
#else
    put32(target+0x3bc,1); put32(target+0x204,1);
#endif
    put32(attached+animatorOffset,actor); vtableSlot(actor,actorTable,0x78,-4,stubAddress(2));
    stubs().results[2]={matrix};
    for(uint32_t i=0;i<4;++i) {
        put32(matrix+0x14*i,floatBitsOf(1.f));
        put32(task+0x80+0x14*i,floatBitsOf(1.f));
    }
    put32(task+0x110,floatBitsOf(1.f)); put32(task+0x114,floatBitsOf(2.f));
    put32(task+0x118,floatBitsOf(3.f)); put32(task+0x11c,floatBitsOf(1.f));
    put32(task+0x138,floatBitsOf(1.f)); put32(shot+0x1e0,0x12345678);
    invoke<&C03071>(env,guest,entry,gptr<void>(task),0.25f);
    const auto &calls=stubs().seen;
    GA2T_CHECK(calls.size()==(active?1u:2u));
    if(!active && !calls.empty()) {
        GA2T_CHECK(calls[0].stub==0 && calls[0].a0==animator-8 && calls[0].a1==6 && calls[0].a2==animator);
    }
    GA2T_CHECK(get32(animationSet)==(active?0u:1u));
    if(!calls.empty()) GA2T_CHECK(calls.back().stub==2 && calls.back().a0==actor-4 && calls.back().a1==actor);
    GA2T_CHECK(get32(task+0xb0)==floatBitsOf(1.f));
    GA2T_CHECK(get32(task+0xb4)==floatBitsOf(2.f));
    GA2T_CHECK(get32(task+0xb8)==floatBitsOf(3.f));
    GA2T_CHECK(get32(task+0xf0)==floatBitsOf(1.f));
    GA2T_CHECK(get32(shot+0x1e0)==0x12345678);
    GA2T_CHECK(get32(task+0x78)==floatBitsOf(0.25f));
    GA2T_CHECK(!guest || env.preserved());
}
void delayed410(bool guest,float start,float dt,uint32_t count,bool expires) {
    Env env; if(!env.ok) return; seed410(env);
    put32(owner+0x160,1); put32(owner+busyOffset,1);
    put32(task+0x12c,1); put32(task+0x130,floatBitsOf(start));
    put32(pending,count); put32(animationSet,1);
    invoke<&C03071>(env,guest,entry,gptr<void>(task),dt);
    GA2T_CHECK(get32(task+0x130)==floatBitsOf(start+dt));
    GA2T_CHECK(get32(pending)==(expires?count-1:count));
    GA2T_CHECK(get32(owner+busyOffset)==(expires && count<=1?0u:1u));
    GA2T_CHECK(stubs().seen.empty()); GA2T_CHECK(!guest || env.preserved());
}
}
int runW410C03071() {
    const int before=::ga2test::counters().failures;
    freeFlightLanes410();
    for(bool guest:{false,true}) {
        ownerGate410(guest); waitForAnimation410(guest); waitForSharedEffect410(guest); attachedFlight410(guest,false); attachedFlight410(guest,true);
        retire410(guest,3,false); retire410(guest,1,true);
        delayed410(guest,1.75f,0.25f,1,false);
        delayed410(guest,2.f,0.25f,2,true);
        delayed410(guest,2.f,0.25f,1,true);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW410C03071);
}
#endif
GA2_END_DISC_NS
