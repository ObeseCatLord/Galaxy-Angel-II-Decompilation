// Synthetic C02559 state transitions, derived from the disc instruction listings.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t map399=0x900000, game399=0x910000, framework399=0x920000;
constexpr uint32_t controls399=0x930000, keys399=0x940000, selected399=0x950000;
constexpr uint32_t flag399=0x960000, manager399=0x970000, holder399=0x980000;
constexpr uint32_t block399=0x990000, renderRef399=0x9a0000, render399=0x9b0000;
constexpr uint32_t target399=0x9c0000;
constexpr uint32_t gameSlots399[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t frameworkSlots399[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t managerSlots399[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t flagObjectOff399=GA2_FAMILY_IS(A)?0x530u:GA2_DISC_IS(EIGOU_1)?0x5e0u:0x540u;
constexpr uint32_t flagWordOff399=GA2_FAMILY_IS(A)?0xa8u:0x198u;
constexpr uint32_t fadeOff399=GA2_FAMILY_IS(A)?0x38u:0x3cu;
constexpr uint32_t targetActiveOff399=GA2_FAMILY_IS(A)?0x364u:GA2_DISC_IS(EIGOU_1)?0x3ecu:0x3bcu;
constexpr uint32_t targetHealthOff399=GA2_FAMILY_IS(A)?0x1d0u:GA2_DISC_IS(EIGOU_1)?0x208u:0x204u;

void seedMap399(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(gameSlots399[GA2_DISC],game399);
    put32(frameworkSlots399[GA2_DISC],framework399);
    put32(framework399+0x24,controls399); put32(controls399+0x48,keys399);
    // Key zero returns 0 without invoking a controller object.
    put32(keys399,0);
    put32(game399+flagObjectOff399,flag399);
    put32(managerSlots399[GA2_DISC],manager399);
    put32(manager399+0xc,holder399); put32(holder399,block399);
    put32(map399+0x10,renderRef399); put32(renderRef399+0x60,render399);
#if GA2_FAMILY_IS(A)
    // Current record is index 0; state 2 avoids clearing its +0xad0 word.
    put32(game399+0x174,selected399); put32(selected399+0x2f4,2);
#else
    // Non-A originals skip lookup for selected index <= 0. A negative search
    // bound also makes the nearest-record search empty.
    put32(game399+(GA2_DISC_IS(EIGOU_1)?0x308u:0x2b8u),0xffffffffu);
#endif
}
void runMap399(Env &env,bool guest,float dt=0.25f)
{
    env.prepare();
    invoke<&C02559>(env,guest,kAddr_C02559,gptr<void>(map399),dt);
    GA2T_CHECK(!guest || env.preserved());
}
void disabled399(bool guest)
{
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(map399+4,1); put32(map399+8,0x12345678); put32(map399+0xc,5);
    put32(map399+0x28,0x87654321); put32(map399+fadeOff399,0xdeadbeef);
    runMap399(env,guest);
    GA2T_CHECK(get32(map399+8)==0x12345678 && get32(map399+0xc)==5);
    GA2T_CHECK(get32(map399+0x28)==0x87654321 && get32(map399+fadeOff399)==0xdeadbeef);
    GA2T_CHECK(stubs().seen.empty());
}
void unhandled399(bool guest,uint32_t state)
{
    Env env; if(!env.ok) return; seedMap399(env);
    // A null flag object avoids the family-A group maintenance on return.
    put32(game399+flagObjectOff399,0);
    put32(map399+8,0x12345678); put32(map399+0xc,state);
    put32(selected399+0xad0,0x11223344);
    runMap399(env,guest);
    GA2T_CHECK(get32(map399+8)==state && get32(map399+0xc)==state);
    if(GA2_FAMILY_IS(A)) GA2T_CHECK(get32(selected399+0xad0)==0x11223344);
}
void controller399(bool guest,uint64_t result)
{
    constexpr uint32_t controller=0x9d0000, table=0x9e0000;
    constexpr uint32_t keyTable=GA2_FAMILY_IS(A)?0x71cu:GA2_DISC_IS(EIGOU_1)?0xdacu:0xbc0u;
    Env env; if(!env.ok) return; seedMap399(env);
    put32(game399+flagObjectOff399,0);
    put32(game399+keyTable+7*4,1); put32(keys399+7*4,0x12345678);
    put32(controls399,controller); put32(controls399+0x4c,1);
    vtableSlot(controller,table,0x10,8,stubAddress(0));
    stubs().results[0]={result};
    put32(map399+0xc,11);
    runMap399(env,guest);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1)
        GA2T_CHECK(stubs().seen[0].a0==controller+8 && stubs().seen[0].a1==0x12345678);
    GA2T_CHECK(get32(map399+8)==11 && get32(map399+0xc)==11);
}
void initial399(bool guest,uint32_t requested)
{
    Env env; if(!env.ok) return; seedMap399(env);
    // The holder's nonzero state exits the state-zero arm after setting bit 1.
    put32(block399+0x150,1); put32(map399+0x30,requested);
    put32(flag399+flagWordOff399,0x100u | (requested?0u:2u));
    put32(map399+8,99); put32(map399+0xc,0);
    put32(map399+fadeOff399,0xdeadbeef);
    runMap399(env,guest);
    GA2T_CHECK(get32(map399+8)==0 && get32(map399+0xc)==0);
    GA2T_CHECK(get32(map399+fadeOff399)==floatBitsOf(1.f));
    GA2T_CHECK(get32(flag399+flagWordOff399)==(0x100u | (requested?2u:0u)));
    GA2T_CHECK(get32(block399+0x150)==1);
}
void targetState399(bool guest,uint32_t state,bool alive)
{
    Env env; if(!env.ok) return; seedMap399(env);
    put32(map399+8,99); put32(map399+0xc,state); put32(map399+0x28,target399);
    put32(map399+0x2c,0x11111111); put32(map399+fadeOff399,0xdeadbeef);
    put32(flag399+flagWordOff399,0x102);
    put32(target399+targetActiveOff399,alive?1:0);
    put32(target399+targetHealthOff399,alive?1:0);
    runMap399(env,guest);
    GA2T_CHECK(get32(map399+8)==state);
    GA2T_CHECK(get32(map399+0xc)==(alive?state:0u));
    GA2T_CHECK(get32(map399+0x28)==target399 && get32(map399+0x2c)==0);
    GA2T_CHECK(get32(map399+fadeOff399)==floatBitsOf(1.f));
    GA2T_CHECK(get32(flag399+flagWordOff399)==0x100);
}
#if !GA2_FAMILY_IS(A)
// With a live different destination but neither slot flag, the original
// jumps straight to voice 0x3e and selection cleanup (no reset or C01942).
void unmatchedDestination399(bool guest)
{
    constexpr uint32_t controller=0x9d0000, vtable=0x9e0000;
    constexpr uint32_t grid=0xa00000, columns=0xa01000, cells=0xa02000;
    constexpr uint32_t head=0xa03000, node=0xa04000, triangle=0xa05000;
    constexpr uint32_t bank=0xa10000, entries=0xa11000, vec=0xa12000, elem=0xa13000;
    constexpr uint32_t voiceMgr=0xa14000, voiceEntry=0xa15000;
    constexpr bool eigou=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t keyTable=eigou?0xdacu:0xbc0u;
    constexpr uint32_t phase=eigou?0x35cu:0x33cu, link=eigou?0x360u:0x340u;
    constexpr uint32_t resetField=eigou?0x720u:0x648u;
    constexpr uint32_t bankSlots[]{0,0x2e952c,0,0x2f75dc,0x2ea5dc};
    constexpr uint32_t vectorSlots[]{0,0x2d2e4c,0,0x2e0ecc,0x2d3ecc};
    constexpr uint32_t voiceSlots[]{0,0x2d2e50,0,0x2e0ed0,0x2d3ed0};
    constexpr uint32_t sceneSlots[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
    Env env; if(!env.ok) return; seedMap399(env);

    put32(map399+0xc,1); put32(map399+0x28,selected399);
    put32(game399+(eigou?0x308u:0x2b8u),2);
    put32(game399+0x17c,selected399); put32(game399+0x180,target399);
    put32(selected399+0x168,1); put32(target399+0x168,2);
    put32(selected399+0x174,1); put32(target399+0x174,2);
    for(uint32_t unit:{selected399,target399}) {
        put32(unit+targetActiveOff399,1); put32(unit+targetHealthOff399,100);
    }
    put32(selected399+0x1b0,floatBitsOf(500.f));
    put32(selected399+0x1b4,floatBitsOf(500.f));
    put32(target399+0x1b0,floatBitsOf(320.f));
    put32(target399+0x1b4,floatBitsOf(240.f));
    put32(target399+0x184,1); // Eigou-1's additional destination check.
    put32(game399+(eigou?0x76cu:0x6a8u)+5*4,0); // slot A
    put32(game399+(eigou?0x790u:0x6ccu)+5*4,0); // slot B
    put32(selected399+phase,0x12345678); put32(selected399+link,0x87654321);
    put32(selected399+resetField,0xdeadbeef);
    // If C01942 is called, its positive power and nonnegative index enable
    // the scene-record path, which would create the currently absent scene.
    put32(selected399+(eigou?0x21cu:0x210u),1);
    put32(selected399+(eigou?0x760u:0x680u),0);
    put32(game399+(eigou?0xd80u:0xb94u),1);
    put32(sceneSlots[GA2_DISC],0);

    put32(game399+keyTable+5*4,1); put32(keys399+5*4,0x12345678);
    put32(controls399,controller); put32(controls399+0x4c,1);
    vtableSlot(controller,vtable,0x10,8,stubAddress(0));
    stubs().results[0]={1};

    // The holder position (0,0) lies inside this populated grid triangle.
    put32(game399+(eigou?0x5c0u:0x520u),grid);
    put32(grid+4,8); put32(grid+8,8); put32(grid+0x1c,columns);
    put32(columns,cells); put32(cells+4,head); put32(head,node);
    put32(node,head); put32(node+8,triangle);
    put32(triangle,floatBitsOf(-1.f)); put32(triangle+8,floatBitsOf(-1.f));
    put32(triangle+0x10,floatBitsOf(1.f)); put32(triangle+0x18,floatBitsOf(-1.f));
    put32(triangle+0x20,floatBitsOf(0.f)); put32(triangle+0x28,floatBitsOf(1.f));
    put32(triangle+0xc,1);

    // Only voice entry 0x3e has a valid packed clip, so the voice slot's
    // recorded clip proves which voice was requested on both execution paths.
    put32(bankSlots[GA2_DISC],bank); put32(bank+0x94,entries);
    put32(bank+0x98,entries+0x3f*8);
    for(uint32_t i=0;i<0x3f;i++) put32(entries+i*8,0xffff0000u);
    put32(entries+0x3e*8,0); put32(entries+0x3e*8+4,0x35);
    put32(vectorSlots[GA2_DISC],vec); put32(vec+4,elem); put32(vec+8,elem+0x11c);
    put32(voiceSlots[GA2_DISC],voiceMgr); put32(voiceMgr+8,voiceEntry);
    put32(voiceEntry+0x10,0xdeadbeef);

    runMap399(env,guest);
    GA2T_CHECK(get32(map399+0x2c)==target399);
    GA2T_CHECK(get32(map399+0x20)==selected399 && get32(map399+0x24)==1);
    GA2T_CHECK(get32(selected399+phase)==0x12345678);
    GA2T_CHECK(get32(selected399+link)==0x87654321);
    GA2T_CHECK(get32(selected399+resetField)==0xdeadbeef);
    GA2T_CHECK(get32(sceneSlots[GA2_DISC])==0);
    GA2T_CHECK(get32(voiceEntry+0x10)==0x35);
    GA2T_CHECK(get32(map399+8)==1 && get32(map399+0xc)==0);
}
#endif
void fade399(bool guest,bool complete)
{
    Env env; if(!env.ok) return; seedMap399(env);
    put32(map399+0xc,5); put32(map399+8,99); put32(map399+0x28,0);
    put32(map399+0x34,11); put32(block399+0x150,0x12345678);
    put32(block399+4,floatBitsOf(complete?-10.f:0.f));
    put32(render399+0xd4,floatBitsOf(-5.f)); put32(flag399+flagWordOff399,0x102);
    runMap399(env,guest);
    if(complete) {
        GA2T_CHECK(get32(map399+8)==0 && get32(map399+0xc)==0);
        GA2T_CHECK(get32(map399+fadeOff399)==floatBitsOf(1.f));
        GA2T_CHECK(get32(render399+0xd4)==floatBitsOf(1.f));
        GA2T_CHECK(get32(block399+0x150)==0);
    } else {
        // 0 * 0x3f4ccccc + 0xbfffffff, negated and divided by 10.
        const float negativeTwo=floatOf(0xbfffffffu);
        const float expected=-negativeTwo/10.f;
        GA2T_CHECK(get32(map399+8)==5 && get32(map399+0xc)==5);
        GA2T_CHECK(get32(map399+fadeOff399)==floatBitsOf(expected));
        GA2T_CHECK(get32(render399+0xd4)==floatBitsOf(expected));
        GA2T_CHECK(get32(block399+0x150)==0x12345678);
    }
    GA2T_CHECK(get32(flag399+flagWordOff399)==0x100);
}
}
int runW399Map()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        disabled399(guest);
        for(uint32_t state:{11u,0xffffffffu}) unhandled399(guest,state);
        controller399(guest,0); controller399(guest,1);
        for(uint32_t flag:{0u,1u}) initial399(guest,flag);
        for(uint32_t state:{1u,2u}) for(bool alive:{false,true}) targetState399(guest,state,alive);
        fade399(guest,false); fade399(guest,true);
#if !GA2_FAMILY_IS(A)
        unmatchedDestination399(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW399Map);
}
GA2_END_DISC_NS
