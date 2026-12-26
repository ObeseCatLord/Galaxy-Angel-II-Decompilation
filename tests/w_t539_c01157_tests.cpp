// Direct and guest-entry fixtures for C01157's C01099 tail call.
#include "ga2gen.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/types/CIdxRead.h"
#include "w_t115_support.h"
#include "w_t209_support.h"
#include "w_strtod_env.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;
constexpr uint32_t reader=0x00b00000u, data=reader+0x100u, section=reader+0x200u;
constexpr uint32_t keys=reader+0x400u, strings=reader+0x800u, self=0x00b10000u;
constexpr uint32_t bg[]{0x2dd6d0u,0x2fa140u,0x2df2d0u,0x3083b0u,0x2fb470u};

uint32_t hashKey(const char* text)
{
    uint32_t value=0u;
    while (*text) value=value*0x25u+static_cast<uint8_t>(*text++);
    return value;
}
void putString(uint32_t at,const char* text)
{
    std::memcpy(mem(at),text,std::strlen(text)+1u);
}
void setup(Env& env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    env.ctx.vu0_q=1.f;
}
void background(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env);
    putString(bg[GA2_DISC],"BG");
    putString(bg[GA2_DISC]+8u,"BASEDIR");
    putString(strings,"BG");
    putString(strings+0x20u,"BASEDIR");
    const char* values[]={"base","one","two","255,128,0","1,2,3","10,20","30,40","50,60","70,80","90,100","110,120"};
    const int32_t ids[]={-1,0,1,100,101,200,201,202,203,204,205};
    put32(reader+4u,1u); put32(reader+0xcu,data);
    put32(data+8u,section); put32(data+0xcu,keys);
    put32(data+0x10u,1u); put32(data+0x14u,11u);
    put32(section,hashKey("BG")); put32(section+4u,strings);
    for (uint32_t i=0;i<11u;++i) {
        const uint32_t key=keys+0x14u*i, value=strings+0x40u+0x20u*i;
        putString(value,values[i]);
        put32(key,i==0u?hashKey("BASEDIR"):0u);
        put32(key+4u,static_cast<uint32_t>(ids[i]));
        put32(key+8u,i==0u?strings+0x20u:strings);
        put32(key+0xcu,value);
    }
    constexpr uint32_t n1=reader+0x1000u,n2=reader+0x1100u;
    put32(kData_NodeList_7fb700,n1+0x1cu);
    put32(n1+0x1cu,n2+0x1cu); put32(n2+0x1cu,kData_NodeList_7fb700);
    putString(n1+0x34u,"one"); putString(n2+0x34u,"two");
    uint8_t* ctype=mem(kData_CtypeTable-1u);
    for (int c=9;c<=13;++c) ctype[1+c]=0x28;
    ctype[1+' ']=0x88;
    for (int c='0';c<='9';++c) ctype[1+c]=0x04;
    put32(kData_ReentVar,0x00500000u); put32(0x00500000u,0u);
    strtodenv::seedDivisionTables();

    invoke<&C01157>(env,guest,kAddr_C01157,gptr<void>(self),gptr<CIdxRead>(reader));
    GA2T_CHECK(get32(self)==n1 && get32(self+4u)==n2);
    GA2T_CHECK(get32(n1+0x18u)==1u && get32(n2+0x18u)==1u);
    const uint8_t colors[]={128,64,0,128,0,1,1,128};
    GA2T_CHECK(std::memcmp(mem(self+8u),colors,sizeof colors)==0);
    const uint32_t pairs[]={10u,20u,30u,40u,50u,60u,70u,80u,90u,100u,110u,120u};
    for (uint32_t i=0;i<(GA2_DISC_IS(EIGOU_1)?12u:6u);++i)
        GA2T_CHECK(get32(self+0x10u+4u*i)==pairs[i]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pair=0x40u, lo=0x50u, hi=0x54u;
#else
    constexpr uint32_t pair=0x28u, lo=0x38u, hi=0x3cu;
#endif
    GA2T_CHECK(get32(self+pair)==0xffffffffu && get32(self+pair+4u)==0u);
    GA2T_CHECK(get32(self+lo)==0xbf800000u && get32(self+hi)==0x3f000000u);
    GA2T_CHECK(get32(reader+4u)==1u && get32(reader+8u)==0u);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW539C01157()
{
    const int before=::ga2test::counters().failures;
    background(false);
    background(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW539C01157);
}
GA2_END_DISC_NS
