#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t216.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include <cstdint>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t kMode599[5]={0x68u,0xa0u,0x68u,0u,0xa0u};
constexpr uint32_t kClear599[5]={0x4cu,0x88u,0x50u,0u,0x88u};
constexpr uint32_t kPath599[5]={0x11cu,0x158u,0x11cu,0u,0x158u};
constexpr uint32_t kResult599[5]={0x1a0u,0x1dcu,0x1a0u,0u,0x1dcu};
constexpr uint32_t kClearEnd599[5]={0x6cu,0xa4u,0x6cu,0u,0xa4u};
constexpr uint32_t kAfterOpen599[5]={0x0013c160u,0x0013d248u,0x0013ccf8u,0u,0x0013e0d0u};
constexpr uint32_t kAfterVisible599[5]={0x0013c174u,0x0013d25cu,0x0013cd0cu,0u,0x0013e0e4u};
constexpr uint32_t kAfterBgm599[5]={0x0013c190u,0x0013d278u,0x0013cd28u,0u,0x0013e100u};
constexpr uint32_t kAfterWord599[5]={0x0013c1a0u,0x0013d288u,0x0013cd38u,0u,0x0013e110u};
constexpr uint32_t kAfterBlend599[5]={0x0013c1b8u,0x0013d2a0u,0x0013cd50u,0u,0x0013e128u};
inline void setRa599(uint64_t value){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],value);}
}
// orig zettai 0x13c120, mugen-1 0x13d208, mugen-2 0x13ccb8, eigou-2 0x13e090; cluster C06723
// Initialize the scene Cg resource, switch BGM slot 0x29 at full volume, and start its half-second blend.
void C06723(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0u,w114::kS0); w114::save(frame,8u,w114::kRa);
    store<uint32_t>(frame.addr()+0x10u,::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint64_t callerRa=w114::reg(w114::kRa);
    store<uint32_t>(self.addr+kMode599[GA2_DISC],GA2_DISC_IS(MUGEN_2)?4u:3u);
    store<uint32_t>(self.addr+kClear599[GA2_DISC],0u);
    store<uint32_t>(self.addr+kClearEnd599[GA2_DISC],0u);
    setRa599(kAfterOpen599[GA2_DISC]);
    const uint32_t item=C00546(gptr<void>(load<uint32_t>(self.addr+0x0cu)),gptr<const char>(self.addr+kPath599[GA2_DISC]),0u,0x3e8u).addr;
    store<uint32_t>(self.addr+kResult599[GA2_DISC],item);
    setRa599(kAfterVisible599[GA2_DISC]);
    (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0x0cu)),gptr<void>(item),1);
    setRa599(kAfterBgm599[GA2_DISC]);
    (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(kData_Ptr_BgmMgr_t216)),0x29,0u,0.5f,0.0f);
    const gptr<void> blend(load<uint32_t>(kData_Ptr_BgmMgr_t216+4u));
    setRa599(kAfterWord599[GA2_DISC]);
    const int32_t word=Common_GetWord_C06711(blend);
    setRa599(kAfterBlend599[GA2_DISC]);
    Common_SetBlend(blend,1,static_cast<uint32_t>(word),0u,0.5f);
    setRa599(callerRa);
    ::ga2::g_env.ctx->f[20]=::ga2::floatFromBits(load<uint32_t>(frame.addr()+0x10u));
}
GA2_END_DISC_NS
#endif
