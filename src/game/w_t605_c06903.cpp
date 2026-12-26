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
constexpr uint32_t kRa[5][8]={{0x182848u,0x18285cu,0x18286cu,0x182878u,0x182880u,0x182890u,0x1828dcu,0x1828f0u},{0u,0u,0u,0u,0u,0u,0u,0u},{0x1842e8u,0x1842fcu,0x18430cu,0x184318u,0x184320u,0x184330u,0x18437cu,0x184390u},{0u,0u,0u,0u,0u,0u,0u,0u},{0u,0u,0u,0u,0u,0u,0u,0u}};
void setRa(uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value); }
}
// orig zettai 0x182800, mugen-2 0x1842a0; cluster C06903
void Game_OpenCgSetScaledRect_C06903(gptr<void> self,gptr<const char> path,uint32_t index) {
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1); w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3); w114::save(frame,0x30u,w114::kS4); w114::save(frame,0x38u,w114::kS5); w114::save(frame,0x40u,w114::kRa);
    const uint32_t d=GA2_DISC; const uint64_t callerRa=w114::reg(w114::kRa);
    setRa(kRa[d][0]); const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t manager=Game_GetWord458(gptr<void>(game));
    setRa(kRa[d][1]); const auto opened=C00546(gptr<void>(manager),path,0u,index+0xbu);
    setRa(kRa[d][2]); Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr+0x83cu),opened.addr);
    setRa(kRa[d][3]); Game_SetCgListVisibleW458(gptr<void>(self.addr+0x83cu),0);
    setRa(kRa[d][4]); const uint32_t gameRect=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t managerRect=Game_GetWord458(gptr<void>(gameRect));
    setRa(kRa[d][5]); (void)Cg_GetRect(gptr<void>(managerRect),opened,gptr<float>(frame.addr()));
    const float left=load<float>(frame.addr()), top=load<float>(frame.addr()+4u);
    const float right=load<float>(frame.addr()+8u), bottom=load<float>(frame.addr()+12u);
    const float half=(right-left)*::ga2::floatFromBits(0x3f000000u);
    const float heightTwice=(bottom-top)+(bottom-top);
    const float scaled=::ga2::fdivS(heightTwice,3.0f);
    store<float>(self.addr+0x850u,half); store<float>(self.addr+0x854u,scaled);
    setRa(kRa[d][6]); const uint32_t gameAgain=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t managerAgain=Game_GetWord458(gptr<void>(gameAgain));
    setRa(kRa[d][7]); (void)Common_SetPairIfStateBelow2(gptr<void>(managerAgain),opened,half,scaled);
    setRa(callerRa);
}
GA2_END_DISC_NS
#endif
