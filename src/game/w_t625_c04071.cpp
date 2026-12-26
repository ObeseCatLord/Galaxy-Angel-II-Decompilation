#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;
namespace {
constexpr uint32_t kAfterBase[5]={0x1ff078u,0x218718u,0x200b20u,0x225318u,0x219788u};
constexpr uint32_t kVtable0[5]={0x2d6390u,0x2f2ba8u,0x2d7ed8u,0x300de8u,0x2f3c68u};
constexpr uint32_t kVtable1[5]={0x2d63d0u,0x2f2be8u,0x2d7f18u,0x300e28u,0x2f3ca8u};
constexpr uint32_t kVtable2[5]={0x2d63b8u,0x2f2bd0u,0x2d7f00u,0x300e10u,0x2f3c90u};
void setRa(uint64_t v){::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[31],v);}
}
// orig zettai 0x1ff058, mugen-1 0x2186f8, mugen-2 0x200b00, eigou-1 0x2252f8, eigou-2 0x219768; cluster C04071
// Construct the task base, install the SimViewer vtables and mode, then tail-call its setup routine.
void Game_ConstructSimViewer_C04071(gptr<void> self,uint32_t group,uint32_t mode)
{
    const uint64_t callerRa=w114::reg(w114::kRa);
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame,0x00u,w114::kS0);w114::save(frame,0x08u,w114::kS1);w114::save(frame,0x10u,w114::kRa);
        setRa(kAfterBase[GA2_DISC]);(void)Common_ConstructTaskBase_C00086(self,group,0u);
        store<uint32_t>(self.addr+0x48u,mode);store<uint32_t>(self.addr+0x08u,kVtable0[GA2_DISC]);
        store<uint32_t>(self.addr+0x24u,kVtable1[GA2_DISC]);store<uint32_t>(self.addr+0x2cu,kVtable2[GA2_DISC]);
        store<uint32_t>(self.addr+0x4cu,0u);store<uint32_t>(self.addr+0x50u,0u);
    }
    setRa(callerRa);
    C04069(self);
}
GA2_END_DISC_NS
