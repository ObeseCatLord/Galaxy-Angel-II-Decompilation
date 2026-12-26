#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry[5]={0x1e8688u,0x200d68u,0x1ea130u,0u,0x201968u};
constexpr uint32_t kMode2Limit[5]={0x57u,0x57u,0x57u,0u,0x6cu};
constexpr uint32_t kOrdinaryLimit[5]={0x63u,0x6bu,0x63u,0u,0x6cu};
constexpr uint32_t kCaller=0x00960000u;
constexpr uint32_t kArgs=0x00961000u;
constexpr uint32_t kOutput=0x00962000u;
constexpr uint32_t kEvent=0x00963000u;
constexpr uint32_t kOutputSentinel=0x91a2b3c4u;
constexpr uint32_t kEventFlagSentinel=0x5a6b7c8du;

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
    put32(kArgs+8u,0xdeadbeefu);
    put32(kOutput,kOutputSentinel);
    put32(kEvent+0xf4u,kEventFlagSentinel);
}

void checkFrameAndRegisters(Env &env,uint32_t oldSp,const uint64_t before[32])
{
    const uint32_t base=oldSp-0x50u;
    for(uint32_t reg=16u;reg<=23u;++reg) {
        GA2T_CHECK(load<uint64_t>(base+8u*(reg-16u))==pattern(reg));
        GA2T_CHECK(get(env.ctx,reg)==before[reg]);
    }
    GA2T_CHECK(load<uint64_t>(base+0x40u)==pattern(30u));
    GA2T_CHECK(load<uint64_t>(base+0x48u)==kReturn);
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
    const uint64_t result=invoke<&C07215>(env,guest,kEntry[GA2_DISC],
        gptr<void>(kCaller),mode,opcode,count,gptr<int32_t>(kArgs),
        gptr<int32_t>(kOutput),gptr<void>(kEvent));
    checkFrameAndRegisters(env,oldSp,before);
    return result;
}

void mode2Dispatch(bool guest,uint64_t opcode,uint64_t expected)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    GA2T_CHECK(opcode<kMode2Limit[GA2_DISC] || opcode==kMode2Limit[GA2_DISC]);
    const uint64_t result=invokeCase(env,guest,2u,opcode,0x1122334455667788ll);
    GA2T_CHECK(result==expected);
    // The mode-2 table exits before the ordinary tail's event-flag update.
    GA2T_CHECK(load<uint32_t>(kOutput)==kOutputSentinel);
    GA2T_CHECK(load<uint32_t>(kEvent+0xf4u)==kEventFlagSentinel);
    GA2T_CHECK(load<uint32_t>(kCaller)==0x1234abcdu);
    GA2T_CHECK(load<uint32_t>(kArgs)==0x13579bdfu);
    GA2T_CHECK(load<uint32_t>(kArgs+4u)==0x2468ace0u);
}

void ordinaryNonzeroSafe(bool guest,uint64_t mode)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    // Mode zero rejects count 3 at C03794 and mode one rejects an empty parameter array. Each
    // returns 4 before touching the event object or config words.
    const uint64_t result=invokeCase(env,guest,mode,mode==0?0x20u:0x13u,mode==0?3:0);
    GA2T_CHECK(result==4u);
    GA2T_CHECK(load<uint32_t>(kOutput)==kOutputSentinel);
    GA2T_CHECK(load<uint32_t>(kEvent+0xf4u)==kEventFlagSentinel);
    GA2T_CHECK(load<uint32_t>(kArgs)==0x13579bdfu);
    GA2T_CHECK(load<uint32_t>(kArgs+4u)==0x2468ace0u);
}

void parameterCases716(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    constexpr uint32_t event=0x910000u, args=0x920000u, output=0x930000u;
    for(uint64_t mode : {0ull,2ull}) {
        for(uint64_t opcode : {0x13ull,0x14ull,0x56ull,0x52ull}) {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            put32(event+0xf0u,0x76543210u);
            put32(event+0xf4u,0x81234567u);
            const uint32_t skip=opcode==0x56?4u:0u;
            put32(args,1u);
            put32(args+skip,0x12ab4567u);
            put32(args+skip+4u,0x789abcdeu);
            put32(args+skip+8u,111u);
            put32(args+skip+12u,107u);
            const int64_t words=opcode==0x52?0:(skip?5:4);
            const uint64_t result=invoke<&C07215>(env,guest,kEntry[GA2_DISC],gptr<void>(0x900000u),
                mode,opcode,words,gptr<int32_t>(args),gptr<int32_t>(output),gptr<void>(event));
            GA2T_CHECK(result==0u && env.preserved());
            GA2T_CHECK(get32(event+0xf0u)==0x76543210u && get32(event+0xf4u)==0x81234567u);
            if(opcode==0x52) {
                GA2T_CHECK(get32(output)==0x81234567u);
            } else {
                GA2T_CHECK(get32(event+0xb0u)==0x4567u && get32(event+0xb8u)==0xabu);
                GA2T_CHECK(get32(event+0xb4u)==0x789abcdeu);
                GA2T_CHECK(get32(event+0xbcu)==(skip?1u:opcode==0x14?2u:0u));
                GA2T_CHECK(get32(event+0xc0u)==111u && get32(event+0xc4u)==100u);
            }
        }
    }
}

void pending716(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    constexpr uint32_t frameworks[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    constexpr uint32_t fw=0x970000u, child=0x971000u, keys=0x972000u, obj=0x973000u, vt=0x974000u;
    put32(frameworks[GA2_DISC],fw); put32(fw+0x24u,child);
    put32(child+0x48u,keys); put32(child+0x4cu,1u); put32(keys+0x28u,0x12345678u);
    put32(child,obj); put32(obj,vt); put16(vt+0x10u,0u); put32(vt+0x14u,stubAddress(0));
    put32(kEvent+0xf0u,1u); stubs().results[0]={1u};
    const uint64_t result=invokeCase(env,guest,0u,0x18u,2);
    GA2T_CHECK(result==2u && stubs().served[0]==1u);
    GA2T_CHECK(get32(kEvent+0xf0u)==0u && get32(kEvent+0xf4u)==1u);
}

void ordinaryOutOfRange(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    seed(env);
    const uint64_t result=invokeCase(env,guest,1u,kOrdinaryLimit[GA2_DISC],3);
    GA2T_CHECK(result==0u);
    GA2T_CHECK(load<uint32_t>(kOutput)==kOutputSentinel);
    GA2T_CHECK(load<uint32_t>(kEvent+0xf4u)==kEventFlagSentinel);
}
}}
namespace tests {
int runW716C07215()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        mode2Dispatch(guest,3u,0u);
        mode2Dispatch(guest,8u,0u);
        mode2Dispatch(guest,0x27u,5u);
        mode2Dispatch(guest,0x2eu,5u);
        mode2Dispatch(guest,kMode2Limit[GA2_DISC],0u);
        ordinaryNonzeroSafe(guest,0u);
        ordinaryNonzeroSafe(guest,1u);
        ordinaryOutOfRange(guest);
        parameterCases716(guest);
        pending716(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW716C07215);
}
GA2_END_DISC_NS
#endif
