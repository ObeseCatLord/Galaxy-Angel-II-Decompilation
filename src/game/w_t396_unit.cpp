// Unit targeting and update dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x179c58, mugen-1 0x184950, mugen-2 0x17b6f8, eigou-1 0x188870, eigou-2 0x185470; cluster C02053
// Request a target without bypassing the range check.
int32_t C02053(gptr<void> self)
{
    { ::ga2::GuestFrame frame(0x10); w114::save(frame,0,31); }
    return C02047(self,0);
}

// orig zettai 0x17b0a0, mugen-1 0x185db8, mugen-2 0x17cb40, eigou-1 0x189cd8, eigou-2 0x1868d8; cluster C02078
// Forward the target and time arguments to the directional test.
void C02078(float time,float dt,gptr<void> target,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10); w114::save(frame,0,31);
    C02071(time,dt,target,self);
}

// orig zettai 0x17da38, mugen-1 0x188378, mugen-2 0x17f4d8, eigou-1 0x18d290, eigou-2 0x188e98; cluster C02132
// Update enemy aim before the base unit update.
void CUnitEnemy_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20); w114::save(frame,0,16); w114::save(frame,8,31);
    ::ga2::store<float>(frame.addr()+0x10,::ga2::g_env.ctx->f[20]);
    struct Restore { uint32_t at; ~Restore(){ ::ga2::g_env.ctx->f[20]=::ga2::load<float>(at); } } restore{frame.addr()+0x10};
    ::ga2::g_env.ctx->f[20]=dt;
#if GA2_DISC_IS(EIGOU_1)
    C02125(dt,self);
#else
    Game_UpdateUnitAim_C06881(self,dt);
#endif
    CUnit_vfn_2(self,dt);
}
GA2_END_DISC_NS
