// Friend-unit update on Eigou-1.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x18bcb8; cluster C02118
// Update the friend-specific flag, then run the friend and base-unit updates.
void CUnitFriend_vfn_2_C02118(::ga2::gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,31);
    auto *ctx=::ga2::g_env.ctx;
    ::ga2::store<float>(frame.addr()+0x10,ctx->f[20]);
    struct Restore { uint32_t at; R5900Context *ctx; ~Restore(){ctx->f[20]=::ga2::load<float>(at);} } restore{frame.addr()+0x10,ctx};
    ctx->f[20]=dt;
    const uint32_t state=::ga2::load<uint32_t>(self.addr+0x354);
    ::ga2::store<uint32_t>(self.addr+0xb58,state-4u<2u?1u:0u);
    C02112(self,dt);
    CUnit_vfn_2(self,dt);
}
#endif
GA2_END_DISC_NS
