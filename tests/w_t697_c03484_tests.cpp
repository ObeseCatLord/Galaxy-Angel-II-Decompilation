#include "w_t181_support.h"
#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::load;
constexpr uint32_t kEntry[5]={0x001d8d40u,0x001f13e0u,0x001da7e8u,0x001fb718u,0x001f1fc0u};
constexpr uint32_t kDb[5]={0x002d4820u,0x002f0e70u,0x002d6320u,0x002ff000u,0x002f1f30u};
constexpr uint32_t kSceneOwner[5]={0x002b6640u,0x002d2b40u,0x002b8140u,0x002e0bc0u,0x002d3bc0u};
constexpr uint32_t kSelf=0x00b00000u, kOwner=0x00b10000u, kSlots=0x00b11000u;

void run(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();t181test::seedHeap(kData_Heap_t181,0x00a00000u,0x40000u);
    put32(kDb[GA2_DISC],0u);
    put32(kSceneOwner[GA2_DISC],kOwner); put32(kOwner+0x0cu,kSlots);
    put32(kSlots+4u,0u);
    for(uint32_t i=0;i<16u;i++) put32(kSelf+0x4cu+i*4u,0xdead0000u+i);
    const uint32_t oldSp=get(env.ctx,29u);
    invoke<&C03484>(env,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf));
    for(uint32_t i=0;i<16u;i++) GA2T_CHECK(load<uint32_t>(kSelf+0x4cu+i*4u)==0u);
    GA2T_CHECK(load<uint32_t>(kOwner+0x10u)==0u && load<uint32_t>(kSlots+0x18u)==0xffffffffu && load<uint32_t>(kSlots+4u)!=0u);
    GA2T_CHECK(get(env.ctx,29u)==oldSp);
    GA2T_CHECK(load<uint64_t>(oldSp-0x250u+0x1f0u)==pattern(16u));
    GA2T_CHECK(load<uint64_t>(oldSp-0x250u+0x1f8u)==pattern(17u));
    GA2T_CHECK(load<uint64_t>(oldSp-0x250u+0x230u)==pattern(30u));
    GA2T_CHECK(load<uint64_t>(oldSp-0x250u+0x238u)==kReturn);
    GA2T_CHECK(env.preserved());
}
}}
namespace tests {
int runW697C03484(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW697C03484);
}
GA2_END_DISC_NS
