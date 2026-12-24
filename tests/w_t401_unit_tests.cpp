#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void unit401(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    constexpr uint32_t self=0x900000, target=0x910000, game=0x920000, config=0x930000;
    constexpr uint32_t holder=0x940000, container=0x950000, entries=0x960000, entry=0x970000;
    constexpr uint32_t records=0x980000, record=0x990000, clump=0x9a0000, model=0x9b0000, vt=0x9c0000;
    put32(self+8,vt); put16(vt+0x28,0x18); put32(vt+0x2c,stubAddress(0));
    auto run=[&](float dt) { invoke<&C02127>(env,guest,kAddr_C02127,dt,gptr<void>(self)); };
    put32(self+0x170,0x3d); put32(self+0x228,1); put32(self+0x224,2);
    put32(self+0x354,8); put32(self+0x35c,9); put32(self+0x720,10);
    run(0.25f);
    GA2T_CHECK(get32(self+0x354)==0 && get32(self+0x35c)==0 && get32(self+0x720)==0);
    GA2T_CHECK(get32(self+0x360)==self && stubs().seen.empty());
    put32(self+0x228,2); stubs().seen.clear(); run(0.25f);
    GA2T_CHECK(stubs().seen.size()==1);
    if (stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==self+0x18);
        GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(0.25f));
    }
    put32(self+0x170,0); put32(self+0x360,0); put32(self+0x398,0);
    put32(self+0xc80,floatBitsOf(4.f)); put32(self+0xc84,1); put32(self+0xc88,1);
    stubs().seen.clear(); run(0.5f);
    GA2T_CHECK(get32(self+0x360)==self && get32(self+0xc80)==0);
    GA2T_CHECK(get32(self+0xc84)==0 && get32(self+0xc88)==0 && stubs().seen.empty());
    put32(0x2f7070,game); put32(game+0x178,target); put32(game+0xea4,config);
    put32(target+0x184,1); put32(target+0x3ec,1); put32(target+0x208,10);
    put32(target+0x190,floatBitsOf(2.f)); put32(self+0x360,target);
    put32(self+0x7a4,holder); put32(holder+8,container);
    put32(container+0x44,entries); put32(container+0x24,records);
    put32(entries,entry); put32(entry,0); put32(records,record); put32(record+4,clump);
    put32(clump+4,model); put32(clump+8,1); put32(model+4,0x12c);
    put32(self+0x228,0); put32(self+0x224,1); put32(self+0x354,0);
    run(0.5f);
    GA2T_CHECK(get32(self+0x354)==2 && get32(self+0x35c)==0 && get32(self+0x398)==0);
    put32(self+0x228,2); put32(self+0x21c,5); put32(config+0x1c1c,5);
    put32(self+0xc80,floatBitsOf(1.f)); stubs().seen.clear(); run(0.5f);
    GA2T_CHECK(get32(self+0xc80)==floatBitsOf(1.5f));
    GA2T_CHECK(stubs().seen.size()==1 && get32(self+0x398)==0);
    put32(self+0x398,1); put32(self+0xc80,floatBitsOf(0.5f));
    put32(self+0xc84,0); put32(self+0xc88,0); put32(self+0x760,0xffffffffu);
    run(0.5f);
    GA2T_CHECK(get32(self+0xc80)==floatBitsOf(1.f) && get32(self+0xc88)==1);
    put32(self+0xc84,1); put32(config+0x1c18,floatBitsOf(0.75f)); run(0.5f);
    GA2T_CHECK(get32(self+0x398)==0 && get32(self+0xc80)==0 && get32(self+0xc84)==0);
    GA2T_CHECK(get32(self+0x354)==2 && (!guest || env.preserved()));
}
}
int runW401Unit()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) unit401(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW401Unit);
}
#endif
GA2_END_DISC_NS
