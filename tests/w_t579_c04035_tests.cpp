#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x1fc958u,kSceneG=0x2d3be8u,kEventG=0x2d4814u,kHandlesG=0x2b64c0u,kSceneWord=0x5d74u,kTable=0x2e5f88u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x215f08u,kSceneG=0x2f01e8u,kEventG=0x2f0e68u,kHandlesG=0x2d29c0u,kSceneWord=0x7444u,kTable=0x303718u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x1fe400u,kSceneG=0x2d56e8u,kEventG=0x2d6314u,kHandlesG=0x2b7fc0u,kSceneWord=0x5d7cu,kTable=0x2e7c28u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x222880u,kSceneG=0x2fe2e8u,kEventG=0x2feff8u,kHandlesG=0x2e0a40u,kSceneWord=0x77bcu,kTable=0x311f58u;
#else
constexpr uint32_t kEntry=0x216c68u,kSceneG=0x2f12a8u,kEventG=0x2f1f28u,kHandlesG=0x2d3a40u,kSceneWord=0x7448u,kTable=0x304b98u;
#endif
constexpr uint32_t kSelf=0x00c20000u,kRing=0x00c21000u,kList=0x00c22000u,kBase=0x00c30000u,kScene=0x00c40000u,kSceneObj=0x00c41000u,kEvent=0x00c42000u,kHandles=0x00c43000u,kSlots=0x00c44000u,kGenerations=0x00c45000u,kValue=0x00c46000u;
void p32(uint32_t a,uint32_t v){std::memcpy(mem(a),&v,4);} uint32_t g32(uint32_t a){uint32_t v;std::memcpy(&v,mem(a),4);return v;} uint64_t g64(uint32_t a){uint64_t v;std::memcpy(&v,mem(a),8);return v;}
void seed()
{
    installArena();
    std::memset(mem(kSelf),0,0x40); std::memset(mem(kRing),0,0x50); std::memset(mem(kList),0,0x40);
    std::memset(mem(kScene),0,0x40); std::memset(mem(kSceneObj),0,0x100); std::memset(mem(kEvent),0,0x300); std::memset(mem(kHandles),0,0x100);std::memset(mem(kSlots),0,0x40);std::memset(mem(kGenerations),0,0x40);std::memset(mem(kValue),0,0x300);
    std::memset(mem(kTable),0,0x58);
    p32(kSelf+4,kRing); p32(kSelf+0x10,0xffffffffu);
    p32(kRing+0x20,kList); p32(kRing+0x28,kBase); p32(kRing+0x2c,0x1000); p32(kRing+0x30,kBase); p32(kRing+0x34,kBase+0x800); p32(kRing+0x38,0);
    p32(kList+0x10,kList+0x10); p32(kList+0x14,kList+0x10);
    p32(kSceneG,kScene); p32(kScene+0x1c,kSceneObj); p32(kSceneObj+kSceneWord,0x56781234u);
    p32(kEventG,kEvent); p32(kHandlesG,kHandles);p32(kHandles+4,kSlots);p32(kHandles+8,kSlots+24);p32(kHandles+0x14,kGenerations);for(uint32_t i=0;i<6u;++i)p32(kGenerations+4u*i,1u);for(uint32_t i=0;i<6u;++i)p32(kSlots+4u*i,kValue);p32(kEvent+0x24,0x00010002u);p32(kValue+0x228,0x00001234u);p32(kEvent+0x48,0x3f800000u);p32(kEvent+0x58,0x40000000u);p32(kEvent+0x5c,0x40400000u);
}
void run(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return; env.prepare(); seed();
    const uint32_t sp=get(env.ctx,29u); const uint32_t before=g32(kSelf+0x10u);
    (void)invoke<&C04035>(env,guest,kEntry,gptr<void>(kSelf));
    GA2T_CHECK(get(env.ctx,29u)==sp); GA2T_CHECK(env.preserved());
    GA2T_CHECK(g32(kSelf+0x10u)==before+1u);
    GA2T_CHECK(g32(kRing+0x20u)==kList); // listed node was cleared and cursor advanced to its sentinel
    GA2T_CHECK((g32(kBase+8u)&1u)==0u);
    GA2T_CHECK(g64(sp-0x10u)==pattern(16u)); GA2T_CHECK(g64(sp-8u)==kReturn);
}
}
int runW579C04035(){const int before=counters().failures;run(false);run(true);return counters().failures-before;}
GA2T_REGISTER(runW579C04035);
}
GA2_END_DISC_NS
#endif
