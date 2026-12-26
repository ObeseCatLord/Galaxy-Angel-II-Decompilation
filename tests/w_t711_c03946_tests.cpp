#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]={0x1f7fb0,0x211560,0x1f9a58,0x21dbf8,0x2122c0};
void checkCase(bool guest,int scenario){
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t self=0x900000,game=0x910000,record=0x920000,cmd=0x940000;
    constexpr uint32_t ramble[]={0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
    constexpr uint32_t scene[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t handles[]={0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t cameras[]={0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t list=0x930000,target=0x960000,table=0x970000,groups=0x980000,
        slots=0x990000,generations=0x9a0000,node=0x9b0000,camera=0x9c0000,owner=0x9d0000;
    put32(ramble[GA2_DISC],game);put32(game+0x14,groups);
    put32(groups,1);put32(groups+0x10,0xf);put32(groups+0x14,5);put32(groups+0x64,0x1234);
    put32(scene[GA2_DISC],record);put32(record+0x1c,target);
    put32(handles[GA2_DISC],table);put32(table+4,slots);put32(table+8,slots+8);put32(table+0x14,generations);
    put32(slots+4,node);put32(self+0x24,1);
    put32(cameras[GA2_DISC],owner);put32(owner+0xc,owner+0x20);
    put32(owner+0x20,camera);put32(camera+0x120,0xffffffff);
    put32(node+0x50,0xdeadbeef);put32(camera+0x11c,0xdeadbeef);
    put32(self+(GA2_FAMILY_IS(A)?0x7c:0x80),list);put32(list+0x1c,1);
    const uint32_t key=scenario<2?0xffffffffu-scenario:12u;
    put32(self+0x74,key);put32(self+0x78,0xabcd);put32(self+4,scenario==3?1:0);
    put32(cmd,key);put32(cmd+4,3);put32(cmd+8,scenario==3?0:1);
    const auto sp=get(env.ctx,29);
    const auto result=invoke<&C03946>(env,guest,entries[GA2_DISC],gptr<void>(self),gptr<const int32_t>(cmd));
    GA2T_CHECK(result==1&&env.preserved());
    GA2T_CHECK(get32(self+0x74)==key&&get32(self+0x78)==(scenario<2?0xabcdu:3u));
    GA2T_CHECK(get32(self+4)==(scenario==3?1u:0u));
    GA2T_CHECK(get32(groups+0x10)==(scenario<2?0xfu:1u));
    GA2T_CHECK(get32(camera+0x11c)==(scenario<2?0xdeadbeefu:0x3f800000u));
    GA2T_CHECK(get64(sp-8)==kReturn);
    for(unsigned i=0;i<3;++i)GA2T_CHECK(get64(sp-0x20+8*i)==pattern(16+i));
}
}
int runW711C03946(){
    const int before=counters().failures;
    for(bool guest:{false,true})for(int scenario=0;scenario<4;++scenario)checkCase(guest,scenario);
    return counters().failures-before;
}
GA2T_REGISTER(runW711C03946);
}
GA2_END_DISC_NS
