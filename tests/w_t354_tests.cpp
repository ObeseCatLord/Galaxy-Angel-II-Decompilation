// Synthetic scene selection, event commands and effect transitions.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t314.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, object=0x910000, handles=0x920000,
    slots=0x930000, generations=0x940000, event=0x950000, args=0x960000,
    rows=0x970000, entries=0x980000, scene=0x990000, data=0x9a0000,
    target=0x9b0000, value=0x9c0000, effect=0x9d0000, db=0x9e0000, header=0x9f0000;
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t managerSlots[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void seedEvent()
{
    put32(handleSlots[GA2_DISC],handles);
    put32(eventSlots[GA2_DISC],event);
    put32(handles+4,slots);
    put32(handles+8,slots+8);
    put32(handles+0x14,generations);
    put32(slots+4,object);
    put32(event+0x18,1);
}
void resourceSlot(Env &env,bool guest)
{
    setup(env);
    seedEvent();
    constexpr uint32_t base=GA2_DISC_IS(EIGOU_1)?0xb0:GA2_FAMILY_IS(A)?0x80:0x90;
    auto run=[&](int32_t slot,int64_t packed,uint32_t word) {
        invoke<&C03750>(env,guest,kAddr_C03750,gptr<void>(self),slot,packed,word);
    };
    put32(object+base,0x1234);
    put32(object+base+4,0x55667788);
    put32(self+0xb0,0x1234);
    put32(self+0xb8,0x42);
    put32(self+0xb4,0xdeadbeef);
    // Same slot and word takes the resource cache fast path.
    run(0,0x421234,0x55667788);
    GA2T_CHECK(get32(object+base)==0x1234 && get32(object+base+4)==0x55667788);
    GA2T_CHECK(get32(self+0xb4)==0x55667788);
    put32(self+0xb8,0x43);
    put32(self+0xb4,0xabcdef01);
    run(0,0x421234,0x55667788);
    GA2T_CHECK(get32(self+0xb4)==0xabcdef01);
    run(0,-1,0);
    GA2T_CHECK(get32(object+base)==0xffffffff && get32(object+base+4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void command(Env &env,bool guest)
{
    setup(env);
    seedEvent();
    // The background and the resource cache belong to different event objects.
    put32(handles+8,slots+12);
    put32(slots+8,self);
    put32(event+0x14,1);
    put32(event+0x18,2);
    put32(self+0x70,0x12345678u);
    put32(managerSlots[GA2_DISC],target);
    put32(target+8,1);
    put32(object+0x70,1);
    put32(kData_Count03359,0);
    auto run=[&](int32_t count) {
        return invoke<&C03760>(env,guest,kAddr_C03760,0ull,0ull,0ull,count,gptr<uint32_t>(args));
    };
    GA2T_CHECK(run(1)==4);
    put32(args,2); put32(args+4,0);
    GA2T_CHECK(run(2)==0 && get32(object+0x70)==1);
    put32(args,0); put32(args+4,0xffffffff);
    GA2T_CHECK(run(2)==0 && get32(object+0x94)==0);
    put32(args+4,0); put32(args+8,0x12345678);
    GA2T_CHECK(run(3)==0 && get32(object+0x70)==0xffffffff);
    put32(object+0x70,1);
    GA2T_CHECK(run(2)==0 && get32(object+0x70)==0xffffffff);
    GA2T_CHECK(get32(self+0x70)==0x12345678u);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void sceneSelection(Env &env,bool guest)
{
    setup(env);
    constexpr uint32_t sceneSlots[]{0x2d3be8,0,0x2d56e8,0,0};
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1c,data);
    put32(self+0x1c,target);
    put32(self+0x40,2);
    put32(self+0x3c,1);
    put32(self+0x58,rows);
    put32(self+0x64,entries);
    put32(entries,1); put32(entries+0x10,0);
    put32(entries+0x9c,2); put32(entries+0xacu,1);
    put32(entries+0x134,value);
    const uint32_t words=data+(GA2_DISC_IS(ZETTAI)?4:0xc)+0x30;
    put32(words,17); put32(words+4,23);
    invoke<&C06757>(env,guest,kAddr_C06757,gptr<void>(self));
    GA2T_CHECK(get32(rows)==0 && get32(rows+0x7c)==1);
    GA2T_CHECK(get32(rows+4)==17 && get32(rows+0x80)==23 && get32(self+0x5c)==40);
    GA2T_CHECK(get32(target+0x28)==value);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
void transition(Env &env,bool guest)
{
    setup(env);
    put32(self+0xc,7);
    put32(self+0x10,effect);
    put32(effect+0xac,0xffffffff);
    auto run=[&](uint64_t key,int64_t force) {
        invoke<&C07314>(env,guest,kAddr_C07314,gptr<void>(self),key,force);
    };
    run(7,0);
    GA2T_CHECK(get32(effect)==0 && get32(self+0xc)==7);
    run(0x100000007ull,0);
    GA2T_CHECK((get32(effect)&8)==8 && get32(effect+0xac)==0xffffffff);
    put32(effect,0);
    run(0x20007,0);
    GA2T_CHECK((get32(effect)&0x12)==2 && get32(self+0xc)==0x20007);
    run(0x40007,0);
    GA2T_CHECK((get32(effect)&0x12)==0x10);
    run(0x80007,0);
    GA2T_CHECK((get32(effect)&0x1a)==8 && get32(effect+0xac)==0);
    // An empty resource tree returns null without loading assets.
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    put32(db+8,header); put32(header+4,header);
    put32(self+0x10,0);
    run(8,1);
    GA2T_CHECK(get32(self+0xc)==8 && get32(self+0x10)==0);
    run(9,0);
    GA2T_CHECK(get32(self+0xc)==9 && get32(self+0x14)==0 &&
               get32(self+0x38)==0 && get32(self+0x4c)==0x3f199999);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW354Functions()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) {
        { Env env; if(env.ok) resourceSlot(env,guest); }
        { Env env; if(env.ok) command(env,guest); }
#if GA2_FAMILY_IS(A)
        { Env env; if(env.ok) sceneSelection(env,guest); }
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        { Env env; if(env.ok) transition(env,guest); }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW354Functions);
}
GA2_END_DISC_NS
