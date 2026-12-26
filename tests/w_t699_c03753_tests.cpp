#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kEntry=0x20dc50u;
constexpr uint32_t kHandleSlot=0x2e0a40u,kInterfaceSlot=0x2feff0u,kEventSlot=0x2feff8u,kListedSlot=0x2f80c0u,kFrameworkSlot=0x2fe2e4u;
constexpr uint32_t kSelf=0x00960000u,kHandles=0x00961000u,kSlots=0x00962000u,kGenerations=0x00962100u;
constexpr uint32_t kInterface=0x00963000u,kEventManager=0x00964000u,kPanel=0x00965000u,kEvent=0x00966000u;
constexpr uint32_t kNested=0x00967000u,kListed=0x00968000u,kIndices=0x00969000u,
    kFramework=0x0096a000u,kElement=0x0096b000u,kEntries=0x0096c000u;

void idleReady(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf),0,0x180u);
    std::memset(mem(kHandles),0,0x100u);
    std::memset(mem(kInterface),0,0x80u);
    std::memset(mem(kEventManager),0,0x80u);
    std::memset(mem(kPanel),0,0x800u);
    std::memset(mem(kNested),0,0x1d00u);

    put32(kHandleSlot,kHandles);
    put32(kHandles+4u,kSlots); put32(kHandles+8u,kSlots+8u); put32(kHandles+0x14u,kGenerations);
    put32(kGenerations+4u,1u); put32(kGenerations+8u,1u);
    put32(kSlots+4u,kPanel); put32(kSlots+8u,kEvent);
    put32(kInterfaceSlot,kInterface); put32(kInterface+4u,0x00010001u);
    put32(kEventSlot,kEventManager); put32(kEventManager+0x18u,0x00010002u);
    put32(kListedSlot,kListed);
    put32(kFrameworkSlot,kFramework); put32(kFramework+0x24u,kElement);
    put32(kElement+0x48u,kEntries);
    put32(kPanel+0x6a8u,kNested); put32(kNested+0x1c0cu,0u);
    put32(kPanel+0x48u,0x110u); put32(kPanel+0x4cu,1u);
    put32(kSelf+4u,0u); put32(kSelf+0xecu,0xffffffffu);
    put32(kSelf+0x124u,0u); put32(kSelf+0x128u,0u);
    put32(kIndices,7u); put32(kIndices+4u,9u);

    const uint32_t sp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint32_t result=static_cast<uint32_t>(invoke<&C03753>(env,guest,kEntry,gptr<void>(kSelf),
        gptr<void>(kIndices),uint64_t(1u),int32_t(2),gptr<const uint32_t>(kIndices)));
    GA2T_CHECK(result==1u);
    GA2T_CHECK(get(env.ctx,29u)==sp && env.preserved());
    GA2T_CHECK(get64(sp-0x80u+0x70u)==pattern(30u));
    GA2T_CHECK(get64(sp-0x80u+0x78u)==kReturn);
    GA2T_CHECK(get32(sp-0x80u+0x20u)==kIndices);
    GA2T_CHECK(get32(sp-0x80u+0x24u)==2u);
    GA2T_CHECK(get32(kSelf+4u)==0u);
    GA2T_CHECK(get32(kSelf+0x124u)==0u && get32(kSelf+0x128u)==0u);
}
}}
namespace tests {
int runW699C03753()
{
    const int before=::ga2test::counters().failures;
    idleReady(false); idleReady(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW699C03753);
}
GA2_END_DISC_NS
#endif
