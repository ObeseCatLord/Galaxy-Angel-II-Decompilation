#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x17cef0, mugen-1 0x187858, mugen-2 0x17e990, eigou-2 0x188378; cluster C06879
// Run the friend update and then the base-unit update.
void CUnitFriend_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,31);
    store<float>(frame.addr()+0x10,::ga2::g_env.ctx->f[20]);
    struct Saved { uint32_t at; ~Saved(){ ::ga2::g_env.ctx->f[20]=load<float>(at); } } saved{frame.addr()+0x10};
    ::ga2::g_env.ctx->f[20]=dt;
    Game_EmptyFn6880();
    CUnit_vfn_2(self,dt);
}
#endif
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x18cad8, eigou-1 0x192188, eigou-2 0x18d5f8; cluster C02171
// Update a live target or reset the unit's target state.
void C02171(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,31);
    store<float>(frame.addr()+0x10,::ga2::g_env.ctx->f[20]);
    struct Saved { uint32_t at; ~Saved(){ ::ga2::g_env.ctx->f[20]=load<float>(at); } } saved{frame.addr()+0x10};
    ::ga2::g_env.ctx->f[20]=dt;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t targetOff=0x360, alive=0x3ec, health=0x208;
    constexpr uint32_t pending=0x238, state=0x354, auxiliary=0x720;
#else
    constexpr uint32_t targetOff=0x340, alive=0x3bc, health=0x204;
    constexpr uint32_t pending=0x22c, state=0x334, auxiliary=0x648;
#endif
    const uint32_t p=self.addr, target=load<uint32_t>(p+targetOff);
    if(target &&
#if GA2_DISC_IS(EIGOU_1)
       load<uint32_t>(target+0x184) &&
#endif
       load<uint32_t>(target+alive) && load<int32_t>(target+health)>0 && target!=p) {
        C02164(dt,self);
        const uint32_t entry=load<uint32_t>(p+8)+0x28;
        const int32_t adjust=load<int16_t>(entry);
        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),gptr<void>(p+static_cast<uint32_t>(adjust)),dt);
        return;
    }
    const uint32_t randomize=load<uint32_t>(p+pending);
    store<uint32_t>(p+state,0); store<uint32_t>(p+state+8,0);
    store<uint32_t>(p+auxiliary,0); store<uint32_t>(p+targetOff+4,p); store<uint32_t>(p+targetOff,p);
    if(randomize) Game_RandomizeFloatPair(self);
}
#endif
GA2_END_DISC_NS
