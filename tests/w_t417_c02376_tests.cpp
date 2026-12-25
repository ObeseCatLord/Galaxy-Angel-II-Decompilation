#include "ga2gen.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, owner=0x910000, target=0x920000, config=0x930000, game=0x940000;
constexpr uint32_t root=0x950000, table=0x960000, scene=0x970000;
constexpr uint32_t handles=0x980000, slots=0x990000, generations=0x991000, node=0x9a0000, object=0x9b0000, vtable=0x9c0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0xf0,owner); put32(self+0xf4,target); put32(self+0x64,config);
    put32(kData_Ptr_ModelOwner_t197,game); put32(kData_Ptr_ModelSystem_t197,root);
    put32(root+0xc,table); put32(table+16,scene);
    for(unsigned i=0;i<4;++i) put32(scene+0x60+0x14*i,floatBitsOf(1.f));
#if GA2_DISC_IS(EIGOU_1)
    put32(game+0x4f0,4);
#else
    put32(game+0x450,4);
#endif
    put32(owner+0x168,1); put32(game+0x17c,owner);
    put32(self+0xec,floatBitsOf(5.f)); put32(self+0xe8,floatBitsOf(2.f));
    put32(kData_Word_C00090_HandleTable_t131,handles); put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001); put32(object+8,vtable);
    put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
}
void move(bool guest,bool camera)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    const float position[]={1.f,2.f,3.f,1.f}, velocity[]={2.f,-2.f,0.f};
    for(unsigned i=0;i<4;++i) put32(self+0x70+4*i,floatBitsOf(position[i]));
    for(unsigned i=0;i<3;++i) put32(self+0xd0+4*i,floatBitsOf(velocity[i]));
    put32(target+0x190,floatBitsOf(11.f)); put32(target+0x194,floatBitsOf(1.f)); put32(target+0x198,floatBitsOf(3.f));
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t settings=config+(camera?0x34:0xc);
#else
    const uint32_t settings=config+(camera?0x30:0xc);
#endif
    put32(settings+0x18,floatBitsOf(2.f)); put32(settings+0x1c,floatBitsOf(4.f));
    invoke<&C02376>(env,guest,kAddr_C02376,gptr<void>(self),uint64_t(camera),0.25f);
    const float expectedPosition[]={1.5f,1.5f,3.f};
    const float expectedAcceleration[]={camera?-2.f:4.f,-4.f,camera?4.f:-2.f};
    const float expectedVelocity[]={camera?1.5f:3.f,-3.f,camera?1.f:-0.5f};
    for(unsigned i=0;i<3;++i) {
        GA2T_CHECK(get32(self+0xc4+4*i)==floatBitsOf(position[i]));
        GA2T_CHECK(get32(self+0x70+4*i)==floatBitsOf(expectedPosition[i]));
        GA2T_CHECK(get32(self+0xb0+4*i)==floatBitsOf(expectedPosition[i]));
        GA2T_CHECK(get32(self+0xdc+4*i)==floatBitsOf(expectedAcceleration[i]));
        GA2T_CHECK(get32(self+0xd0+4*i)==floatBitsOf(expectedVelocity[i]));
    }
    GA2T_CHECK(get32(self+0xe8)==floatBitsOf(1.75f) && get32(self+0xfc)==0);
    GA2T_CHECK(get32(self+0xc0)==floatBitsOf(1.f) && get32(self+0xf8)==0x3f860a91u);
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void fading(bool guest,uint32_t state,bool expire)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xfc,state); put32(self+0xec,floatBitsOf(3.f));
    put32(self+0xe8,floatBitsOf(expire?0.125f:2.f));
    put32(self+0xf8,floatBitsOf(7.f)); put32(self+0xc0,floatBitsOf(2.f));
    invoke<&C02376>(env,guest,kAddr_C02376,gptr<void>(self),uint64_t(0),0.25f);
    GA2T_CHECK(get32(self+0xe8)==floatBitsOf(expire?-0.125f:1.75f) && get32(self+0xfc)==state);
    if(state==1 && !expire) GA2T_CHECK(get32(self+0xf8)==0 && get32(self+0xc0)==floatBitsOf(5.f));
    if(state==2 && expire) {
        GA2T_CHECK(get32(object+0x3c)==2 && stubs().seen.size()==1);
        if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+0x20);
    } else GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW417C02376()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) {
        move(guest,false); move(guest,true);
        fading(guest,1,false); fading(guest,2,false); fading(guest,2,true);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW417C02376);
}
GA2_END_DISC_NS
