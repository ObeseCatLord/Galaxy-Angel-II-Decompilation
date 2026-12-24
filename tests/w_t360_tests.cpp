// Synthetic event mode command and interface motion fixtures.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t166.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, table=0x910000, slots=0x920000, generations=0x930000,
    entry=0x940000, event=0x950000, args=0x960000, owner=0x970000, owner2=0x980000,
    node=0x990000, cg=0x9a0000, player=0x9b0000, manager=0x9c0000,
    child=0x9d0000, framework=0x9e0000, db=0x9f0000, header=0xa00000, name=0xa10000,
    resetEntry=0xa20000;
constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t interfaces[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t listed[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
void setup360(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(handles[GA2_DISC],table);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,entry);
}
void selection360(bool guest)
{
    Env env; if(!env.ok) return; setup360(env);
    put32(self+0x14,1); put32(self+4,0x10004);
    put32(self+0x34,manager); put32(self+0x38,cg);
    put32(listed[GA2_DISC],args+0x100);
    put32(args+0x100,owner); put32(args+0x104,owner2);
    put32(owner+0x78,node+0x88); put32(node+0x88,owner+0x78);
    put32(node+0x94,1); put32(node+0x90,1);
    put32(owner2+0x78,owner2+0x78);
    auto run=[&](uint64_t count) {
        return invoke<&C03756>(env,guest,kAddr_C03756,gptr<void>(self),0ull,1ull,count,gptr<int32_t>(args));
    };
    put32(args,0xffffffff);
    GA2T_CHECK(run(0)==4 && get32(cg+0x10)==0);
    GA2T_CHECK(run(1)==1 && get32(cg+0x10)==0x20000000);
    put32(node+0x90,0);
    GA2T_CHECK(run(1)==0 && get32(self+4)==0x10000 && get32(cg+0x10)==0);
    // The event's handle 1 is reset by C03374. C03756 resolves its own
    // handle before that call and passes that separate object to C03377.
    // On four discs the reset pairs include +0x90, the effect-node pointer
    // in the C03377 object. Those two records must not alias.
    put32(slots+4,resetEntry); put32(slots+8,entry); put32(table+8,slots+12);
    put32(generations+4,0); put32(generations+8,0);
    put32(self+0x14,2);
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    put32(events[GA2_DISC],event); put32(event+0x18,1);
    put32(entry+0x90,0); put32(entry+0xa8,0x1234);
    put32(node+0x90,3);
    auto request=[&]() {
        return invoke<&C03756>(env,guest,kAddr_C03756,gptr<void>(self),0ull,0ull,1ull,gptr<int32_t>(args));
    };
    GA2T_CHECK(request()==0);
    GA2T_CHECK(get32(node+0x94)==0 && get32(node+0x90)==1);
    GA2T_CHECK(get32(entry+0x90)==0 && get32(entry+0xa8)==0x1234);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t resetOffset=0xb0, resetCount=6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t resetOffset=0x90, resetCount=4;
#else
    constexpr uint32_t resetOffset=0x80, resetCount=3;
#endif
    for(uint32_t i=0;i<resetCount;++i) {
        GA2T_CHECK(get32(resetEntry+resetOffset+8*i)==0xffffffffu);
        GA2T_CHECK(get32(resetEntry+resetOffset+8*i+4)==0);
    }
    GA2T_CHECK((get32(self+4)&4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void rate360(bool guest)
{
    Env env; if(!env.ok) return; setup360(env);
    put32(events[GA2_DISC],event); put32(event+0x28,1);
    put32(entry+0xf0,child);
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,owner);
    put32(args,1); put32(args+4,500);
    auto run=[&](uint64_t count) {
        return invoke<&C03830>(env,guest,kAddr_C03830,uint64_t(self),0ull,0ull,count,gptr<uint32_t>(args));
    };
    GA2T_CHECK(run(1)==4 && get32(child+0x1c04)==0);
    GA2T_CHECK(run(2)==0 && get32(child+0x1c04)==2);
    GA2T_CHECK(get32(child+0x1c1c)==0x3f000000 && get32(child+0x1c20)==0x3f000000);
    put32(args+4,0);
    run(2);
    GA2T_CHECK(get32(child+0x1c08)==0 && get32(child+0x1c0c)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void motion360(bool guest)
{
    Env env; if(!env.ok) return; setup360(env);
    put32(self+8,player); put32(self+4,0x80);
    put32(player+0x30,1); put32(interfaces[GA2_DISC],manager);
    put32(manager+4,1); put32(player+4,cg); put32(player+8,0x100);
    put32(player+0x34,owner); put32(player+0x38,owner);
    put32(owner,player+0x34); put32(owner+4,player+0x34); put32(owner+8,owner2);
    std::memcpy(mem(name),"walk",5);
    std::memcpy(mem(owner2+4),"walk",5);
    auto run=[&](uint64_t flag) {
        invoke<&C03718>(env,guest,kAddr_C03718,gptr<void>(self),gptr<const char>(name),0ull,flag);
    };
    run(1);
    GA2T_CHECK(get32(self+4)==0x80 && get32(entry+0x48)==0);
    put32(player+0x30,0);
    run(1);
    GA2T_CHECK(get32(self+4)==0x81 && get32(entry+0x48)==1);
    run(0);
    GA2T_CHECK(get32(self+4)==0x80 && get32(entry+0x48)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_DISC_IS(EIGOU_1)
void effect360(bool guest)
{
    Env env; if(!env.ok) return; setup360(env);
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    put32(db+8,header); put32(header+4,header);
    auto run=[&](uint64_t key,int64_t force) {
        invoke<&C03412>(env,guest,kAddr_C03412,gptr<void>(self),key,force);
    };
    put32(self+0xc,7); put32(self+0x34,0x3f000000);
    run(7,0);
    GA2T_CHECK(get32(self+0x34)==0x3f000000);
    run(8,1);
    GA2T_CHECK(get32(self+0xc)==8 && get32(self+0x10)==0 && get32(self+0x34)==0x3f800000);
    put32(self+0x10,entry); put32(entry,1); put32(entry+0xac,123);
    run(0x2000009,0);
    GA2T_CHECK(get32(self+0xc)==0x2000009 && get32(self+0x14)==entry);
    GA2T_CHECK(get32(entry)==0 && get32(entry+0xac)==0);
    GA2T_CHECK(get32(self+0x34)==0x3f333333 && get32(self+0x38)==0x3f800000);
    GA2T_CHECK(get32(self+0x50)==0x3f199999 && get32(self+0x3c)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW360Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        selection360(guest); rate360(guest); motion360(guest);
#if GA2_DISC_IS(EIGOU_1)
        effect360(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW360Functions);
}
GA2_END_DISC_NS
