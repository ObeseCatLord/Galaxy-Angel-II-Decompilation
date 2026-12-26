#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t kEntry[5]={0x1fb390u,0x214940u,0x1fce38u,0x2212b8u,0x2156a0u};
constexpr uint32_t kHandleSlot[5]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t kEventSlot[5]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t kInterfaceSlot[5]={0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
constexpr uint32_t kSelf=0x00970000u;
constexpr uint32_t kList=0x00971000u;

void emptyList(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf),0,0x80u);
    std::memset(mem(kList),0,0x40u);
    put32(kSelf+4u,kList);
    put32(kSelf+0xcu,0x7e31a9c4u);
    put32(kList+0x10u,kList+0x10u);
    put32(kList+0x14u,kList+0x10u);
    put32(kList+0x18u,0u);
    store<uint32_t>(kHandleSlot[GA2_DISC],0u);
    store<uint32_t>(kEventSlot[GA2_DISC],0u);
    store<uint32_t>(kInterfaceSlot[GA2_DISC],0u);

    const uint32_t sp=static_cast<uint32_t>(get(env.ctx,29u));
    (void)invoke<&C04002>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),int64_t(-1));
    GA2T_CHECK(get(env.ctx,29u)==sp && env.preserved());
    (void)invoke<&C04002>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),int64_t(0));
    GA2T_CHECK(get(env.ctx,29u)==sp && env.preserved());
    GA2T_CHECK(load<uint32_t>(kSelf+4u)==kList);
    GA2T_CHECK(load<uint32_t>(kSelf+0xcu)==0x7e31a9c4u);
    GA2T_CHECK(load<uint32_t>(kHandleSlot[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kEventSlot[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kInterfaceSlot[GA2_DISC])==0u);
}
}}
namespace tests {
int runW731C04002()
{
    const int before=::ga2test::counters().failures;
    emptyList(false);
    emptyList(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW731C04002);
}
GA2_END_DISC_NS
