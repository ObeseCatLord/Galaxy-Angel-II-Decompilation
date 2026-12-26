#include "ga2gen.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, config=0x910000, matrix=0x920000, owner=0x930000, target=0x940000;
constexpr uint32_t game=0x950000, flags=0x960000, timers=0x970000, table=0x980000, slots=0x990000;
constexpr uint32_t gens=0x9a0000, node=0x9b0000, object=0x9c0000, vt=0x9d0000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t listOffset=0x904, stride=0x64, alive=0x3ec, health=0x208, radius=0x964, size=0x7c0, kind=0x14;
constexpr uint32_t mode=0x4f0, gameAlive=0x764, rate=0x2d8;
#else
constexpr uint32_t listOffset=0x804, stride=0x50, alive=0x3bc, health=0x204, radius=0x85c, size=0x6e0, kind=0x0a;
constexpr uint32_t mode=0x450, gameAlive=0x6a0, rate=0x2c4;
#endif
constexpr uint32_t list=game+listOffset+stride;
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,config); put32(config+0xc,floatBitsOf(8.f)); put32(config+0x14,15);
    put32(self+0x88,matrix); for(uint32_t i=0;i<4;++i) put32(matrix+i*0x14,floatBitsOf(1.f));
    put32(matrix+0x30,floatBitsOf(2.f)); put32(matrix+0x34,floatBitsOf(3.f)); put32(matrix+0x38,floatBitsOf(4.f));
    put32(self+0x80,owner); put32(owner+0x174,1); put32(owner+0x168,1); put32(owner+rate,floatBitsOf(1.f));
    put32(self+0x8c,flags); put32(self+0x90,timers); put32(self+0x84,floatBitsOf(2.f));
    put32(kData_Ptr_GameSystem_t196,game); put32(game+mode,4); put32(game+gameAlive,1);
    put32(game+0x17c,owner); put32(game+0x180,target); *mem(list)=0xff;
    put32(target+alive,1); put32(target+health,100); put32(target+0x168,2); put32(target+0x16c,kind);
    put32(target+size,floatBitsOf(10.f)); put32(target+radius,floatBitsOf(2.f));
    put32(target+0x190,floatBitsOf(7.f)); put32(target+0x194,floatBitsOf(3.f));
    put32(target+0x198,floatBitsOf(5.f)); put32(target+0x19c,floatBitsOf(1.f));
    put32(timers+8,floatBitsOf(1.f));
    put32(kData_Ptr_HandleTable_t104,table); put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,gens);
    put32(slots,node); put32(slots+4,object); put32(gens,0x40); put32(gens+4,0x41);
    put32(self+0x30,0x00400000); put32(node+0x30,0x00410001);
    put32(object+8,vt); put16(vt+0x18,0x20); put32(vt+0x1c,stubAddress(0));
}
void emptyOrExpired(bool guest,bool expired)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    if(expired) { put32(self+0x84,0); stubs().peekAddress=self+0x84; }
    invoke<&C03063>(env,guest,kAddr_C03063,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x68)==floatBitsOf(2.f) && get32(self+0x6c)==floatBitsOf(3.f));
    GA2T_CHECK(get32(self+0x70)==floatBitsOf(4.f) && get32(self+0x7c)==floatBitsOf(12.f));
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(expired?-0.25f:1.75f));
    GA2T_CHECK(stubs().seen.size()==(expired?1u:0u));
    if(expired && stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==object+0x20 && stubs().seen[0].peek==0);
    }
    GA2T_CHECK(!guest || env.preserved());
}
// Exercise valid, behind, out-of-range, dead, and missing targets, plus a probe with no hit.
void targetCase(bool guest,unsigned which)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return; setup(env);
    *mem(list)=2; *mem(list+1)=0xff;
    if(which==1) put32(target+0x198,floatBitsOf(3.f));
    if(which==2) put32(target+0x190,floatBitsOf(27.f));
    if(which==3) put32(target+health,0);
    if(which==4) put32(game+0x180,0);
    if(which==5) put32(flags+8,1);
    invoke<&C03063>(env,guest,kAddr_C03063,gptr<void>(self),0.25f);
    const bool selected=which==0 || which==5;
    GA2T_CHECK(get32(timers+8)==floatBitsOf(selected?0.75f:1.f));
    GA2T_CHECK(get32(flags+8)==(which==5?1u:0u));
    GA2T_CHECK(get32(self+0x84)==floatBitsOf(1.75f));
    if(which==5) {
        const uint32_t req=kStack-0x1f0u+0xc0u;
        GA2T_CHECK(get32(req)==floatBitsOf(-93.f) && get32(req+0x10)==floatBitsOf(7.f));
        GA2T_CHECK(get32(req+0x20)==15 && get32(req+0x24)==1);
        GA2T_CHECK(get32(req+0x30)==2 && get32(req+0x38)==1);
    }
    GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
}
}
#endif
int runW422C03063()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest : {false,true}) {
        emptyOrExpired(guest,false); emptyOrExpired(guest,true);
        for(unsigned which=0;which<6;++which) targetCase(guest,which);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW422C03063);
}
GA2_END_DISC_NS
