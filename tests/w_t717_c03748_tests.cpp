#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry=0x20b7a8u;
constexpr uint32_t kMode2Limit=0x74u;
constexpr uint32_t kOrdinaryLimit=0x78u;
constexpr uint32_t kCaller=0x00960000u;
constexpr uint32_t kArgs=0x00961000u;
constexpr uint32_t kOutput=0x00962000u;
constexpr uint32_t kEvent=0x00963000u;
constexpr uint32_t kOutputSentinel=0x91a2b3c4u;

void seed(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kCaller),0,0x100u);
    std::memset(mem(kArgs),0,0x100u);
    std::memset(mem(kOutput),0,0x100u);
    std::memset(mem(kEvent),0,0x200u);
    put32(kCaller,0x1234abcdu);
    put32(kArgs,0x13579bdfu);
    put32(kArgs+4u,0x2468ace0u);
    put32(kOutput,kOutputSentinel);
}

void checkFrameAndRegisters(Env &env,uint32_t oldSp,const uint64_t before[32],uint32_t savedF20)
{
    const uint32_t base=oldSp-0x70u;
    constexpr uint32_t offsets[8]={0x10u,0x18u,0x20u,0x28u,0x30u,0x38u,0x40u,0x48u};
    for(uint32_t i=0;i<8u;++i) {
        const uint32_t reg=16u+i;
        GA2T_CHECK(load<uint64_t>(base+offsets[i])==pattern(reg));
        GA2T_CHECK(get(env.ctx,reg)==before[reg]);
    }
    GA2T_CHECK(load<uint64_t>(base+0x50u)==pattern(30u));
    GA2T_CHECK(load<uint64_t>(base+0x58u)==kReturn);
    GA2T_CHECK(load<uint32_t>(base+0x60u)==savedF20);
    uint32_t afterF20=0;
    std::memcpy(&afterF20,&env.ctx.f[20],sizeof(afterF20));
    GA2T_CHECK(afterF20==savedF20);
    GA2T_CHECK(get(env.ctx,30u)==before[30u]);
    GA2T_CHECK(get(env.ctx,31u)==before[31u]);
    GA2T_CHECK(get(env.ctx,29u)==oldSp);
    GA2T_CHECK(env.preserved());
}

uint64_t invokeCase(Env &env,bool guest,uint64_t mode,uint64_t opcode,int64_t count)
{
    uint64_t before[32]{};
    for(uint32_t reg=0;reg<32u;++reg) before[reg]=get(env.ctx,reg);
    const uint32_t oldSp=static_cast<uint32_t>(before[29u]);
    uint32_t savedF20=0;
    std::memcpy(&savedF20,&env.ctx.f[20],sizeof(savedF20));
    const uint64_t result=invoke<&C03748>(env,guest,kEntry,
        gptr<void>(kCaller),mode,opcode,count,gptr<int32_t>(kArgs),
        gptr<int32_t>(kOutput),gptr<void>(kEvent));
    checkFrameAndRegisters(env,oldSp,before,savedF20);
    return result;
}

void parameter717(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    put32(0x2fe2e4u,0x980000u);
    put32(0x980024u,0x981000u);
    put32(kEvent+0x118u,0x87654321u);
    const uint64_t result=invokeCase(env,guest,0u,0x52u,0);
    GA2T_CHECK(result==0u);
    GA2T_CHECK(get32(kOutput)==0x87654321u);
    GA2T_CHECK(get32(kEvent+0x118u)==0x87654321u);
    GA2T_CHECK(get32(kStack-0x70u)==0x52u);
}

void mode2Result(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    // Eigou-1's mode-2 table dispatches opcode 0x27 to the native return-5 path.
    const uint64_t result=invokeCase(env,guest,2u,0x27u,0x1122334455667788ll);
    GA2T_CHECK(result==5u);
    GA2T_CHECK(load<uint32_t>(kOutput)==kOutputSentinel);
    GA2T_CHECK(load<uint32_t>(kEvent+0x44u)==0u);
    GA2T_CHECK(load<uint32_t>(kEvent+0x130u)==0u);
    GA2T_CHECK(load<uint32_t>(kEvent+0x118u)==0u);
}

void mode2OutOfRange(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    const uint64_t result=invokeCase(env,guest,2u,kMode2Limit,0);
    GA2T_CHECK(result==0u);
    GA2T_CHECK(load<uint32_t>(kOutput)==kOutputSentinel);
    GA2T_CHECK(load<uint32_t>(kEvent+0x44u)==0u);
    GA2T_CHECK(load<uint32_t>(kEvent+0x130u)==0u);
}

void ordinaryOutOfRangeEndGuard(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    // Normal dispatch's shared end processing checks event+0x130. Value 1 takes
    // its early exit before resource setup, with the delay slot setting v0 to four.
    put32(kEvent+0x130u,1u);
    put32(kEvent+0x134u,0x3f800000u);
    put32(kEvent+0x118u,0x76543210u);
    const uint64_t result=invokeCase(env,guest,0u,kOrdinaryLimit,0);
    GA2T_CHECK(result==4u);
    GA2T_CHECK(load<uint32_t>(kOutput)==kOutputSentinel);
    GA2T_CHECK(load<uint32_t>(kEvent+0x130u)==1u);
    GA2T_CHECK(load<uint32_t>(kEvent+0x134u)==0x3f800000u);
    GA2T_CHECK(load<uint32_t>(kEvent+0x118u)==0x76543210u);
}
}}
namespace tests {
int runW717C03748()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        parameter717(guest);
        mode2Result(guest);
        mode2OutOfRange(guest);
        ordinaryOutOfRangeEndGuard(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW717C03748);
}
GA2_END_DISC_NS
#endif
