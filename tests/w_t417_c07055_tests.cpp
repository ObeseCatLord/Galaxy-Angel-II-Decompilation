#include "ga2gen.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, owner=0x910000, config=0x920000, model=0x930000, child=0x940000, game=0x950000;
constexpr uint32_t handles=0x960000, slots=0x970000, generations=0x971000, node=0x980000, object=0x990000, vtable=0x9a0000;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0xd8,owner); put32(self+0xe0,config); put32(self+0x64,model); put32(self+0xe4,child);
    put32(kData_Ptr_GameSystem_t196,game); put32(game+0x54c,1); put32(game+0x448,4);
    put32(config+0x30,floatBitsOf(100.f)); put32(owner+0x168,1); put32(game+0x544,2);
    put32(child+0x234,1);
    put32(kData_Word_C00090_HandleTable_t131,handles); put32(handles+4,slots); put32(handles+8,slots+8); put32(handles+0x14,generations);
    put32(slots,node); put32(slots+4,object); put32(generations,0x40); put32(generations+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001); put32(object+8,vtable);
    put16(vtable+0x18,0x20); put32(vtable+0x1c,stubAddress(0));
}
void paused(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(self+0xb0,floatBitsOf(3.f)); put32(self+0xd4,floatBitsOf(2.f));
    invoke<&C07055>(env,guest,kAddr_C07055,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0xb0)==floatBitsOf(3.f) && get32(self+0xd4)==floatBitsOf(2.f));
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
void move(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,1); put32(self+0xd0,floatBitsOf(8.f));
    const float pos[]={1.f,2.f,3.f,1.f}, dir[]={1.f,-0.5f,0.25f}, next[]={3.f,1.f,3.5f};
    for(unsigned i=0;i<4;++i) put32(self+0xb0+4*i,floatBitsOf(pos[i]));
    for(unsigned i=0;i<3;++i) put32(self+0x90+4*i,floatBitsOf(dir[i]));
    invoke<&C07055>(env,guest,kAddr_C07055,gptr<void>(self),0.25f);
    for(unsigned i=0;i<4;++i) GA2T_CHECK(get32(self+0xc0+4*i)==floatBitsOf(pos[i]));
    for(unsigned i=0;i<3;++i) {
        GA2T_CHECK(get32(self+0xb0+4*i)==floatBitsOf(next[i]));
        GA2T_CHECK(get32(self+0xa0+4*i)==floatBitsOf(next[i]));
        GA2T_CHECK(get32(model+0x40+4*i)==floatBitsOf(next[i]));
    }
    GA2T_CHECK(get32(self+0x104)==floatBitsOf(0.25f) && get32(self+0xd4)==floatBitsOf(0.25f));
    GA2T_CHECK(get32(self+0x100)==0 && stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
void ended(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    put32(owner+0x160,1); put32(self+0x100,1); put32(self+0xd4,floatBitsOf(1.f));
    invoke<&C07055>(env,guest,kAddr_C07055,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0xd4)==floatBitsOf(1.25f));
    GA2T_CHECK(get32(object+0x3c)==2 && stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+0x20);
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW417C07055()
{
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) { paused(guest); move(guest); ended(guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW417C07055);
}
GA2_END_DISC_NS
