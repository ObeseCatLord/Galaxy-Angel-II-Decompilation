#pragma once
#include "ga2gen.h"
#include "game/w_t35_vu.h"
#include "ga2/bits.h"

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace effect416 {
// C07061's activation and delayed repetition gates. False returns from the
// update; true continues with the state selected by the task's word +0xdc.
inline bool readyToUpdate(::ga2::gptr<void> task, float dt)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    const uint32_t self=task.addr;
    const uint32_t owner=load<uint32_t>(self+0x70);
    if (!load<uint32_t>(owner+0x160)) return false;
    if (!load<uint32_t>(owner+0x338)) Common_QueueTreeOfWord30_C00090(task);
    uint32_t params=load<uint32_t>(self+0x74);
    const uint32_t kind=load<uint32_t>(params+4);
    if (kind==0x23f1) {
        const float elapsed=load<float>(self+0xe8)+dt;
        store<float>(self+0xe8,elapsed);
        if (elapsed<0.5f) return false;
    }
    if (!load<uint32_t>(self+0xe4)) return true;
    if (kind==0x23f0) {
        const uint32_t model=load<uint32_t>(self+0x68);
        if (!Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model+4)))) {
            const float elapsed=load<float>(self+0xec)+dt;
            store<float>(self+0xec,elapsed);
            if (1.f<=elapsed) {
                params=load<uint32_t>(self+0x74);
                (void)Game_NewModelSetEffect_C07064(gptr<void>(load<uint32_t>(self+0x70)),gptr<void>(params),0);
                store<uint32_t>(self+0xe4,0);
            }
        }
    } else if (kind==0x23f1) {
        const uint32_t model=load<uint32_t>(self+0x68);
        if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model+4))))
            store<float>(self+0xe8,load<float>(self+0xe8)-dt);
        if (1.f<=load<float>(self+0xe8)) {
            params=load<uint32_t>(self+0x74);
            (void)Game_NewModelSetEffect_C07064(gptr<void>(load<uint32_t>(self+0x70)),gptr<void>(params),0);
            store<uint32_t>(self+0xe4,0);
        }
    }
    return true;
 }
// C07061 state 2: integrate the projectile position and update the flight
// model. The mode controls whether its displayed matrix uses map scaling.
inline void advanceFlight(::ga2::gptr<void> task, float dt, ::ga2::gptr<void> game)
{
    using ::ga2::load;
    using ::ga2::store;
    const uint32_t self=task.addr;
    for (uint32_t i=0;i<3;++i) {
        const uint32_t offset=4*i;
        const float next=load<float>(self+0xc0+offset)+load<float>(self+0xd0+offset)*dt;
        store<float>(self+0xc0+offset,next);
    }
    const uint32_t model=load<uint32_t>(self+0x68);
    t35vu::makeIdentity(model+0x10);
    const uint32_t mode=Game_GetWord448(game);
    store<uint32_t>(self+0xf8,mode);
    if (!mode) {
        const float scale=::ga2::floatFromBits(0x3a83126e);
        for (uint32_t offset : {0x10u,0x24u,0x38u})
            store<float>(model+offset,load<float>(model+offset)*scale);
        t35vu::multiplyRows(self+0x80,model+0x10,model+0x10,4);
        store<uint32_t>(model+0x44,0);
        store<float>(model+0x40,load<float>(self+0xc0)*scale);
        store<float>(model+0x48,load<float>(self+0xc8)*scale);
    } else {
        t35vu::multiplyRows(self+0x80,model+0x10,model+0x10,4);
        for (uint32_t i=0;i<3;++i)
            store<uint32_t>(model+0x40+4*i,load<uint32_t>(self+0xc0+4*i));
    }
}
}
GA2_END_DISC_NS
#endif
