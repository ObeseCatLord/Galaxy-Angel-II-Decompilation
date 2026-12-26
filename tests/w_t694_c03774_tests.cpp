#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t kEntry=0x211028u,kListedSlot=0x2f80c0u;
constexpr uint32_t kSelf=0x00970000u,kValues=0x00971000u,kPair=0x00972000u,kOwner=0x00973000u,kNode=0x00974000u;
void invalidCount(bool guest,uint64_t count){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();e.prepare();std::memset(mem(kSelf),0,0x100u);put32(kSelf+4u,0x12345678u);const uint32_t sp=get(e.ctx,29u);
 const uint32_t result=invoke<&C03774>(e,guest,kEntry,gptr<void>(kSelf),0xfeedu,1u,count,gptr<const uint32_t>(0u));
 GA2T_CHECK(result==4u&&get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());GA2T_CHECK(get64(sp-8u)==kReturn&&load<uint32_t>(kSelf+4u)==0x12345678u);
}
void noReadyListedNodes(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();e.prepare();
 std::memset(mem(kSelf),0,0x100u);std::memset(mem(kPair),0,0x20u);std::memset(mem(kOwner),0,0x200u);std::memset(mem(kNode),0,0x120u);
 put32(kListedSlot,kPair);put32(kPair,kOwner);put32(kPair+4u,kOwner+0x300u);
 put32(kOwner+0x78u,kNode+0x88u);put32(kNode+0x88u,kOwner+0x78u);put32(kNode+0x90u,4u);put32(kNode+0x94u,1u);
 put16(kSelf+6u,0u);put32(kSelf+4u,0x2468ace0u);put32(kValues,0x12345678u);put32(kValues+4u,0x87654321u);
 const uint32_t sp=get(e.ctx,29u);const uint32_t result=invoke<&C03774>(e,guest,kEntry,gptr<void>(kSelf),0xfeedu,1u,2u,gptr<const uint32_t>(kValues));
 GA2T_CHECK(result==1u&&get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());GA2T_CHECK(get64(sp-8u)==kReturn);
 GA2T_CHECK(load<uint32_t>(kSelf+4u)==0x2468ace0u&&load<uint32_t>(kNode+0x90u)==4u&&load<uint32_t>(kNode+0x94u)==1u);
}
}}
namespace tests {int runW694C03774(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){invalidCount(guest,1u);invalidCount(guest,7u);noReadyListedNodes(guest);}return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW694C03774);}
GA2_END_DISC_NS
#endif
