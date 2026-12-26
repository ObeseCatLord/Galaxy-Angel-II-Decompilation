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
constexpr uint32_t kRa[5][8]={{0x182954u,0x182968u,0x182978u,0x182984u,0x18298cu,0x18299cu,0x1829d4u,0x1829ecu},{0u,0u,0u,0u,0u,0u,0u,0u},{0x1843f4u,0x184408u,0x184418u,0x184424u,0x18442cu,0x18443cu,0x184474u,0x18448cu},{0u,0u,0u,0u,0u,0u,0u,0u},{0u,0u,0u,0u,0u,0u,0u,0u}};
void setRa(uint64_t value) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value); }
}
// orig zettai 0x182918, mugen-2 0x1843b8; cluster C06904
void Game_OpenCgSetRectPair_C06904(gptr<void> self,gptr<const char> path,uint32_t index) {
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x10u,w114::kS0); w114::save(frame,0x18u,w114::kS1); w114::save(frame,0x20u,w114::kS2); w114::save(frame,0x28u,w114::kS3); w114::save(frame,0x30u,w114::kS4); w114::save(frame,0x38u,w114::kRa);
    const uint32_t d=GA2_DISC; const uint64_t callerRa=w114::reg(w114::kRa);
    setRa(kRa[d][0]); const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t manager=Game_GetWord458(gptr<void>(game));
    setRa(kRa[d][1]); const auto opened=C00546(gptr<void>(manager),path,0u,index+0xau);
    setRa(kRa[d][2]); Game_AppendWordSelectFirst_C01631(gptr<void>(self.addr+0x818u),opened.addr);
    setRa(kRa[d][3]); Game_SetCgListVisibleW458(gptr<void>(self.addr+0x818u),0);
    setRa(kRa[d][4]); const uint32_t gameRect=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t managerRect=Game_GetWord458(gptr<void>(gameRect));
    setRa(kRa[d][5]); (void)Cg_GetRect(gptr<void>(managerRect),opened,gptr<float>(frame.addr()));
    const float left=load<float>(frame.addr()), top=load<float>(frame.addr()+4u);
    const float right=load<float>(frame.addr()+8u), bottom=load<float>(frame.addr()+12u);
    const float half=(right-left)*::ga2::floatFromBits(0x3f000000u);
    const float halfHeight=(bottom-top)*::ga2::floatFromBits(0x3f000000u);
    store<float>(self.addr+0x82cu,half); store<float>(self.addr+0x830u,halfHeight);
    setRa(kRa[d][6]); const uint32_t gameAgain=load<uint32_t>(kData_GamePtr_2cca6c);
    const uint32_t managerAgain=Game_GetWord458(gptr<void>(gameAgain));
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callbackId=0x1830b0u;
#else
    constexpr uint32_t callbackId=0x184b50u;
#endif
    setRa(kRa[d][7]); Cg_SetPair(gptr<void>(managerAgain),opened,callbackId,self.addr);
    setRa(callerRa);
}
GA2_END_DISC_NS
#endif
