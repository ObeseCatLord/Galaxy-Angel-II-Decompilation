#include "ga2gen.h"
#include "common/w_t114_frame.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig eigou-1 0x18b800; cluster C02113
// Update a live friend emitter, dispatch its adjusted vtable callback, or reset its stopped state.
void CUnitFriend_vfn_9(float dt, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,31u);
    store<float>(frame.addr()+0x10u,::ga2::g_env.ctx->f[20]);
    struct RestoreF20 {
        uint32_t address;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20]=load<float>(address); }
    } restore{frame.addr()+0x10u};
    ::ga2::g_env.ctx->f[20]=dt;

    const uint32_t p=self.addr;
    const uint32_t active=load<uint32_t>(p+0x360u);
    bool fallback=active==0u;
    if(!fallback) fallback=load<uint32_t>(active+0x184u)==0u;
    if(!fallback) fallback=load<uint32_t>(active+0x3ecu)==0u;
    if(!fallback) fallback=static_cast<int32_t>(load<uint32_t>(active+0x208u))<=0;
    if(!fallback) fallback=static_cast<int32_t>(load<uint32_t>(p+0x21cu))<=0;
    if(!fallback && active==p) fallback=true;

    if(!fallback) {
        if(load<uint32_t>(p+0x22cu)!=0u && load<uint32_t>(p+0x230u)!=0u &&
           static_cast<int32_t>(load<uint32_t>(p+0x224u))<=static_cast<int32_t>(load<uint32_t>(p+0x228u)) &&
           load<uint32_t>(p+0xb58u)==0u) {
            store<uint32_t>(p+0x354u,3u);
            return;
        }
        C02164(dt,self);
        const uint32_t vtable=load<uint32_t>(p+8u);
        const int32_t adjust=static_cast<int32_t>(load<int16_t>(vtable+0x28u));
        const uint32_t target=load<uint32_t>(vtable+0x2cu);
        ::ga2::call<void(float,gptr<void>)>(target,dt,
            gptr<void>(p+static_cast<uint32_t>(adjust)));
        return;
    }

    const uint32_t current=load<uint32_t>(p+0xb58u);
    if(current==0u) {
        store<uint32_t>(p+0x354u,0u);
        store<uint32_t>(p+0x35cu,0u);
        store<uint32_t>(p+0x720u,0u);
        store<uint32_t>(p+0x360u,p);
        store<uint32_t>(p+0x240u,0u);
        if(load<uint32_t>(p+0x238u)!=0u)
            Game_RandomizeFloatPair(self);
        return;
    }
    const uint32_t next=load<uint32_t>(p+0x364u);
    store<uint32_t>(p+0x354u,4u);
    store<uint32_t>(p+0x360u,next);
    store<uint32_t>(p+0x240u,0u);
    store<uint32_t>(p+0x720u,0u);
}

GA2_END_DISC_NS
#endif
