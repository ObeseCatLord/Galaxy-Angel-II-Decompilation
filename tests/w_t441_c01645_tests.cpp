#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, framework=0x910000u, children=0x920000u, child=0x930000u;
constexpr uint32_t manager=0x940000u, childList=0x950000u, streamState=0x960000u, streamTable=0x970000u;
constexpr uint32_t streamPos=0x980000u, scene=0x990000u, camera=0x9a0000u, event=0x9b0000u;
constexpr uint32_t program=0x9c0000u, vt=0x9e0000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t frameworkSlot=0x2d3be4,managerSlot=0x2b6640,sceneSlot=0x2cca6c,eventSlot=0x2cca70;
constexpr uint32_t currentOff=0x448,previousOff=0x44c,lastOff=0x450,stateOff=0x454,resultOff=0x16c;
constexpr uint32_t activeOff=0x5f8,programOff=0x65c,mulOutOff=0x4c0,buildOutOff=0x460;
constexpr uint32_t projectionA=0x2cf020,projectionB=0x2cefe0;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t frameworkSlot=0x2f01e4,managerSlot=0x2d2b40,sceneSlot=0x2e8fbc,eventSlot=0x2e8fc0;
constexpr uint32_t currentOff=0x450,previousOff=0x454,lastOff=0x458,stateOff=0x45c,resultOff=0x170;
constexpr uint32_t activeOff=0xa84,programOff=0xafc,mulOutOff=0x4d0,buildOutOff=0x470;
constexpr uint32_t projectionA=0x2eb620,projectionB=0x2eb5e0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t frameworkSlot=0x2d56e4,managerSlot=0x2b8140,sceneSlot=0x2ce58c,eventSlot=0x2ce590;
constexpr uint32_t currentOff=0x448,previousOff=0x44c,lastOff=0x450,stateOff=0x454,resultOff=0x16c;
constexpr uint32_t activeOff=0x5f8,programOff=0x65c,mulOutOff=0x4c0,buildOutOff=0x460;
constexpr uint32_t projectionA=0x2d0b20,projectionB=0x2d0ae0;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t frameworkSlot=0x2fe2e4,managerSlot=0x2e0bc0,sceneSlot=0x2f7070,eventSlot=0x2f7074;
constexpr uint32_t currentOff=0x4f0,previousOff=0x4f4,lastOff=0x4f8,stateOff=0x4fc,resultOff=0x170;
constexpr uint32_t activeOff=0xb90,programOff=0xc68,mulOutOff=0x570,buildOutOff=0x510;
constexpr uint32_t projectionA=0x2f9720,projectionB=0x2f96e0;
#else
constexpr uint32_t frameworkSlot=0x2f12a4,managerSlot=0x2d3bc0,sceneSlot=0x2ea06c,eventSlot=0x2ea070;
constexpr uint32_t currentOff=0x450,previousOff=0x454,lastOff=0x458,stateOff=0x45c,resultOff=0x170;
constexpr uint32_t activeOff=0xa84,programOff=0xafc,mulOutOff=0x4d0,buildOutOff=0x470;
constexpr uint32_t projectionA=0x2ec6e0,projectionB=0x2ec6a0;
#endif

