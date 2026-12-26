#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t kSelf=0x00960000u;
constexpr uint32_t kEntry[5]={0x1e4b50u,0x1fd170u,0x1e65f8u,0x2079a8u,0x1fdd50u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kBitOffset[5]={0x134u,0x1804u,0x13cu,0x1b3cu,0x1808u};
void completed(bool guest)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    constexpr uint32_t scene=0x00980000u, child=0x00981000u;
    store<uint32_t>(kSceneSlot[GA2_DISC],scene);store<uint32_t>(scene+0x1cu,child);
    store<uint32_t>(child+kBitOffset[GA2_DISC],0u);
    std::memset(mem(kSelf),0,0x80u);store<uint32_t>(kSelf+0x5cu,1u);
    const uint32_t result=invoke<&Game_LoadAdvParticleEvent_C03674>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf),7u,0);
    GA2T_CHECK(result==0u);GA2T_CHECK(load<uint32_t>(kSelf+0x5cu)==1u);
    GA2T_CHECK((load<uint32_t>(child+kBitOffset[GA2_DISC])&2u)!=0u);GA2T_CHECK(e.preserved());
}
}}
namespace tests {int runW657C03674(){int before=::ga2test::counters().failures;completed(false);completed(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW657C03674);}
GA2_END_DISC_NS
