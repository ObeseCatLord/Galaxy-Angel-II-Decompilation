#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t3.h"
#include "common/w_t114_frame.h"
#include <cstdint>

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
namespace {
constexpr uint32_t kRa[5][8]={{0x182c0cu,0x182c20u,0x182c2cu,0x182c34u,0x182c40u,0x182c60u,0x0u,0x0u},{0u,0u,0u,0u,0u,0u,0u,0u},{0x1846acu,0x1846c0u,0x1846ccu,0x1846d4u,0x1846e0u,0x184700u,0x0u,0x0u},{0u,0u,0u,0u,0u,0u,0u,0u},{0u,0u,0u,0u,0u,0u,0u,0u}};
void setRa(uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value); }
}
// orig zettai 0x182bd0, mugen-2 0x184670; cluster C06907
void Game_OpenCgSetSelectedTransform_C06907(gptr<void> self,gptr<const char> path,uint32_t index) {
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1); w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3); w114::save(frame,0x30u,w114::kS4); w114::save(frame,0x38u,w114::kRa);
    const uint32_t d=GA2_DISC; const uint64_t callerRa=w114::reg(w114::kRa);
    setRa(kRa[d][0]); const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t manager=Game_GetWord458(gptr<void>(game));
    setRa(kRa[d][1]); const auto opened=C00546(gptr<void>(manager),path,0u,index+0xeu);
    setRa(kRa[d][2]); Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr+0x914u),opened.addr);
    setRa(kRa[d][3]); Game_SetCgListVisibleW458(gptr<void>(self.addr+0x914u),0);
    setRa(kRa[d][4]); const uint32_t gameRect=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t managerRect=Game_GetWord458(gptr<void>(gameRect));
    const uint32_t selection=self.addr+0x914u;
    const uint32_t items=load<uint32_t>(selection+4u);
    const uint32_t selected=load<uint32_t>(items+(load<uint32_t>(selection+0x10u)<<2));
    setRa(kRa[d][5]); (void)Cg_GetRect(gptr<void>(managerRect),gptr<void>(selected),gptr<float>(frame.addr()));
    const float right=load<float>(frame.addr()+8u), left=load<float>(frame.addr());
    const float bottom=load<float>(frame.addr()+12u), top=load<float>(frame.addr()+4u);
    const float negativeQuarterWidth=-(right-left)*::ga2::floatFromBits(0x3e800000u);
    const float scaledHeight=((bottom-top)*::ga2::floatFromBits(0x40a00000u))*::ga2::floatFromBits(0x3e800000u);
    store<float>(self.addr+0x928u,negativeQuarterWidth);
    store<float>(self.addr+0x92cu,scaledHeight);
    setRa(callerRa);
}
GA2_END_DISC_NS
#endif
