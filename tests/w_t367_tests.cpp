// Synthetic scene state and record-set fixtures for t367.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, game=0x910000, leader=0x920000, table=0x930000,
    indices=0x940000, descriptors=0x950000, rows=0x960000, object=0x970000,
    base=0x980000, vt=0x990000;
void setup367(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
#if GA2_DISC_IS(EIGOU_1)
void records367(bool guest)
{
    Env env; if(!env.ok) return; setup367(env);
    put32(indices+4,rows); put32(indices+8,rows+4);
    put32(rows,2); put32(base+0x178+8,object);
    put32(object+0x3ec,0); put32(object+0x168,17);
    put32(self+0x10,1); put32(self+4,descriptors);
    put32(descriptors+4,table); put32(descriptors+8,table+80);
    auto run=[&]() {
        invoke<&C01683>(env,guest,kAddr_C01683,0.25f,gptr<void>(base),gptr<void>(self),
                       gptr<void>(indices),3ull);
    };
    run();
    GA2T_CHECK(get32(self+0x24)==1 && get32(table)==17);
    put32(object+0x3ec,1); put32(self+0x24,99);
    run();
    GA2T_CHECK(get32(self+0x24)==0 && get32(table)==17);
    GA2T_CHECK(!guest || env.preserved());
}
void shape367(bool guest)
{
    Env env; if(!env.ok) return; setup367(env);
    put32(0x2f7070,game); put32(game+0x5fc,0);
    vtableSlot(self+8,vt,0x38,0,stubAddress(0));
    invoke<&C02125>(env,guest,kAddr_C02125,0.25f,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==self);
    // Index 1 is the leader. The eligible target is at the inclusive upper bound.
    setup367(env);
    put32(0x2f7070,game); put32(game+0x5fc,1); put32(game+0x308,2);
    put32(game+0x17c,leader); put32(game+0x180,object);
    put32(leader+0x720,7); put32(self+0x360,leader); put32(game+0x76c,1);
    put32(object+0x3ec,1); put32(object+0x208,1);
    put32(object+0x190,0x3f800000);
    vtableSlot(self+8,vt,0x38,0,stubAddress(0));
    invoke<&C02125>(env,guest,kAddr_C02125,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+0x360)==object && get32(self+0x354)==2);
    // A different unit can be the leader's current target. Its selected
    // vertex is transformed using its own matrix and world position.
    setup367(env);
    put32(0x2f7070,game); put32(game+0x5fc,1); put32(game+0x17c,leader);
    put32(leader+0x360,self); put32(leader+0x720,6); put32(leader+0xd9c,1);
    put32(self+0xb50,object); put32(object+0x44,table); put32(table,rows);
    put32(object+0x24,indices); put32(indices,0);
    put32(self+0xb54,2); put32(self+0xb80,0x3f800000);
    put32(self+0x870,0x40000000); put32(self+0x190,0x40400000);
    vtableSlot(self+8,vt,0x38,0,stubAddress(0));
    invoke<&C02125>(env,guest,kAddr_C02125,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(self+0xc60)==0x40a00000);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if !GA2_DISC_IS(EIGOU_1) && !GA2_FAMILY_IS(A)
void collision367(bool guest)
{
    Env env; if(!env.ok) return; setup367(env);
    constexpr uint32_t slot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
    put32(slot,game); put32(self+0x160,1); put32(self+0x204,1);
    put32(self+0x334,2); put32(self+0x218,1);
    put32(GA2_DISC_IS(MUGEN_1)?0x2fda30:0x2fee60,0x40400000);
    put32(game+0x578,0x3f800000); put32(self+0xa60,0x3f000000);
    vtableSlot(self+8,vt,0x58,0,stubAddress(0));
    invoke<&C01953>(env,guest,kAddr_C01953,0.25f,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==self);
    GA2T_CHECK(get32(self+0xa60)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_FAMILY_IS(A)
void collision367(bool guest)
{
    Env env; if(!env.ok) return; setup367(env);
    constexpr uint32_t slot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    put32(slot,game); put32(self+0x160,1); put32(self+0x1d0,1);
    put32(self+0x2f4,2); put32(self+0x1e4,1);
    put32(game+0x568,0x3f800000); put32(self+0x980,0x3f000000);
    vtableSlot(self+8,vt,0x38,0,stubAddress(0));
    invoke<&C06853>(env,guest,kAddr_C06853,0.25f,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==self);
    GA2T_CHECK(get32(self+0x980)==0);
    // Ordinary units and an unready special unit leave the current links alone.
    for (uint32_t id : {1u,0x37u}) {
        env.prepare();
        put32(self+0x168,id); put32(self+0x1dc,10); put32(self+0x2f4,0);
        put32(self+0x210,1); put32(self+0x218,1); put32(self+0x21c,1);
        put32(self+0x2f8,1); put32(self+0x2fc,0x900); put32(self+0x300,0x904);
        invoke<&C06853>(env,guest,kAddr_C06853,0.25f,gptr<void>(self));
        GA2T_CHECK(get32(self+0x2fc)==0x900 && get32(self+0x300)==0x904 && get32(self+0x2f4)==0);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#elif GA2_DISC_IS(EIGOU_1)
void collision367(bool guest)
{
    Env env; if(!env.ok) return; setup367(env);
    put32(0x2f7070,game); put32(self+0x160,1); put32(self+0x208,1);
    put32(self+0x354,2); put32(self+0x224,1);
    put32(0x30c070,0x40400000);
    put32(game+0x624,0x3f800000); put32(self+0xb60,0x3f000000);
    vtableSlot(self+8,vt,0x68,0,stubAddress(0));
    invoke<&C01953>(env,guest,kAddr_C01953,0.25f,gptr<void>(self));
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==self);
    GA2T_CHECK(get32(self+0xb60)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
// Each case starts with a fresh object so callback, timer, and countdown do not mask one another.
void timer367(bool guest)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t slot=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    constexpr uint32_t rank=0x1d0, mode=0x2f4, limit=0x1e4, end=0x1e8;
    constexpr uint32_t timer=0x980, animation=0x97c, interval=0x568, vslot=0x38;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot=0x2f7070, rank=0x208, mode=0x354, limit=0x224, end=0x228;
    constexpr uint32_t timer=0xb60, animation=0xb5c, interval=0x624, vslot=0x68, sentinel=0x30c070;
#else
    constexpr uint32_t slot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
    constexpr uint32_t rank=0x204, mode=0x334, limit=0x218, end=0x21c;
    constexpr uint32_t timer=0xa60, animation=0xa5c, interval=0x578, vslot=0x58;
    constexpr uint32_t sentinel=GA2_DISC_IS(MUGEN_1)?0x2fda30:0x2fee60;
#endif
    // below, equal, above, mode 3, threshold reached; family B also tests the sentinel.
    for (unsigned which=0;which<6;++which) {
#if GA2_FAMILY_IS(A)
        if (which==5) continue;
#endif
        Env env; if(!env.ok) return; setup367(env);
        put32(slot,game); put32(self+0x160,1); put32(self+rank,1);
        put32(self+mode,which==3?3:2); put32(self+limit,10);
        put32(self+end,which==0?9:which==2?11:10);
        put32(self+animation,1); put32(self+timer,which==4?0x3f600000:0x3f000000);
        put32(game+interval,0x3f800000);
#if !GA2_FAMILY_IS(A)
        put32(sentinel,which==5?0x3f800000:0x40400000);
#endif
        vtableSlot(self+8,vt,vslot,0x10,stubAddress(0));
#if GA2_FAMILY_IS(A)
        invoke<&C06853>(env,guest,kAddr_C06853,0.25f,gptr<void>(self));
#else
        invoke<&C01953>(env,guest,kAddr_C01953,0.25f,gptr<void>(self));
#endif
        GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==self+0x10);
#if GA2_FAMILY_IS(A)
        const uint32_t expected=(which==1)?0x3f400000:0;
#else
        const uint32_t expected=(which==1 || which==2)?0x3f400000:which==5?0x3f000000:0;
#endif
        GA2T_CHECK(get32(self+timer)==expected);
        GA2T_CHECK(get32(self+end)==(which==4?4u:which==0?9u:which==2?11u:10u));
        GA2T_CHECK(!guest || env.preserved());
    }
}
}
int runW367Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        collision367(guest); timer367(guest);
#if GA2_DISC_IS(EIGOU_1)
        records367(guest); shape367(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW367Functions);
}
GA2_END_DISC_NS
