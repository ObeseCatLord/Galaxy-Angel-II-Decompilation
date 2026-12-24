// Synthetic checks of C03099 through its registered entry point.
#include "ga2gen.h"
#include "w_t115_support.h"


#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000,model=0x910000,record=0x920000,animation=0x9c0000;
constexpr uint32_t entry[]{0,0x1d3aa8,0,0x1db270,0x1d4640};
constexpr uint32_t params=0x930000,matrix=0x940000,game=0x950000;
constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t modeOffset=GA2_DISC_IS(EIGOU_1)?0x4f0:0x450;
void launch410(bool guest,uint32_t mode,float progress,float delta)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(games[GA2_DISC],game); put32(game+modeOffset,mode);
    put32(self+0x64,model); put32(model+4,animation); put32(self+0x140,record);
    put32(record+0x30,params); put32(params+8,matrix); put32(params+0x34,floatBitsOf(100.f));
    for(uint32_t i=0;i<4;++i) put32(matrix+i*0x14,floatBitsOf(1.f));
    put32(matrix+0x30,floatBitsOf(1000.f)); put32(matrix+0x34,floatBitsOf(2000.f));
    put32(matrix+0x38,floatBitsOf(3000.f));
    put32(self+0x68,floatBitsOf(progress)); put32(self+0x104,0);
    env.prepare();
    invoke<&C03099>(env,guest,entry[GA2_DISC],delta,gptr<void>(self));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(record+0x24)==floatBitsOf(delta));
    const float updated=progress+delta<1.f?progress+delta:1.f;
    GA2T_CHECK(get32(self+0x68)==floatBitsOf(updated));
    GA2T_CHECK(get32(self+0x104)==(updated>=1.f?1u:0u));
    GA2T_CHECK(get32(self+0x114)==mode);
    GA2T_CHECK(get32(record)==floatBitsOf(1000.f));
    GA2T_CHECK(get32(record+4)==floatBitsOf(2000.f));
    GA2T_CHECK(get32(record+8)==floatBitsOf(3000.f));
    if(mode==0) {
        const float factor=floatOf(0x3a83126e);
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(1000.f*factor));
        GA2T_CHECK(get32(model+0x44)==0);
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(3000.f*factor));
    } else {
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(1000.f));
        GA2T_CHECK(get32(model+0x44)==floatBitsOf(2000.f));
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(3000.f));
    }
    if(updated>=1.f) {
        GA2T_CHECK(get32(self+0x80)==floatBitsOf(1.f));
        GA2T_CHECK(get32(self+0x94)==floatBitsOf(1.f));
        GA2T_CHECK(get32(self+0xa8)==floatBitsOf(1.f));
        GA2T_CHECK(get32(self+0xb0)==0 && get32(self+0xb4)==0);
        GA2T_CHECK(get32(self+0xb8)==0 && get32(self+0xbc)==floatBitsOf(1.f));
    }
}
void attached410(bool guest,uint32_t displayMode,float elapsed,float delta)
{
    constexpr uint32_t target=0x960000,attachment=0x980000,vtable=0x990000,transform=0x9a0000;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(self+0x64,model); put32(model+4,animation); put32(self+0x140,record); put32(record+0x2c,target);
    put32(record+0x30,params); put32(params+0x34,floatBitsOf(100.f));
    put32(target+(GA2_DISC_IS(EIGOU_1)?0x764u:0x684u),attachment);
    vtableSlot(attachment,vtable,0x78,12,stubAddress(0));
    stubs().results[0]={transform,transform};
    for(uint32_t i=0;i<4;++i) {
        put32(transform+i*0x14,floatBitsOf(1.f));
        put32(self+0xc0+i*0x14,floatBitsOf(1.f));
    }
    put32(transform+0x30,floatBitsOf(10.f)); put32(transform+0x34,floatBitsOf(20.f));
    put32(transform+0x38,floatBitsOf(30.f));
    put32(self+0x120,floatBitsOf(1.f)); put32(self+0x124,floatBitsOf(2.f));
    put32(self+0x128,floatBitsOf(3.f)); put32(self+0x12c,floatBitsOf(1.f));
    put32(self+0x104,2); put32(self+0x108,floatBitsOf(elapsed));
    put32(self+0x6c,floatBitsOf(1.f)); put32(self+0x114,displayMode);
    env.prepare();
    invoke<&C03099>(env,guest,entry[GA2_DISC],delta,gptr<void>(self));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(record+0x24)==floatBitsOf(delta));
    GA2T_CHECK(get32(self+0x108)==floatBitsOf(elapsed+delta));
    GA2T_CHECK(get32(self+0x104)==(elapsed+delta>=2.f?3u:2u));
    GA2T_CHECK(get32(record)==floatBitsOf(11.f));
    GA2T_CHECK(get32(record+4)==floatBitsOf(22.f));
    GA2T_CHECK(get32(record+8)==floatBitsOf(33.f));
    if(displayMode) {
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(11.f));
        GA2T_CHECK(get32(model+0x44)==floatBitsOf(22.f));
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(33.f));
    } else {
        const float factor=floatOf(0x3a83126e);
        GA2T_CHECK(get32(model+0x40)==floatBitsOf(11.f*factor));
        GA2T_CHECK(get32(model+0x44)==0);
        GA2T_CHECK(get32(model+0x48)==floatBitsOf(33.f*factor));
    }
    GA2T_CHECK(stubs().seen.size()==2);
    if(stubs().seen.size()==2) for(const auto &call:stubs().seen) {
        GA2T_CHECK(call.a0==attachment+12 && call.a1==attachment);
    }
}
void impact410(bool guest,bool alternate)
{
    constexpr uint32_t target=0x960000,origin=0x970000,attachment=0x980000;
    constexpr uint32_t vtable=0x990000,transform=0x9a0000,handleTable=0x9b0000;
    constexpr uint32_t handles[]{0,0x2d29c0,0,0x2e0a40,0x2d3a40};
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(games[GA2_DISC],game); put32(game+modeOffset,4);
    put32(self+0x64,model); put32(self+0x104,3);
    put32(self+0x140,record); put32(record+0x28,origin); put32(record+0x2c,target);
    put32(record+0x30,params); put32(record+0x58,alternate?1:0);
    put32(origin+0x168,1); put32(game+0x17c,origin);
    put32(params+(alternate?0xb4u:0x20u),25);
    put32(params+(alternate?0xc0u:0x30u),50);
    put32(target+(GA2_DISC_IS(EIGOU_1)?0x764u:0x684u),attachment);
    vtableSlot(attachment,vtable,0x78,12,stubAddress(0));
    stubs().results[0]={transform};
    for(uint32_t i=0;i<4;++i) put32(transform+i*0x14,floatBitsOf(1.f));
    put32(transform+0x30,floatBitsOf(10.f)); put32(transform+0x34,floatBitsOf(20.f));
    put32(transform+0x38,floatBitsOf(30.f));
    put32(self+0x120,floatBitsOf(1.f)); put32(self+0x124,floatBitsOf(2.f));
    put32(self+0x128,floatBitsOf(3.f)); put32(self+0x12c,floatBitsOf(1.f));
    put32(target+0x190,floatBitsOf(2.f)); put32(target+0x194,floatBitsOf(4.f));
    put32(target+0x198,floatBitsOf(6.f)); put32(target+0x19c,floatBitsOf(1.f));
    put32(self+0x10c,1); put32(self+0x110,1);
    put32(handles[GA2_DISC],handleTable); put32(self+0x30,0);
    env.prepare();
    invoke<&C03099>(env,guest,entry[GA2_DISC],0.25f,gptr<void>(self));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(record+0x24)==0);
    GA2T_CHECK(get32(record)==floatBitsOf(11.f));
    GA2T_CHECK(get32(record+4)==floatBitsOf(22.f));
    GA2T_CHECK(get32(record+8)==floatBitsOf(33.f));
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==attachment+12);
        GA2T_CHECK(stubs().seen[0].a1==40);
        GA2T_CHECK(stubs().seen[0].a2==attachment && stubs().seen[0].a3==origin);
    }
}
// No candidate can collide in mode four. An inactive target sets the reach
// flag, so this covers movement and the no-steering path without allocators.
void tracking410(bool guest)
{
    constexpr uint32_t origin=0x970000,target=0x960000,shot=0x9d0000;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(games[GA2_DISC],game); put32(game+modeOffset,4);
    put32(game+0x17c,origin); put32(origin+0x168,1);
    put32(self+0x64,model); put32(model+4,animation);
    put32(self+0x140,record); put32(self+0x104,1); put32(self+0x118,shot);
    put32(record+0x28,origin); put32(record+0x2c,target); put32(record+0x30,params);
    put32(params+0x34,floatBitsOf(100.f));
    put32(record+0x20,floatBitsOf(4.f));
    put32(target+0x190,floatBitsOf(10.f));
    put32(self+0x70,floatBitsOf(1.f)); put32(self+0x68,floatBitsOf(1.f));
    for(uint32_t i=0;i<4;++i) put32(self+0x80+i*0x14,floatBitsOf(1.f));
    put32(shot+0x244,1); // The existing shot refuses matrix replacement.
    env.prepare();
    invoke<&C03099>(env,guest,entry[GA2_DISC],0.25f,gptr<void>(self));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(record)==floatBitsOf(1.f));
    GA2T_CHECK(get32(record+0x10)==0);
    GA2T_CHECK(get32(record+0x54)==1);
    GA2T_CHECK(get32(record+0x24)==floatBitsOf(0.25f));
    GA2T_CHECK(get32(self+0x104)==1);
    GA2T_CHECK(get32(self+0x118)==shot);
}

}
int runW410LaunchState()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        for(uint32_t mode:{0u,2u}) {
            launch410(guest,mode,0.25f,0.f);
            launch410(guest,mode,0.75f,0.25f);
        }
        attached410(guest,0,1.f,0.5f); attached410(guest,1,1.5f,0.5f);
        impact410(guest,false); impact410(guest,true);
        tracking410(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW410LaunchState);
}
GA2_END_DISC_NS
#endif
