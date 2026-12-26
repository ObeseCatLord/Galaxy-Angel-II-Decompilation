#include "ga2gen.h"
#include "ga2/data_addr_wave_t30.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t kSlot[5]={0x2cdb80u,0x2ea1b0u,0x2cf6a0u,0x2f82b0u,0x2eb260u};
constexpr uint32_t kTableSlot[5]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t kInterfaceSlot[5]={0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kIndexOffset[5]={0x5c54u,0x7324u,0x5c5cu,0x769cu,0x7328u};
constexpr uint32_t kEntry[5]={0x149560u,0x14c7c8u,0x149dc8u,0x14dc68u,0x14d3e0u};
constexpr uint32_t kInput=0x00962000u,kObject=0x00962100u,kTable=0x00962200u,kSlots=0x00962300u;
constexpr uint32_t kGenerations=0x00962400u,kManager=0x00962500u,kNode9=0x00962600u,kNode10=0x00962700u;
constexpr uint32_t kScene=0x00962800u,kSceneData=0x00963000u;
void one(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(kData_PostEffectGlobalReturn_t30,0u);
    std::memset(mem(kObject),0,0x120u); std::memset(mem(kTable),0,0x40u);
    std::memset(mem(kSlots),0,0x40u); std::memset(mem(kGenerations),0,0x40u);
    std::memset(mem(kManager),0,0x90u); std::memset(mem(kNode9),0,0x100u); std::memset(mem(kNode10),0,0x100u);
    put32(kTable+4u,kSlots); put32(kTable+8u,kSlots+0x40u); put32(kTable+0x14u,kGenerations);
    put32(kGenerations+4u,1u); put32(kGenerations+8u,1u);
    put32(kSlots+4u,kNode9); put32(kSlots+8u,kNode10);
    put32(kManager+4u+9u*4u,0x00010001u); put32(kManager+4u+10u*4u,0x00010002u);
    put32(kNode9+0x6cu,1u); put32(kNode10+0x6cu,1u);
    put32(kNode9+0x70u,0x0fu); put32(kNode10+0x70u,0x0fu);
    put32(kTableSlot[GA2_DISC],kTable); put32(kInterfaceSlot[GA2_DISC],kManager);
    if(GA2_DISC_IS(EIGOU_1)) {
        std::memset(mem(kScene),0,kIndexOffset[GA2_DISC]+0x140u);
        put32(kScene+0x1cu,kSceneData); put32(kSceneData+kIndexOffset[GA2_DISC]+0x33u*4u,0u);
        put32(kSceneSlot[GA2_DISC],kScene);
    }
    put32(kSlot[GA2_DISC],kObject);
    put32(kObject+0xa0u,1u);
    const uint32_t oldSp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t oldRa=get(env.ctx,31u);
    (void)invoke<&CScene_Adv_vfn_4_C01264>(env,guest,kEntry[GA2_DISC],gptr<void>(kInput),0x1234u);
    GA2T_CHECK(load<uint32_t>(kObject+0xa0u)==0u);
    GA2T_CHECK(load<uint32_t>(kNode9+0x74u)==2u);
    GA2T_CHECK(load<uint32_t>(kSlot[GA2_DISC])==kObject);
    GA2T_CHECK(get(env.ctx,29u)==oldSp && get(env.ctx,31u)==oldRa && env.preserved());
}
}}
namespace tests {
int runW735C01264(){const int before=::ga2test::counters().failures;one(false);one(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW735C01264);
}
GA2_END_DISC_NS
