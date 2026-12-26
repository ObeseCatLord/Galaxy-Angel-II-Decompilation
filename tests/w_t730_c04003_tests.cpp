#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void checkCase(bool guest,int scenario)
{
    Env env;GA2T_CHECK(env.ok);if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t entries[]={0x1fb768u,0x214d18u,0x1fd210u,0x221690u,0x215a78u};
    constexpr uint32_t self=0x900000u,list=0x910000u,node=0x920000u,child=0x930000u;
    constexpr uint32_t tables[]={0x2e5f88u,0x303718u,0x2e7c28u,0x311f58u,0x304b98u};
    std::memset(mem(tables[GA2_DISC]),0,88u);
    put32(self+4u,list);put32(self+12u,scenario==4?17u:0u);
    put32(list+16u,node);put32(list+20u,node);put32(list+24u,scenario==0?0u:1u);
    put32(node,list+16u);put16(node+10u,scenario==5?0xffffu:3u);
    put16(node+8u,scenario>=2?2u:0u);
    put32(node+16u,scenario==2?node+16u:child);
    put32(child,node+16u);put16(child+10u,3u);
    invoke<&C04003>(env,guest,entries[GA2_DISC],gptr<void>(self),int64_t(1));
    GA2T_CHECK(get32(self+12u)==0u);
    GA2T_CHECK(get32(node+16u)==(scenario==2?node+16u:child));
    for(unsigned i=0;i<4u;++i)GA2T_CHECK(get64(kStack-48u+i*8u)==pattern(16u+i));
    GA2T_CHECK(get64(kStack-16u)==kReturn && env.preserved());
}
}
int runW730C04003(){
    const int before=counters().failures;
    for(bool guest:{false,true})for(int scenario=0;scenario<6;++scenario)checkCase(guest,scenario);
    return counters().failures-before;
}
GA2T_REGISTER(runW730C04003);
}
GA2_END_DISC_NS
