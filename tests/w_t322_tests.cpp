// t322: synthetic BG index data and the three discs' model/effect constructors.
#include "ga2gen.h"
#if __has_include("ga2gen_slice.h")
#include "ga2gen_slice.h"
#endif
#include "ga2/data_addr.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t199.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/types/CIdxRead.h"
#include "w_t209_support.h"
#include "w_strtod_env.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t209test;
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t reader=0x00b00000u, data=reader+0x100u, section=reader+0x200u,
                   keys=reader+0x400u, strings=reader+0x800u;
constexpr uint32_t self=0x00b10000u, source=0x00b12000u, config=0x00b14000u,
                   bank=0x00b15000u, queue=0x00b16000u;
constexpr uint32_t bg[]={0x2dd6d0u,0x2fa140u,0x2df2d0u,0x3083b0u,0x2fb470u};
constexpr uint32_t table[]={0x2ccb30u,0x2e9080u,0x2ce650u,0x2f7130u,0x2ea130u};
constexpr uint32_t banks[]={0x2ccfacu,0x2e952cu,0x2ceaccu,0x2f75dcu,0x2ea5dcu};

void reset322(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    env.ctx.vu0_q=1.f;
}

uint32_t hash322(const char *s)
{
    uint32_t h=0;
    while (*s) h=h*0x25u+static_cast<uint8_t>(*s++);
    return h;
}
void str322(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1u); }

