// Synthetic post effect transition milestones.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t owner=0x900000;
void emitter365(Env &env,bool guest)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t flags[]{0x2cd36c,0x2e98a4,0x2cee8c,0x2f7954,0x2ea954};
    constexpr uint32_t systems[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr bool a=GA2_FAMILY_IS(A), c=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t active=a?0xc0:0xbc, timer=active+4;
    constexpr uint32_t parent=owner+0x1000, target=owner+0x2000, child=owner+0x3000;
    constexpr uint32_t system=owner+0x4000, bank=owner+0x6000, matrix=owner+0x7000;
    const auto run=[&] {
#if GA2_FAMILY_IS(A)
        invoke<&C06944>(env,guest,kAddr_C06944,gptr<void>(owner));
#else
        invoke<&C02327>(env,guest,kAddr_C02327,gptr<void>(owner));
#endif
    };
    put32(owner+timer,0x40000000); // inactive emitters retain their timer
    run();
    GA2T_CHECK(get32(owner+timer)==0x40000000);
    put32(owner+active,1);
    put32(owner+0xec+0x18,0x40400000); // before threshold
    run();
    GA2T_CHECK(get32(owner+timer)==0x40000000);
    put32(owner+0xec+0x18,0x3f800000);
    put32(owner+0xec+0x1c,0x3f800000);
    put32(owner,parent); // parent is not live
    run();
    GA2T_CHECK(get32(owner+timer)==0);
    put32(owner+timer,0x40000000);
    put32(parent+0x60,1); put32(parent+0x58,target);
    put32(target+(a?0x364:c?0x3ec:0x3bc),1);
    put32(target+(a?0x2fc:c?0x360:0x340),child);
    put32(child+(a?0x364:c?0x3ec:0x3bc),1);
    put32(systems[GA2_DISC],system);
    put32(system+(a?0x7f0:c?0xe94:0xca8),bank);
    put32(bank+4,5); // invalid mode
    run();
    GA2T_CHECK(get32(owner+timer)==0);
    put32(owner+timer,0x40000000);
    put32(flags[GA2_DISC],1);
    put32(owner+0x114+0x18,0x3f800000);
    put32(owner+0x114+0x1c,0x3f800000);
    put32(owner+0xe0,matrix);
    put32(bank+4,2);
    const uint32_t params=bank+(a?8:12)+(a?0x18:0x14);
    put32(params+4,0x3f800000); // maximum distance 1
    put32(child+(a?0x180:0x190),0x40000000); // distance 2
    run();
    GA2T_CHECK(get32(owner+timer)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void aim365(Env &env,bool guest)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t parent=owner+0x1000, target=owner+0x2000;
    constexpr uint32_t record=owner+0x3000, node=owner+0x4000;
    constexpr uint32_t enabled=GA2_FAMILY_IS(A)?0xb0:0xac;
    put32(owner,parent); put32(owner+8,record);
    put32(parent+0x14,target); put32(parent+0x58,node);
    put32(owner+0x24,target); put32(target+8,node);
    put32(owner+0x94,4); put32(owner+0x98,1);
    put32(owner+0x9c,0x3f800000); put32(owner+enabled,1);
    const auto run=[&] { invoke<&C02326>(env,guest,kAddr_C02326,0.125f,gptr<void>(owner)); };
    put32(record+0xec,7); put32(record+0xf0,0xcdcdcdcd); put32(parent+0xf0,0x123456);
    run();
    GA2T_CHECK(get32(owner+0x98)==0 && get32(owner+enabled)==0);
    GA2T_CHECK(get32(record+0xe8)==1 && get32(owner+0xe8)==0);
    GA2T_CHECK(get32(record+0xec)==0 && get32(record+0xf0)==0 && get32(parent+0xf0)==0x123456);
    GA2T_CHECK(get32(owner+0x9c)==0x3e000000);
    // The release state waits for its accumulated time before changing state.
    put32(owner+0x94,2); put32(owner+0x9c,0x3e800000);
    run();
    GA2T_CHECK(get32(owner+0x94)==3 && get32(owner+0x98)==1);
    GA2T_CHECK(get32(parent+0x5c)==1 && get32(owner+enabled)==1);
    // A rigid identity frame makes the forward and right target directions unambiguous.
    constexpr uint32_t child=owner+0x5000, matrix=owner+0x6000, game=owner+0x7000;
    constexpr bool a=GA2_FAMILY_IS(A), c=GA2_DISC_IS(EIGOU_1);
    put32(owner+0x24,0); put32(owner+0x94,1); put32(owner+0x98,1);
    put32(owner+(a?0xac:0xa8),1);
    put32(parent+0x58,target); put32(target+(a?0x2fc:c?0x360:0x340),child);
    put32(owner+0xe0,matrix);
    for(unsigned i=0;i<4;++i) put32(matrix+16*i+4*i,0x3f800000);
    put32(owner+0xec,0x3f800000); put32(owner+0xf0,0x3f800000);
    put32(owner+0xfc,0x3dcccccd); put32(owner+0x100,0x3dcccccd);
    put32(owner+(a?0xbc:0xb8),0x40490fda);
    if(!a) {
        constexpr uint32_t systems[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
        constexpr uint32_t slot=owner+0x8000;
        put32(systems[GA2_DISC],game); put32(game+0x178,slot);
        put32(slot+(c?0x3ec:0x3bc),1);
        // The owning unit supplies the row, its child supplies the slot index.
        put32(target+0x174,1);
        put32(game+(c?0x76c:0x6a8)+12,1);
    }
    const uint32_t z=child+(a?0x180:0x190)+8;
    put32(z,0x3f800000);
    run();
    GA2T_CHECK(get32(owner+(a?0xc4:0xc0))==0x3e000000 && get32(record+0x84)==0);
    // Both signs of sub-step pitch and yaw leave the orientation unchanged.
    put32(owner+(a?0xb4:0xb0),0x3f800000);
    put32(owner+(a?0xb8:0xb4),0x3f800000);
    for(uint32_t delta : {0x3d800000u,0xbd800000u}) {
        put32(z-8,delta); put32(z-4,delta);
        run();
        GA2T_CHECK(get32(record+0x80)==0 && get32(record+0x84)==0);
    }
    put32(z-4,0);
    put32(z,0); put32(z-8,0x3f800000);
    run();
    GA2T_CHECK(get32(record+0x84)==0x3e000000);
    GA2T_CHECK(!guest || env.preserved());
}

}
#if !GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void transition365(Env &env,bool guest)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t elapsed=GA2_DISC_IS(EIGOU_1)?0x208:0x204;
    constexpr uint32_t remaining=GA2_DISC_IS(EIGOU_1)?0x218:0x20c;
    constexpr uint32_t timer=GA2_DISC_IS(EIGOU_1)?0x21c:0x210;
    constexpr uint32_t first=GA2_DISC_IS(EIGOU_1)?0x2c4:0x2b4;
    constexpr uint32_t index=GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    put32(owner+index,0xffffffff); // no selected record
    put32(owner+0x200,100); put32(owner+remaining,100); put32(owner+timer,40);
    const auto run=[&] { invoke<&C01923>(env,guest,kAddr_C01923,gptr<void>(owner)); };
    put32(owner+elapsed,5);
    run();
    GA2T_CHECK(get32(owner+first)==2 && get32(owner+first+4)==1);
    put32(owner+first,0); put32(owner+first+4,0); put32(owner+elapsed,40);
    run();
    GA2T_CHECK(get32(owner+first)==1 && get32(owner+first+4)==1);
    put32(owner+elapsed,70); put32(owner+timer,70);
    run();
    GA2T_CHECK(get32(owner+first)==0 && get32(owner+first+4)==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
#endif
int runW365Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { ::t115test::Env env; if(env.ok) emitter365(env,guest); }
    for(bool guest:{false,true}) { ::t115test::Env env; if(env.ok) aim365(env,guest); }
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) { Env env; if(env.ok) transition365(env,guest); }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW365Functions);
}
GA2_END_DISC_NS
