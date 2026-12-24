#include "ga2gen.h"
#include "ga2/data_addr_wave_t91.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t command=0x900000, reader=0x910000, bytes=0x920000, game=0x930000;
constexpr uint32_t unit=0x940000, context=0x950000, gameSlot=0x2f7070;
void setup410(Env &env,uint8_t operation,uint8_t operand)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(command,reader); put32(reader+4,bytes); put32(reader+8,bytes);
    *mem(bytes+2)=operation; *mem(bytes+3)=operand;
    put32(gameSlot,game); put32(game+0x178,unit); put32(unit+0x170,0x3d);
}
void subOperation410(bool guest,uint8_t sub,float position)
{
    Env env; if(!env.ok) return;
    setup410(env,0,sub);
    put32(unit+0x190,floatBitsOf(position)); put32(unit+0x760,0xffffffffu);
    put32(unit+0x23c,9); put32(unit+0x3bc,9); put32(unit+0x3ac,9);
    put32(unit+0x1c0,9); put32(unit+0x1c4,9); put32(unit+0x1c8,9);
    put32(unit+0x2cc,9); put32(unit+0x22c,9);
    const uint64_t result=invoke<&C02810>(env,guest,0x1c4fc8,gptr<void>(command),gptr<void>(context),0.25f);
    GA2T_CHECK(result==0);
    if(sub==0) {
        GA2T_CHECK(*mem(game+0xb85)==2 && get32(unit+0x23c)==1 && get32(unit+0x3bc)==1);
        GA2T_CHECK(get32(unit+0x3ac)==1 && get32(unit+0x2cc)==0 && get32(unit+0x22c)==0);
        GA2T_CHECK(get32(unit+0x1c0)==0 && get32(unit+0x1c4)==0 && get32(unit+0x1c8)==0);
    } else if(sub==1) {
        const uint32_t near=position<=5.f?0u:0x3f800000u;
        GA2T_CHECK(get32(unit+0x370)==0 && get32(unit+0x374)==0 && get32(unit+0x378)==0);
        GA2T_CHECK(get32(unit+0x1c0)==near && get32(unit+0x1c4)==near && get32(unit+0x1c8)==near);
        GA2T_CHECK(get32(unit+0x3ac)==(near?1u:0u));
        GA2T_CHECK(get32(unit+0x23c)==1 && get32(unit+0x3bc)==1 && get32(unit+0x22c)==1);
    } else if(sub==2) {
        GA2T_CHECK(get32(unit+0x23c)==0 && get32(unit+0x3ac)==1 && get32(unit+0x3bc)==0);
        GA2T_CHECK(get32(unit+0x1c0)==0 && get32(unit+0x1c4)==0 && get32(unit+0x1c8)==0);
    } else if(sub==3) {
        GA2T_CHECK(get32(unit+0x23c)==0 && get32(unit+0x3ac)==0);
        GA2T_CHECK(get32(unit+0x3bc)==9 && get32(unit+0x1c0)==9);
    } else if(sub==4) GA2T_CHECK(*mem(game+0xb85)==4 && get32(unit+0x23c)==9);
    GA2T_CHECK(!guest || env.preserved());
}
void waitOperation410(bool guest,uint8_t operand,uint32_t counter)
{
    Env env; if(!env.ok) return;
    setup410(env,6,operand);
    put32(context+0xe0,counter); put32(bytes+4,0x40); put32(reader+0x10,0xdeadbeef);
    const uint64_t result=invoke<&C02810>(env,guest,0x1c4fc8,gptr<void>(command),gptr<void>(context),0.25f);
    GA2T_CHECK(result==0);
    if(operand==0xff) GA2T_CHECK(get32(context+0xe0)==0 && get32(reader+8)==bytes);
    else if(operand==counter) GA2T_CHECK(get32(reader+8)==bytes+0x40 && get32(reader+0x10)==0);
    else GA2T_CHECK(get32(reader+8)==bytes && get32(reader+0x10)==0xdeadbeef);
    GA2T_CHECK(!guest || env.preserved());
}
void cleanup410(bool guest)
{
    Env env; if(!env.ok) return;
    setup410(env,2,0);
    constexpr uint32_t table=0x960000, sentinel=0x1234abcd;
    put32(0x2e0a40,table); put32(0x517b70,sentinel);
    put32(game+0xb8c,0); put32(unit+0x228,77);
    put32(bytes+4,0x40); put32(reader+0x10,7);
    for(uint32_t i=0;i<12;++i) put32(context+0xb0+4*i,0);
    const uint64_t result=invoke<&C02810>(env,guest,0x1c4fc8,gptr<void>(command),gptr<void>(context),0.25f);
    GA2T_CHECK(result==0 && get32(unit+0x228)==0);
    for(uint32_t i=0;i<12;++i) GA2T_CHECK(get32(context+0xb0+4*i)==sentinel);
    GA2T_CHECK(get32(reader+8)==bytes+0x40 && get32(reader+0x10)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void stableMask410(bool guest)
{
    Env env; if(!env.ok) return;
    setup410(env,30,0);
    put32(game+0x178+4*0x23,unit); put32(unit+0x3ec,1); put32(unit+0x208,10);
    put32(unit+0x958,0x12345678); put32(context+0xb0,0xabcdef01); put32(context+0xe0,1);
    const uint64_t result=invoke<&C02810>(env,guest,0x1c4fc8,gptr<void>(command),gptr<void>(context),0.25f);
    GA2T_CHECK(result==0 && get32(context+0xe0)==1 && get32(context+0xb0)==0xabcdef01);
    GA2T_CHECK(get32(unit+0x958)==0x12345678 && get32(reader+8)==bytes);
    GA2T_CHECK(!guest || env.preserved());
}
// The old mask changes while an active unit already has a resolvable effect.
// The original queues that effect too (1c6174 -> 1c6264), then clears the slot.
void changedMask410(bool guest,uint32_t activeIndex,uint32_t oldMask)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    setup410(env,30,0);
    constexpr uint32_t table=0x960000, slots=0x970000, generations=0x971000;
    constexpr uint32_t units=0x980000, nodes=0x990000, objects=0x9a0000;
    constexpr uint32_t vtable=0x9b0000, bank=0x9c0000, sentinel=0x1234abcdu;
    put32(0x2e0a40,table); put32(0x517b70,sentinel);
    put32(kData_TwoVectorObjectPtr_2ccfac_t91,bank);
    put32(table+4,slots); put32(table+8,slots+44); put32(table+0x14,generations);
    put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
    for(uint32_t i=0;i<5;++i) {
        const uint32_t u=units+0x1000*i, n=nodes+0x100*i, obj=objects+0x100*i;
        put32(game+0x178+4*(0x23+i),u);
        put32(u+0x3ec,i==activeIndex?1u:0u); put32(u+0x208,i==activeIndex?10u:0u);
        put32(u+0x958,((0x40+i)<<16)|i);
        put32(slots+4*i,n); put32(generations+4*i,0x40+i);
        put32(slots+4*(5+i),obj); put32(generations+4*(5+i),0x45+i);
        put32(n+0x30,((0x45+i)<<16)|(5+i));
        put32(obj+8,vtable);
    }
    put32(slots+40,context); put32(generations+40,0x4a);
    put32(context+0xb0,0x004a000a); put32(context+0xe0,oldMask);
    stubs().peekAddress=units+0x1000*activeIndex+0x958;
    const uint64_t result=invoke<&C02810>(env,guest,0x1c4fc8,gptr<void>(command),gptr<void>(context),0.25f);
    GA2T_CHECK(result==0 && get32(context+0xe0)==(1u<<activeIndex));
    GA2T_CHECK(get32(context+0xb0)==0x004a000a && get32(reader+8)==bytes);
    for(uint32_t i=0;i<5;++i) {
        GA2T_CHECK(get32(units+0x1000*i+0x958)==sentinel);
        GA2T_CHECK(get32(objects+0x100*i+0x3c)==2);
    }
    GA2T_CHECK(get32(table+0x1438)==5 && stubs().seen.size()==5);
    if(stubs().seen.size()==5) {
        for(uint32_t i=0;i<5;++i) GA2T_CHECK(stubs().seen[i].a0==objects+0x100*i+0x20);
        GA2T_CHECK(stubs().seen[activeIndex].peek==(((0x40+activeIndex)<<16)|activeIndex));
        if(activeIndex+1<5) GA2T_CHECK(stubs().seen[activeIndex+1].peek==sentinel);
    }
    GA2T_CHECK(!guest || env.preserved());
}
void ignoredOperation410(bool guest)
{
    Env env; if(!env.ok) return;
    setup410(env,31,0); put32(unit+0x23c,55);
    const uint64_t result=invoke<&C02810>(env,guest,0x1c4fc8,gptr<void>(command),gptr<void>(context),0.25f);
    GA2T_CHECK(result==0 && get32(unit+0x23c)==55 && get32(reader+8)==bytes);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW410C02810()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        subOperation410(guest,0,0.f); subOperation410(guest,1,5.f); subOperation410(guest,1,6.f);
        subOperation410(guest,2,0.f); subOperation410(guest,3,0.f); subOperation410(guest,4,0.f);
        waitOperation410(guest,0xff,7); waitOperation410(guest,7,7); waitOperation410(guest,6,7);
        cleanup410(guest); stableMask410(guest);
        changedMask410(guest,0,3); changedMask410(guest,3,1);
        ignoredOperation410(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW410C02810);
}
#endif
GA2_END_DISC_NS