void identity(uint32_t p)
{
    for(uint32_t i=0;i<16u;++i) put32(p+4u*i,0u);
    put32(p,floatBitsOf(1.f)); put32(p+0x14u,floatBitsOf(1.f));
    put32(p+0x28u,floatBitsOf(1.f)); put32(p+0x3cu,floatBitsOf(1.f));
}
void seedWorld(uint32_t initialState,bool opcodeChild,bool opcodeReturnsZero)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(frameworkSlot,framework); put32(framework+0x24u,children);
    put32(children+0x40u,opcodeChild?0u:1u);
    put32(managerSlot,manager); put32(manager+0xcu,childList);
    put32(childList,0u); put32(childList+8u,camera); put32(childList+0x10u,0u);
    put32(childList+0x18u,0xffffffffu);
    put32(streamState,streamTable); put32(streamState+8u,streamPos); put32(streamState+0xcu,opcodeReturnsZero?1u:0u);
    put32(streamState+0x10u,0u); mem(streamPos)[0]=0u; mem(streamPos+1u)[0]=1u;
    put32(streamTable,stubAddress(0));
    if(opcodeReturnsZero) stubs().results[0]={1u};
    if(opcodeChild) {
        put32(children,child); put32(child,vt);
        put16(vt+0x10u,4u); put32(vt+0x14u,stubAddress(1));
        stubs().results[0]={1u}; stubs().results[1]={1u};
    }
    put32(sceneSlot,scene); put32(scene+currentOff,2u);
    put32(childList+8u,camera);
    put32(camera+0xbcu,floatBitsOf(1.5f)); put32(camera+0xc0u,floatBitsOf(2.f));
    put32(camera+0xc4u,floatBitsOf(4.f)); put32(camera+0xacu,floatBitsOf(0.75f));
    put32(camera+0xb0u,floatBitsOf(0.25f));
    identity(projectionA); identity(projectionB);
    put32(eventSlot,event); put32(event+0x14u,4u); put32(event+0x18u,1u);
    put32(event+0x30u,floatBitsOf(0.25f));
    put32(self+stateOff,initialState); put32(self+currentOff,4u);
    put32(self+previousOff,3u); put32(self+lastOff,5u); put32(self+resultOff,0u);
    put32(self+activeOff,0u); put32(self+programOff,program);
    put32(program,streamState); put32(streamState+4u,1u);
    if(initialState==0u) stubs().results[0]={2u};
}
void one(bool guest,uint32_t initialState,bool opcodeChild,bool opcodeReturnsZero=false)
{
    Env env; if(!env.ok) return;
    seedWorld(initialState,opcodeChild,opcodeReturnsZero);
    env.prepare(); stubs().seen.clear();
    invoke<&C01645>(env,guest,kAddr_C01645,gptr<void>(self),0.25f);
    if(initialState<=1u) GA2T_CHECK(get32(streamState+8u)==streamPos+1u);
    if(initialState==1u) GA2T_CHECK(get32(streamState+0xcu)==1u);
    if(initialState==0u) {
        GA2T_CHECK(get32(self+lastOff)==4u && get32(self+currentOff)==4u && get32(self+previousOff)==4u);
        GA2T_CHECK(get32(streamState+0xcu)==2u && get32(self+stateOff)==2u);
        GA2T_CHECK(stubs().seen.size()==1u);
        if(stubs().seen.size()==1u)
            GA2T_CHECK(stubs().seen[0].a0==program && stubs().seen[0].a1==program);
    } else if(initialState==1u && opcodeChild) {
        GA2T_CHECK(get32(self+stateOff)==2u);
        GA2T_CHECK(stubs().seen.size()==2u);
        if(stubs().seen.size()==2u) {
            GA2T_CHECK(stubs().seen[0].stub==0u && stubs().seen[0].a0==program);
            GA2T_CHECK(stubs().seen[0].a1==program && stubs().seen[0].f12==floatBitsOf(0.25f));
            GA2T_CHECK(stubs().seen[1].stub==1u && stubs().seen[1].a0==child+4u);
            GA2T_CHECK(stubs().seen[1].a1==0x800u);
        }
    } else if(initialState==1u && opcodeReturnsZero) {
        GA2T_CHECK(get32(self+stateOff)==1u && stubs().seen.size()==1u);
        if(stubs().seen.size()==1u) {
            GA2T_CHECK(stubs().seen[0].stub==0u && stubs().seen[0].a0==program);
            GA2T_CHECK(stubs().seen[0].a1==program && stubs().seen[0].f12==floatBitsOf(0.25f));
        }
    } else if(initialState==2u) {
        GA2T_CHECK(get32(self+resultOff)==2u && get32(self+activeOff)==1u);
        GA2T_CHECK(get32(self+previousOff)==0u && get32(self+stateOff)==0u);
    } else {
        GA2T_CHECK(get32(self+stateOff)==initialState);
    }
    GA2T_CHECK(get32(self+buildOutOff+0x48u)==floatBitsOf(1.f));
    GA2T_CHECK(get32(self+buildOutOff+0x58u)==floatBitsOf(-1.f));
    GA2T_CHECK(get32(self+buildOutOff+0x5cu)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(self+mulOutOff)==floatBitsOf(1.f));
    GA2T_CHECK(get32(event+0x30u)==floatBitsOf(0.5f));
    GA2T_CHECK(env.preserved());
}
}
int runW441C01645()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        one(guest,0u,false); one(guest,1u,true,true); one(guest,1u,false,true); one(guest,2u,false);
        one(guest,3u,false); one(guest,0xffffffffu,false);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW441C01645);
}
GA2_END_DISC_NS
