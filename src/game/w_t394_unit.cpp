// CUnitCrest update dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
// orig zettai 0x174060, mugen-1 0x17ebc0, mugen-2 0x175b00, eigou-1 0x182a40, eigou-2 0x17f6e0; cluster C01966
void CUnitCrest_vfn_2(::ga2::gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,31);
    ::ga2::store<float>(frame.addr()+0x10,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t sp; ~Restore(){ ::ga2::g_env.ctx->f[20]=::ga2::load<float>(sp+0x10); } } restore{frame.addr()};
    ::ga2::g_env.ctx->f[20]=dt;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state=0x354, flag=0xb7c;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t state=0x334, flag=0xa7c;
#else
    constexpr uint32_t state=0x2f4, flag=0x99c;
#endif
    const uint32_t value=::ga2::load<uint32_t>(self.addr+state);
    ::ga2::store<uint32_t>(self.addr+flag,value-4u<2u?1u:0u);
#if GA2_FAMILY_IS(A)
    C06853(dt,self);
#else
    C01953(dt,self);
#endif
    CUnit_vfn_2(self,dt);
}
GA2_END_DISC_NS
