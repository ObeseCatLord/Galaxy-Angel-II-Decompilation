#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry[]{0x220878u,0x23a298u,0x222328u,0x246f98u,0x23b308u};
constexpr uint32_t kSelf=0x009a0000u,kHeader=0x009a1000u,kImage=0x009a2000u,kBytes=0x009a3000u,kStackBase=kHeader+0x30u;
void wrapperOneStep(bool guest,bool truncated)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf),0,0x80u); std::memset(mem(kHeader),0,0x60u);
    put32(kSelf,0u); put32(kSelf+4u,kStackBase); put32(kSelf+8u,8u);
    put32(kSelf+0x0cu,kStackBase); put32(kSelf+0x10u,kStackBase); put32(kSelf+0x18u,kStackBase);
    put32(kSelf+0x1cu,kHeader); put32(kSelf+0x20u,0u); put32(kSelf+0x24u,0x12345678u);
    put32(kSelf+0x30u,1u); put32(kSelf+0x5cu,0xffffffffu);
    put32(kHeader+0x24u,kImage); put32(kImage+0x2cu,kBytes); put32(kImage+0x30u,truncated?1u:2u);
    mem(kBytes)[0]=5u; mem(kBytes)[1]=44u;
    const int32_t got=static_cast<int32_t>(invoke<&C04505>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf)));
    GA2T_CHECK(got==(truncated?2:1));
    GA2T_CHECK(get32(kSelf+0x30u)==(truncated?2u:1u) && get32(kSelf+0x2cu)==(truncated?9u:0u));
    GA2T_CHECK(get32(kSelf+0x20u)==(truncated?1u:2u));
    GA2T_CHECK(get32(kSelf+0x0cu)==kStackBase+4u);
    GA2T_CHECK(get32(kStackBase)==0x12345678u);
    GA2T_CHECK(env.preserved());
}
}
int runW582C04505()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { wrapperOneStep(guest,false); wrapperOneStep(guest,true); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW582C04505);
}
GA2_END_DISC_NS
