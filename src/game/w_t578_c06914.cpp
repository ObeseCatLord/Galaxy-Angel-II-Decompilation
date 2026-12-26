#include "ga2gen.h"
#include "ga2/data_addr_wave_t3.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace {
constexpr uint32_t kAfterGet[5]={0x001833c8u,0u,0x00184e68u,0u,0u};
constexpr uint32_t kAfterOpen[5]={0x001833dcu,0u,0x00184e7cu,0u,0u};
constexpr uint32_t kAfterAppend[5]={0x001833e8u,0u,0x00184e88u,0u,0u};
constexpr uint32_t kAfterVisible[5]={0x001833f4u,0u,0x00184e94u,0u,0u};
inline void setRa(uint64_t value){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value);}
}
#if GA2_FAMILY_IS(A)
// orig zettai 0x183398, mugen-2 0x184e38; cluster C06914
// Load the Cg manager's resource, append it to this object's Cg list, then hide the list.
void C06914(gptr<void> self,gptr<const char> path,uint32_t index)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kRa);
    const uint64_t callerRa=w114::reg(w114::kRa);
    const uint32_t game=::ga2::load<uint32_t>(kData_GamePtr_2cca6c);
    setRa(kAfterGet[GA2_DISC]);
    const uint32_t manager=Game_GetWord458(gptr<void>(game));
    const uint32_t list=manager;
    setRa(kAfterOpen[GA2_DISC]);
    const auto resource=C00546(gptr<void>(list),path,0u,index+0x0eu);
    const uint32_t cgList=self.addr+0x8ccu;
    setRa(kAfterAppend[GA2_DISC]);
    Game_AppendWordSelectFirst_C01631(gptr<void>(cgList),resource.addr);
    setRa(kAfterVisible[GA2_DISC]);
    Game_SetCgListVisibleW458(gptr<void>(cgList),0);
    setRa(callerRa);
}
#endif
GA2_END_DISC_NS
