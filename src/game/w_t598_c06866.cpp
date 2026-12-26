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
namespace {
constexpr uint32_t kAfterGet598[5]={0x00176788u,0u,0x00178228u,0u,0u};
constexpr uint32_t kAfterOpen598[5]={0x0017679cu,0u,0x0017823cu,0u,0u};
constexpr uint32_t kAfterAppend598[5]={0x001767a8u,0u,0x00178248u,0u,0u};
constexpr uint32_t kAfterPosition598[5]={0x001767c0u,0u,0x00178260u,0u,0u};
constexpr uint32_t kAfterVisible598[5]={0x001767ccu,0u,0x0017826cu,0u,0u};
inline void setRa598(uint64_t value){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value);}
}
// orig zettai 0x176760, mugen-2 0x178200; cluster C06866
// Append key 0x17ae to the adjacent crest list, position the list at the same literal coordinates, then hide it.
void C06866(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1); w114::save(frame,0x10u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    const uint32_t list=self.addr+0xb14u;
    const uint32_t game=load<uint32_t>(kData_GamePtr_2cca6c);
    setRa598(kAfterGet598[GA2_DISC]);
    const uint32_t manager=Game_GetWord458(gptr<void>(game));
    setRa598(kAfterOpen598[GA2_DISC]);
    const uint32_t item=C00546(gptr<void>(manager),path,0u,0x17aeu).addr;
    setRa598(kAfterAppend598[GA2_DISC]);
    Game_AppendWordSelectFirst_C01631(gptr<void>(list),item);
    setRa598(kAfterPosition598[GA2_DISC]);
    Game_SetCgListPositionsW458(gptr<void>(list),::ga2::floatFromBits(0x440e0000u),::ga2::floatFromBits(0x42b00000u));
    setRa598(kAfterVisible598[GA2_DISC]);
    Game_SetCgListVisibleW458(gptr<void>(list),0);
    setRa598(callerRa);
}
GA2_END_DISC_NS
#endif