void scene322(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset322(env);
    str322(bg[GA2_DISC],"BG");
    str322(bg[GA2_DISC]+8u,"BASEDIR");
    str322(strings,"BG");
    str322(strings+0x20u,"BASEDIR");
    const char *values[]={"base","one","two","255,128,0","1,2,3","10,20","30,40","50,60","70,80","90,100","110,120"};
    const int32_t ids[]={-1,0,1,100,101,200,201,202,203,204,205};
    put32(reader+4u,1u); put32(reader+0xcu,data);
    put32(data+8u,section); put32(data+0xcu,keys);
    put32(data+0x10u,1u); put32(data+0x14u,11u);
    put32(section,hash322("BG")); put32(section+4u,strings);
    for (uint32_t i=0;i<11u;++i)
    {
        const uint32_t k=keys+0x14u*i, v=strings+0x40u+0x20u*i;
        str322(v,values[i]);
        put32(k,i==0u?hash322("BASEDIR"):0u);
        put32(k+4u,static_cast<uint32_t>(ids[i]));
        put32(k+8u,i==0u?strings+0x20u:strings);
        put32(k+0xcu,v);
    }
    constexpr uint32_t n1=reader+0x1000u,n2=reader+0x1100u;
    put32(kData_NodeList_7fb700,n1+0x1cu);
    put32(n1+0x1cu,n2+0x1cu); put32(n2+0x1cu,kData_NodeList_7fb700);
    str322(n1+0x34u,"one"); str322(n2+0x34u,"two");
    uint8_t *ctype=mem(kData_CtypeTable-1u);
    for (int c=9;c<=13;++c) ctype[1+c]=0x28;
    ctype[1+' ']=0x88;
    for (int c='0';c<='9';++c) ctype[1+c]=0x04;
    put32(kData_ReentVar,0x00500000u); put32(0x00500000u,0u);
    strtodenv::seedDivisionTables();
    invoke<&Game_LoadSceneBackground_C01099>(env,guest,kAddr_Game_LoadSceneBackground_C01099,
                                             gptr<void>(self),gptr<::ga2::types::CIdxRead>(reader));
    GA2T_CHECK(get32(self)==n1 && get32(self+4u)==n2);
    GA2T_CHECK(get32(n1+0x18u)==1u && get32(n2+0x18u)==1u);
    const uint8_t colors[]={128,64,0,128,0,1,1,128};
    GA2T_CHECK(std::memcmp(mem(self+8u),colors,sizeof colors)==0);
    const uint32_t pairs[]={10u,20u,30u,40u,50u,60u,70u,80u,90u,100u,110u,120u};
    for (uint32_t i=0;i<(GA2_DISC_IS(EIGOU_1)?12u:6u);++i) GA2T_CHECK(get32(self+0x10u+4u*i)==pairs[i]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pair=0x40u, lo=0x50u, hi=0x54u;
#else
    constexpr uint32_t pair=0x28u, lo=0x38u, hi=0x3cu;
#endif
    GA2T_CHECK(get32(self+pair)==0xffffffffu && get32(self+pair+4u)==0u);
    GA2T_CHECK(get32(self+lo)==0xbf800000u && get32(self+hi)==0x3f000000u);
    GA2T_CHECK(get32(reader+4u)==1u && get32(reader+8u)==0u);
    if (guest) GA2T_CHECK(env.preserved());
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void seedEffects322(Env &env)
{
    reset322(env);
    seedBase();
    seedModel(0x2au*4u);
    for (uint32_t i : {0x2cu,0x31u,0x34u,0x36u}) put32(kTable+4u*i,kDesc);
    put32(kData_ListOwner_t199,kSystem);
    put32(kSystem+0xcu,queue); put32(queue,0u);
    put32(kOwner+0x450u,0u); put32(kOwner+0x4f0u,0u);
    put32(banks[GA2_DISC],bank);
    put32(config+4u,kMatrix);
    for (uint32_t i=0;i<16u;++i)
        putF(kMatrix+4u*i,i==0u?2.f:i==5u?3.f:i==10u?4.f:i==15u?1.f:0.f);
    putF(kMatrix+0x30u,10.f); putF(kMatrix+0x34u,20.f); putF(kMatrix+0x38u,30.f);
    putF(source+0x18u,2.f); putF(source+0x1cu,4.f);
    put32(kData_RandomIndex,0u);
    // The guest divisor is one float below 2^31. The transformed Y value is 3 * 2^-22.
    put32(kData_RandomState+4u,0u); put32(kData_RandomState+8u,0x80000000u);
    // Queue entries are disabled; the voice bank has an empty range.
    for (uint32_t group : {9u,11u}) std::memset(mem(table[GA2_DISC]+48u*group),0,48u);
}
uint32_t objectFor322(uint32_t valueOffset)
{
    uint32_t node=get32(kSentinel+4u);
    for (unsigned n=0;n<4u && node!=kSentinel && node!=0u;++n)
    {
        const uint32_t rec=get32(node+8u), obj=get32(rec+0x24u);
        if (get32(obj+valueOffset)==source) return obj;
        node=get32(node+4u);
    }
    return 0u;
}
void effects322(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    for (unsigned which=0;which<8u;++which)
    {
        seedEffects322(env);
        if (which==7u) { putF(source+0x14u,2.f); putF(source+0x18u,5.f); }
        const uint32_t first=GA2_DISC_IS(EIGOU_1)?0x3du:0x33u;
        // Default, each explicit jump, and an out-of-range type.
        const uint32_t types[]={first,first+1u,first+2u,first+3u,first+4u,first+5u,0xffffffffu,first};
        put32(self+0x168u,types[which]);
        if (which<7u)
            invoke<&Game_CreateRandomPointModel_C02158>(env,guest,kAddr_Game_CreateRandomPointModel_C02158,
                                                        gptr<void>(self),gptr<void>(config),gptr<void>(source));
        else
            invoke<&Game_CreateRandomPointVector_C02153>(env,guest,kAddr_Game_CreateRandomPointVector_C02153,
                                                         gptr<void>(self),gptr<void>(config),gptr<void>(source));
        GA2T_CHECK(get32(kData_RandomIndex)==2u);
        GA2T_CHECK(get32(kData_Word_ObjSerial_t209)==43u);
        const uint32_t obj=objectFor322(which==7u?0x64u:0x68u);
        GA2T_CHECK(obj!=0u);
        if (obj)
        {
            if (which==7u)
            {
                GA2T_CHECK(get32(obj+0x90u)==self);
                GA2T_CHECK(get32(obj+0x80u)==floatBitsOf(-4.f));
                GA2T_CHECK(get32(obj+0x84u)==0x35400000u);
                GA2T_CHECK(get32(obj+0x88u)==floatBitsOf(8.f));
            }
            else
            {
                GA2T_CHECK(get32(obj+0x94u)==self);
                GA2T_CHECK((get32(obj+0x64u)!=0u)==(which==3u));
                const uint32_t lastRecord=get32(get32(kSentinel+4u)+8u);
                const uint32_t lastObject=get32(lastRecord+0x24u);
                GA2T_CHECK((lastObject!=obj)==(which==3u));
                GA2T_CHECK(get32(obj+0x84u)==floatBitsOf(-4.f));
                GA2T_CHECK(get32(obj+0x88u)==0x35400000u);
                GA2T_CHECK(get32(obj+0x8cu)==floatBitsOf(8.f));
            }
        }
        if (guest) GA2T_CHECK(env.preserved());
    }
    for (unsigned which=0;which<2u;++which)
    {
        seedEffects322(env);
        putF(source+(which==0u?0x14u:0xcu),2.f);
        if (which==0u)
            invoke<&Game_CreateMatrixAndSprite_C02154>(env,guest,kAddr_Game_CreateMatrixAndSprite_C02154,
                                                       gptr<void>(self),gptr<void>(config),gptr<void>(source));
        else
            invoke<&Game_CreateOwnedAndSprite_C02159>(env,guest,kAddr_Game_CreateOwnedAndSprite_C02159,
                                                       gptr<void>(self),gptr<void>(config),gptr<void>(source));
        GA2T_CHECK(get32(kData_Word_ObjSerial_t209)==43u);
        const uint32_t obj=objectFor322(0x64u);
        GA2T_CHECK(obj!=0u);
        if (obj)
        {
            GA2T_CHECK(get32(obj+0x80u)==self);
            GA2T_CHECK(get32(obj+0x88u)==kMatrix);
            GA2T_CHECK(get32(obj+0x68u)==floatBitsOf(10.f));
            GA2T_CHECK(get32(obj+0x7cu)==floatBitsOf(38.f));
        }
        if (guest) GA2T_CHECK(env.preserved());
    }
    // A successful forward-facing spawn clears the delta register before the cooldown update.
    seedEffects322(env);
    constexpr uint32_t targetUnit=0x00b18000u;
    putF(targetUnit+0x190u,10.f); putF(targetUnit+0x194u,20.f); putF(targetUnit+0x198u,34.f);
    putF(config+0x10u,0.f);
    putF(source+8u,2.f); putF(source+0xcu,9.f); putF(source+0x10u,3.f);
    invoke<&C02163>(env,guest,kAddr_C02163,gptr<void>(self),gptr<void>(targetUnit),
                    gptr<void>(config),gptr<void>(source),5.f,0.25f);
    GA2T_CHECK(get32(kData_Word_ObjSerial_t209)==43u);
    GA2T_CHECK(get32(config+0x10u)==floatBitsOf(2.f));
    if (guest) GA2T_CHECK(env.preserved());
}
#endif
}
int runW322()
{
    scene322(false); scene322(true);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    effects322(false); effects322(true);
#endif
    return 0;
}
GA2T_REGISTER(runW322);
}
GA2_END_DISC_NS
