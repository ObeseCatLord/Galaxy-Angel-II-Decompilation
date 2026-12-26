#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kObject=0x009b0000u, kHeader=0x009b1000u, kTable=0x009b2000u;
constexpr uint32_t kFunctions=0x009b2100u, kHeads=0x009b2200u, kNode=0x009b2300u, kHandler=0x009b2400u;
constexpr uint32_t kKey=0x1234u, kCount=3u;
constexpr uint32_t kEntry[]{0x21c938u,0x236330u,0x21e3e8u,0x243030u,0x2373a0u};
uint64_t seenT0,seenT1,seenT2;
uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t callbackWord;
void callbackEffect(unsigned stub,R5900Context *ctx)
{
    if (stub!=1u) return;
    seenT0=get(*ctx,8u); seenT1=get(*ctx,9u); seenT2=get(*ctx,10u);
    ::ga2::store<uint32_t>(static_cast<uint32_t>(seenT1),callbackWord);
}
void setup(bool found,uint32_t flags,uint64_t callbackResult,uint32_t count=kCount)
{
    std::memset(mem(kObject),0,0x80u);
    put32(kObject,flags); put32(kObject+0x0cu,0x009b4100u); put32(kObject+0x1cu,kHeader);
    put32(kObject+0x24u,0xaaaaaaaa); put32(kObject+0x30u,0xbbbbbbbb);
    put32(kObject+0x5cu,kKey); put32(kObject+0x60u,count); put32(kObject+0x64u,0x009b40f0u); put32(kObject+0x68u,kTable);
    put16(kHeader+0x2au,0);
    put32(kTable,kFunctions); put32(kTable+4u,1u); put32(kTable+0xcu,kHeads);
    put32(kFunctions,stubAddress(2)); put32(kFunctions+4u,stubAddress(0));
    put32(kHeads,found?kNode:0u); put32(kNode,0x77u); put32(kNode+4u,kKey); put32(kNode+8u,kHandler); put32(kNode+0xcu,0u);
    put32(kHandler,stubAddress(1)); put32(kHandler+4u,0x80001234u);
    callbackWord=0x76543210u; seenT0=seenT1=seenT2=0u;
    stubs().reset(); stubs().results[0]={0x77u}; stubs().results[1]={callbackResult}; stubs().effect=&callbackEffect;
}
void one(bool guest,bool found,uint32_t flags,uint64_t callbackResult,uint32_t count=kCount)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena(); env.prepare(); setup(found,flags,callbackResult,count);
    const uint32_t originalLocal=0x13572468u;
    put32(kStack-0x40u,originalLocal);
    const uint64_t got=invoke<&C04491>(env,guest,kEntry[GA2_DISC],gptr<void>(kObject));
    uint64_t result=found?callbackResult:0u;
    if(found&&(flags&2u)!=0u&&result==1u)result=0u;
    GA2T_CHECK(got==(result==1u?1u:0u));
    GA2T_CHECK(get32(kObject+0x0cu)==(result==1u?0x009b4100u:0x009b4100u-count*4u));
    if(found)
    {
        GA2T_CHECK(stubs().seen.size()==2u);
        if(stubs().seen.size()==2u)
        {
            const auto &cb=stubs().seen[1];
            GA2T_CHECK(cb.stub==1u&&cb.a0==kObject&&cb.a1==1u&&cb.a2==kKey&&cb.a3==count);
            GA2T_CHECK(cb.sp==kStack-0x40u-(cb.ra==0x10u?kCalloutGap:0u));
            GA2T_CHECK(seenT0==0x009b40f0u&&seenT1==kStack-0x40u&&seenT2==sx(0x80001234u));
            GA2T_CHECK(get32(kStack-0x40u)==callbackWord);
        }
        const bool ending=result==0u||result==2u||result==3u||result==4u;
        GA2T_CHECK(get32(kObject+0x5cu)==(ending?0xffffffffu:kKey));
        GA2T_CHECK(get32(kObject+0x24u)==(result==1u?0xaaaaaaaau:callbackWord));
        GA2T_CHECK(get32(kObject+0x64u)==(ending?0u:0x009b40f0u));
        GA2T_CHECK(get32(kObject)==(result==5u?flags|4u:flags));
        GA2T_CHECK(get32(kObject+0x30u)==(result==3u?0u:0xbbbbbbbb));
    }
    else
    {
        GA2T_CHECK(stubs().seen.size()==1u);
        GA2T_CHECK(get32(kObject+0x24u)==originalLocal);
        GA2T_CHECK(get32(kObject+0x5cu)==kKey&&get32(kObject+0x64u)==0x009b40f0u);
    }
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get(env.ctx,29u)==kStack);
}
void earlyAndValidate(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena(); env.prepare(); setup(true,0u,2u);
    put32(kObject+0x5cu,0xffffffffu);
    GA2T_CHECK(invoke<&C04491>(env,guest,kEntry[GA2_DISC],gptr<void>(kObject))==0u);
    GA2T_CHECK(stubs().seen.empty()&&get32(kObject+0x0cu)==0x009b4100u);
    GA2T_CHECK(!guest||env.preserved());

    clearArena(); env.prepare(); setup(true,0u,2u);
    // C04521's current==base arm stores the supplied zero word and clears state +0x30.
    put32(kObject+0x1cu,0x009b3000u); put32(kObject+4u,0x009b3000u);
    put16(0x009b3000u+0x2au,0);
    GA2T_CHECK(invoke<&C04491>(env,guest,kEntry[GA2_DISC],gptr<void>(kObject))==0u);
    GA2T_CHECK(get32(kObject+0x30u)==0u&&get32(kObject+0x24u)==0u);
    GA2T_CHECK(env.preserved());
}
}
int runW457C04491()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true})
    {
        one(guest,false,0u,0u);
        one(guest,true,0u,0u);
        one(guest,true,0u,1u);
        one(guest,true,2u,1u);
        one(guest,true,0u,3u);
        one(guest,true,0u,5u);
        one(guest,true,0u,6u);
        earlyAndValidate(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW457C04491);
}
GA2_END_DISC_NS
