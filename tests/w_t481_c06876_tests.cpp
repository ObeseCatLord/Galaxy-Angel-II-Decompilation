#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]{0x17c688u,0x17e128u};
constexpr uint32_t self=0x00900000u, record=0x00910000u, source=0x00920000u;
constexpr uint32_t thresholdAddress=GA2_DISC_IS(ZETTAI)?0x2cd1c8u:0x2cece8u;

struct Case {
    uint32_t state;
    uint32_t sourcePtr;
    uint32_t active;
    int32_t hp;
    int32_t budget;
    int32_t required;
    float timer;
    float delta;
    float threshold;
    uint32_t expectedState;
    uint32_t expectedTimer;
};

void runCase(Env &env,bool guest,const Case &c)
{
    clearArena();
    env.prepare();
    put32(self+0x9b0u,0xa5a5a5a5u);
    put32(self+0x9b4u,floatBitsOf(c.timer));
    put32(self+0x9b8u,0u);
    put32(self+0x9bcu,record);
    put32(self+0x2fcu,c.sourcePtr);
    put32(self+0x1dcu,static_cast<uint32_t>(c.budget));
    put32(record+4u,c.state);
    put32(record+0x1cu,static_cast<uint32_t>(c.required));
    put32(source+0x364u,c.active);
    put32(source+0x1d0u,static_cast<uint32_t>(c.hp));
    put32(thresholdAddress,floatBitsOf(c.threshold));
    env.ctx.f[12]=c.delta;
    const uint64_t s0=pattern(16u),s1=pattern(17u),ra=kReturn;
    const uint32_t f20=floatBitsOf(env.ctx.f[20]);
    if(guest) {
        set(env.ctx,4u,self);
        env.ctx.pc=entries[GA2_DISC==0u?0u:1u];
        ::ga2::abi::callin<&C06876,0u>(::ga2::g_arena,&env.ctx,&env.scope.runtime);
        GA2T_CHECK(env.ctx.pc==static_cast<uint32_t>(kReturn));
    } else {
        env.ctx.pc=0x00400100u;
        C06876(gptr<void>(self),c.delta);
    }

    GA2T_CHECK(t115test::get(env.ctx,29u)==kStack);
    GA2T_CHECK(t115test::get(env.ctx,16u)==s0 && t115test::get(env.ctx,17u)==s1);
    GA2T_CHECK(t115test::get(env.ctx,31u)==ra);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20])==f20);
    GA2T_CHECK(get32(self+0x9b4u)==c.expectedTimer);
    GA2T_CHECK(get32(self+0x9b0u)==c.expectedState);
    const uint32_t frame=kStack-0x20u;
    GA2T_CHECK(get64(frame)==s0);
    GA2T_CHECK(get64(frame+8u)==s1);
    // A typed call through the comparison bridge saves its return trampoline.
    uint64_t savedLink=ra;
#ifdef runNative
    if(!guest && ::origcheck::find(reinterpret_cast<void *>(&C06876))) savedLink=0x10u;
#endif
    GA2T_CHECK(get64(frame+0x10u)==savedLink);
    GA2T_CHECK(get32(frame+0x18u)==f20);
    GA2T_CHECK(env.preserved());
}
}

int runW481C06876()
{
    const int before=::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if(env.ok) {
        const Case cases[]{
            // State mismatch still runs the add.s delay slot and changes only the timer.
            {6u,0u,0u,0,0,0,1.25f,0.5f,4.0f,0xa5a5a5a5u,floatBitsOf(1.75f)},
            // A state-7 record with no source takes the reset-state path.
            {7u,0u,0u,0,4,4,0.25f,0.5f,4.0f,3u,0u},
            // Each of the source guards independently resets state and timer.
            {7u,source,0u,9,4,4,0.25f,0.5f,4.0f,3u,0u},
            {7u,source,1u,0,4,4,0.25f,0.5f,4.0f,3u,0u},
            {7u,source,1u,9,3,4,0.25f,0.5f,4.0f,3u,0u},
            // Eligible, not started, and below the threshold: return with the accumulated timer intact.
            {7u,source,1u,9,4,4,0.25f,0.5f,4.0f,0xa5a5a5a5u,floatBitsOf(0.75f)},
        };
        for(bool guest : {false,true})
            for(const Case &c : cases)
                runCase(env,guest,c);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW481C06876);
#endif
}
GA2_END_DISC_NS
