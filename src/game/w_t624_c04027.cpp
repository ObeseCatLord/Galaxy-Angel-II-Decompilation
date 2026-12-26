#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace {
constexpr uint32_t kAfterC04004[5]={0x1fc5b8u,0x215b68u,0x1fe060u,0x2224e0u,0x2168c8u};
constexpr uint32_t kAfterC04005[5]={0x1fc5c8u,0x215b78u,0x1fe070u,0x2224f0u,0x2168d8u};
constexpr uint32_t kAfterC04035[5]={0x1fc5d8u,0x215b88u,0x1fe080u,0x222500u,0x2168e8u};
constexpr uint32_t kAfterC04006[5]={0x1fc5e0u,0x215b90u,0x1fe088u,0x222508u,0x2168f0u};
void setRa(uint64_t v){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],v);}
}
// orig zettai 0x1fc568, mugen-1 0x215b18, mugen-2 0x1fe010, eigou-1 0x222490, eigou-2 0x216878; cluster C04027
// Dispatch actions 0, 1 and 2 to their corresponding builders, then always recompute the checklist sum.
void Game_DispatchRamblingRenderAction_C04027(gptr<void> self,uint64_t action)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    if(action==1u){setRa(kAfterC04005[GA2_DISC]);C04005(self);}
    else if(static_cast<int32_t>(static_cast<uint32_t>(action))<2){if(action==0u){setRa(kAfterC04004[GA2_DISC]);C04004(self);}}
    else if(action==2u){setRa(kAfterC04035[GA2_DISC]);C04035(self);}
    setRa(kAfterC04006[GA2_DISC]);Game_CheckListValueSum_C04006(self);
    setRa(callerRa);
}
GA2_END_DISC_NS
