#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t3.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <cstdint>

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t kAfterGet597[5]={0x00176708u,0u,0x001781a8u,0u,0u};
constexpr uint32_t kAfterOpen597[5]={0x0017671cu,0u,0x001781bcu,0u,0u};
constexpr uint32_t kAfterAppend597[5]={0x00176728u,0u,0x001781c8u,0u,0u};
constexpr uint32_t kAfterPosition597[5]={0x00176740u,0u,0x001781e0u,0u,0u};
constexpr uint32_t kAfterVisible597[5]={0x0017674cu,0u,0x001781ecu,0u,0u};
inline void setRa597(uint64_t value){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value);}
}
// orig zettai 0x1766e0, mugen-2 0x178180; cluster C06865
// Append key 0x17ad to the crest list, position the list at the two literal coordinates, then hide it.
void C06865(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    const uint32_t list=self.addr+0xaf0u;
    const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
    setRa597(kAfterGet597[GA2_DISC]);
    const uint32_t manager=Game_GetWord458(gptr<void>(game));
    setRa597(kAfterOpen597[GA2_DISC]);
    const uint32_t item=C00546(gptr<void>(manager),path,0u,0x17adu).addr;
    setRa597(kAfterAppend597[GA2_DISC]);
    Game_AppendWordSelectFirst_C01631(gptr<void>(list),item);
    setRa597(kAfterPosition597[GA2_DISC]);
    Game_SetCgListPositionsW458(gptr<void>(list),::ga2::floatFromBits(0x440e0000u),::ga2::floatFromBits(0x42b00000u));
    setRa597(kAfterVisible597[GA2_DISC]);
    Game_SetCgListVisibleW458(gptr<void>(list),0);
    setRa597(callerRa);
}
GA2_END_DISC_NS
#endif
