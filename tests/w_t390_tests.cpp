// Synthetic model, panel, fade and unit fixtures for t390.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t314.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_n6_b.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000, data=0xa10000, manager=0xa20000, table=0xa30000,
    slots=0xa40000, generations=0xa50000, node=0xa60000;
void setup390(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void models390(bool guest)
{
    Env env; if(!env.ok) return;
    setup390(env);
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t interfaces[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    put32(handles[GA2_DISC],table); put32(interfaces[GA2_DISC],manager);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,node); put32(manager+8,1); put32(node+0x70,0);
    put32(kData_Count03359,0);
    put32(data,3); put16(data+4,0xffff); put16(data+6,0);
    put16(data+12,2); put16(data+14,0);
    put16(data+20,0); put16(data+22,0xffff);
    invoke<&C03378>(env,guest,kAddr_C03378,gptr<void>(self),gptr<void>(data));
    GA2T_CHECK(get32(self+0x94)==0 && get32(self+0x98)==0);
    GA2T_CHECK(get32(node+0x70)==0xffffffffu);
    // A valid model index allocates and inserts a node with the record's key.
    constexpr uint32_t framework=0xa70000,head=0xa71000,pool=0xa80000,source=0xa90000,
        clump=0xaa0000,descriptions=0xab0000,heap=0xb00000;
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000);
    put32(kData_Count03359,1); put32(kData_Table03359,descriptions);
    put32(descriptions+0x90,source); put32(source+4,clump);
    put32(frameworks[GA2_DISC],framework); put32(framework+0x2c,0x80000077);
    put32(framework+0x30,stubAddress(0)); stubs().results[0]={0};
    put32(self+0x4c,head); put32(head,head); put32(head+4,head);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),pool,0x400,0x80);
    put32(data,1); put16(data+4,0); put16(data+6,0); put32(data+8,0x12345678);
    invoke<&C03378>(env,guest,kAddr_C03378,gptr<void>(self),gptr<void>(data));
    const uint32_t model=get32(self+0x94);
    GA2T_CHECK(model!=0);
    if(model) {
        const uint32_t sorted=get32(model+0x68);
        GA2T_CHECK(sorted!=0 && get32(head)==sorted);
        if(sorted) GA2T_CHECK(get32(sorted+0xc)==0x12345678 && get32(sorted+0x7c)==model);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void panels390(bool guest)
{
    Env env; if(!env.ok) return;
    setup390(env);
    constexpr uint32_t count=GA2_DISC_IS(EIGOU_1)?6:4,effect=0xa70000,cg=0xa80000;
    for(uint32_t i=0;i<count;++i) put16(data+8*i+4,0xffff);
    const uint32_t entry=data+8*(count-1);
    put16(entry+4,0); *mem(entry+6)=23; *mem(entry+7)=0x1f;
    put32(self+0x48,1); put32(self+0x50+8*(count-1),effect);
    put32(effect+0x10,cg);
    invoke<&C03425>(env,guest,kAddr_C03425,gptr<void>(self),gptr<void>(data));
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(cg)==0x36 && get32(effect+0x70)==1);
#else
    GA2T_CHECK(get32(cg)==0x16 && get32(effect+0x70)==0);
#endif
    GA2T_CHECK(get32(self+0x50+8*(count-1))==effect);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if !GA2_DISC_IS(EIGOU_1)
void fade390(bool guest)
{
    Env env; if(!env.ok) return;
    setup390(env);
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
    constexpr uint32_t bgms[]{0x2b68f0,0x2d2df0,0x2b83f0,0,0x2d3e70};
    constexpr uint32_t fades[]{0x2b68f4,0x2d2df4,0x2b83f4,0,0x2d3e74};
    constexpr uint32_t framework=0xa70000,child=0xa80000,bgm=0xa90000,fade=0xaa0000;
    constexpr uint32_t timer=GA2_DISC_IS(ZETTAI)?0x4c:GA2_DISC_IS(MUGEN_2)?0x50:0x88;
    constexpr uint32_t state=GA2_FAMILY_IS(A)?0x6c:0xa4;
    constexpr uint32_t tail=GA2_DISC_IS(ZETTAI)?0x7840:GA2_DISC_IS(MUGEN_2)?0x8380:0xab80;
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,child);
    put32(bgms[GA2_DISC],bgm); put32(fades[GA2_DISC],fade); put32(bgm+tail,0xffffffffu);
    put32(self+timer,floatBitsOf(9.75f));
    invoke<&C06724>(env,guest,kAddr_C06724,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+timer)==floatBitsOf(10.f) && get32(self+state)==1);
    put32(fade+4,1);
    invoke<&C06724>(env,guest,kAddr_C06724,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+timer)==floatBitsOf(10.25f) && get32(self+state)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_FAMILY_IS(A)
void unit390(bool guest)
{
    Env env; if(!env.ok) return;
    setup390(env);
    constexpr uint32_t root=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    constexpr uint32_t global=GA2_DISC_IS(ZETTAI)?0x2b6640:0x2b8140;
    constexpr uint32_t pairs=GA2_DISC_IS(ZETTAI)?0x2ccb30:0x2ce650;
    constexpr uint32_t game=0xa70000,group=0xa80000,record=0xa90000;
    put32(root,game); put32(global,manager); put32(manager+0xc,table); put32(table,group);
    put32(game+0x448,0); put32(pairs+3*6*8,0); put32(pairs+3*6*8+4,0);
    put32(self+0x340,data); put32(self+0x344,data+8);
    put32(data,record); put32(data+4,record+0x10); put32(record,1); put32(record+0x10,3);
    invoke<&C06842>(env,guest,kAddr_C06842,gptr<void>(self),uint64_t(0));
    GA2T_CHECK(get32(self+0x340)==data && get32(self+0x344)==data+8);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW390Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        models390(guest);
#if !GA2_FAMILY_IS(A)
        panels390(guest);
#endif
#if !GA2_DISC_IS(EIGOU_1)
        fade390(guest);
#endif
#if GA2_FAMILY_IS(A)
        unit390(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW390Functions);
}
GA2_END_DISC_NS
