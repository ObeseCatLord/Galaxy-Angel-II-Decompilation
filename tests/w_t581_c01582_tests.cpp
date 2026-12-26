#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t104.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test; using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x159de8u,kSceneG=0x2d3be8u,kEventG=0x2d4814u,kHandlesG=0x2b64c0u,kSceneWord=0x5d74u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x1607a0u,kSceneG=0x2f01e8u,kEventG=0x2f0e68u,kHandlesG=0x2d29c0u,kSceneWord=0x7444u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x15b888u,kSceneG=0x2d56e8u,kEventG=0x2d6314u,kHandlesG=0x2b7fc0u,kSceneWord=0x5d7cu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x162898u,kSceneG=0x2fe2e8u,kEventG=0x2feff8u,kHandlesG=0x2e0a40u,kSceneWord=0x77bcu;
#else
constexpr uint32_t kEntry=0x161218u,kSceneG=0x2f12a8u,kEventG=0x2f1f28u,kHandlesG=0x2d3a40u,kSceneWord=0x7448u;
#endif
constexpr uint32_t kSelf=0x00c20000u,kOut=kSelf+0x4f40u,kScene=0x00c30000u,kSceneObj=0x00c31000u,kEvent=0x00c32000u,kTable=0x00c33000u,kState=0x00c34000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kClear=0xa20u;
#else
constexpr uint32_t kClear=0x9e0u;
#endif
void p32(uint32_t a,uint32_t v){std::memcpy(mem(a),&v,4);} uint32_t g32(uint32_t a){uint32_t v;std::memcpy(&v,mem(a),4);return v;} uint64_t g64(uint32_t a){uint64_t v;std::memcpy(&v,mem(a),8);return v;}
void run(bool guest)
{
    Env env;GA2T_CHECK(env.ok);if(!env.ok)return;env.prepare();installArena();
    std::memset(mem(kOut),0xa5,kClear);std::memset(mem(kScene),0,0x40);std::memset(mem(kSceneObj),0,0x100);std::memset(mem(kEvent),0,0x300);std::memset(mem(kTable),0,0x1500);std::memset(mem(kState),0,0x100);
    p32(kSceneG,kScene);p32(kScene+0x1c,kSceneObj);p32(kSceneObj+kSceneWord,0x12345678u);p32(kEventG,kEvent);p32(kHandlesG,kTable);
    p32(kData_Ptr_StateOwner_t104,kState);p32(kState+0x4c,5u);
    const uint32_t sp=get(env.ctx,29u);
    (void)invoke<&C01582>(env,guest,kEntry,gptr<void>(kSelf));
    GA2T_CHECK(get(env.ctx,29u)==sp);GA2T_CHECK(env.preserved());
    GA2T_CHECK(g32(kOut)==0x0eu&&g32(kOut+4u)==0x10u);
    GA2T_CHECK(g32(kOut+0x10u)==0x0eu&&g32(kOut+0x14u)==0x10u);
    for(uint32_t i=0x20u;i<kClear;++i)GA2T_CHECK(mem(kOut+i)[0]==0u);
    GA2T_CHECK(g64(sp-0x10u)==pattern(16u));GA2T_CHECK(g64(sp-8u)==kReturn);
}
}
int runW581C01582(){const int before=counters().failures;run(false);run(true);return counters().failures-before;}
GA2T_REGISTER(runW581C01582);
}
GA2_END_DISC_NS
#endif
