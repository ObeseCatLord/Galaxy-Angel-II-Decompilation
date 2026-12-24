// t333: controller driven movement and transitions for a model collision slot.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/assert_trap.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sys333[]={0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t fw333[]={0,0x2f01e4,0,0x2fe2e4,0x2f12a4};
constexpr uint32_t sound333[]={0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t selected333=0x5fc, active333=0xb90, enabled333=0xba8,
    part333=0x360, duration333=0xc74, count333=0x208, denom333=0x204,
    value333=0x21c, denom2_333=0x218, max333=0x224, elapsed333=0x228, scene333=0xd98, state333=0x720,
    pulse333=0x517ad4, click333=0x2f7a5c, armed333=0x2f7a64,
    time333=0x2f7a58, mgr333=0x500, matrix333=0xbe0, vec333=0xbbc, output333=0xda4;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t selected333=0x554, active333=0xa84, enabled333=0xa9c,
    part333=0x340, duration333=0xb74, count333=0x204, denom333=0x200,
    value333=0x210, denom2_333=0x20c, max333=0x218, elapsed333=0x21c, scene333=0xc98, state333=0x648,
    pulse333=0x50a6cc, click333=0x2eaa5c, armed333=0x2eaa64,
    time333=0x2eaa58, mgr333=0x460, matrix333=0xae0, vec333=0xabc, output333=0xca4;
#else
constexpr uint32_t selected333=0x554, active333=0xa84, enabled333=0xa9c,
    part333=0x340, duration333=0xb74, count333=0x204, denom333=0x200,
    value333=0x210, denom2_333=0x20c, max333=0x218, elapsed333=0x21c, scene333=0xc98, state333=0x648,
    pulse333=0x50924c, click333=0x2e99ac, armed333=0x2e99b4,
    time333=0x2e99a8, mgr333=0x460, matrix333=0xae0, vec333=0xabc, output333=0xca4;
#endif
// The pulse and click clocks, and the default sound handle, are static words.
uint32_t system333() { return load<uint32_t>(sys333[GA2_DISC]); }
gptr<void> ptr333(uint32_t p) { return gptr<void>(p); }
uint32_t framework333() {
    const uint32_t a=fw333[GA2_DISC];
    uint32_t p=load<uint32_t>(a);
    if(!p) {
        p=C00059(0xc8u).addr;
        CFramework_Init_C00296(ptr333(p));
        store<uint32_t>(a,p);
    }
    return p;
}
bool key333(uint32_t elem,int32_t key) {
    return Common_AnyChildVfn08ByIndex_C00360(ptr333(elem),
        Game_GetIndexIfWord71C(ptr333(system333()),key))!=0;
}
float ramp333(uint32_t elem,int32_t key) {
    const uint32_t a=static_cast<uint32_t>(Common_BroadcastSlot40_C00353(ptr333(elem),key));
    const uint32_t b=Game_GetWord7A4ByIndex4To7(ptr333(system333()),key);
    const uint32_t c=Game_GetWord7A4ByIndex4To7(ptr333(system333()),key);
    return Common_RampAroundCentre(static_cast<int32_t>(a*b+((1u-c)<<7)),0x28,0x10,1.f,16.f);
}
float clampMove333(float x,float delta,float hi) {
    if(-32.f<=x && x<=hi) x=x+delta;
    if(x < -32.f) x=-32.f;
    if(hi < x) x=hi;
    return x;
}
void cgStart333(uint32_t sys,uint32_t obj,int32_t mode) {
    (void)Cg_Start(0.f,ptr333(load<uint32_t>(sys+mgr333)),ptr333(obj),mode);
}
uint32_t indexed333(uint32_t list) {
    return load<uint32_t>(load<uint32_t>(list+4u)+4u*load<uint32_t>(list+0x10u));
}
void visible333(uint32_t p,int32_t flag) { Game_SetCgListVisible(ptr333(p),flag); }
void flags333(uint32_t slot,int bit,int64_t v) {
    switch(bit) {
    case 0: Game_C01984(ptr333(slot),v); break;
    case 1: Game_C01986(ptr333(slot),v); break;
    case 2: Game_C01988(ptr333(slot),v); break;
    case 3: Game_C01990(ptr333(slot),v); break;
    default: Game_C01992(ptr333(slot),v); break;
    }
}
}

// orig mugen-1 0x1b6ae0, eigou-1 0x1bc598, eigou-2 0x1b7678; cluster C02680
// Update the collision cursor, its effects and the selected slot's CG lists.
void Game_UpdateCollisionCursor_C02680(float dt,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u); w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,20u); w114::save(frame,0x28u,21u);
    w114::save(frame,0x30u,31u);
    struct SavedFloats {
        uint32_t sp;
        explicit SavedFloats(uint32_t p):sp(p) {
            for (unsigned i=20;i<=24;++i)
                store<uint32_t>(sp+0x38u+8u*(i-20u),::ga2::bitsOfFloat(::ga2::g_env.ctx->f[i]));
        }
        ~SavedFloats() {
            for (unsigned i=20;i<=24;++i)
                ::ga2::g_env.ctx->f[i]=::ga2::floatFromBits(load<uint32_t>(sp+0x38u+8u*(i-20u)));
        }
    } savedFloats(frame.addr());
    const uint32_t s=self.addr+0x60u, sys=system333();
    #if GA2_DISC_IS(EIGOU_1)
    const uint32_t slot=Game_GetTableWord174(ptr333(sys),static_cast<int32_t>(load<uint32_t>(sys+selected333)));
#else
    const uint32_t slot=Game_GetTableWord178(ptr333(sys),static_cast<int32_t>(load<uint32_t>(sys+selected333)));
#endif
    store<uint32_t>(s+0xacu,slot);
    if(load<uint32_t>(sys+active333)) {
        const float limit=::ga2::fdivS(static_cast<float>(load<int32_t>(load<uint32_t>(slot+part333)+duration333))*2.f,120.f);
        const float old=load<float>(s+0x48u);
        store<float>(s+0x48u,old<limit?old+dt:limit);
    }
    const uint32_t elem=Common_ElementAddr50(ptr333(framework333()),0).addr;
    float dx=0.f,dy=0.f;
    if(load<uint32_t>(sys+enabled333) && !Game_GetBit4OfWordB60C60(ptr333(slot)) &&
       load<uint32_t>(sys+active333)) {
        Common_SetWord4C(ptr333(elem),0u);
        if(key333(elem,3)) dx=-8.5f;
        else if(key333(elem,4)) dx=8.5f;
        else { Common_SetWord4C(ptr333(elem),1u); dx=ramp333(elem,6); }
        Common_SetWord4C(ptr333(elem),0u);
        if(key333(elem,1)) dy=-8.5f;
        else if(key333(elem,2)) dy=8.5f;
        else { Common_SetWord4C(ptr333(elem),1u); dy=ramp333(elem,7); }
    }
    store<float>(s+0xb0u,clampMove333(load<float>(s+0xb0u),dx,608.f));
    store<float>(s+0xb4u,clampMove333(load<float>(s+0xb4u),dy,448.f));

    if(static_cast<int32_t>(load<uint32_t>(slot+count333))>0 &&
       static_cast<int32_t>(load<uint32_t>(slot+value333))>0 && load<uint32_t>(sys+active333)) {
        if(key333(elem,0x1b) && !Game_GetBit4OfWordB60C60(ptr333(slot)) &&
           !Game_GetBit0OfWordB60C60(ptr333(slot)) && static_cast<int32_t>(load<uint32_t>(slot+scene333))<=10) {
            const float t=load<float>(pulse333)+dt;
            store<float>(pulse333,t);
            if(::ga2::floatFromBits(0x3d4cccccu)<=t) {
                const float x=static_cast<float>(static_cast<int32_t>(Rng_NextGlobal()))*3.f;
                const float y=static_cast<float>(static_cast<int32_t>(Rng_NextGlobal()));
                flags333(slot,0,1);
                const float scale=::ga2::floatFromBits(0x4effffffu);
                Game_CreateTimedEffectsForList_C01938(ptr333(slot),ptr333(0u),
                    load<float>(s+0xb0u)+::ga2::fdivS(x,scale),
                    load<float>(s+0xb4u)+::ga2::fdivS(y+y,scale));
                store<float>(pulse333,t-::ga2::floatFromBits(0x3d4cccccu));
            }
        } else store<uint32_t>(pulse333,0u);

        if(key333(elem,0x1c) && !Game_GetBit4OfWordB60C60(ptr333(slot))) {
            store<float>(click333,load<uint32_t>(armed333)?load<float>(click333)+dt:
                         ::ga2::floatFromBits(0x3727c5acu));
        } else {
            if(1.f<=load<float>(click333)) flags333(slot,2,1);
            else { store<uint32_t>(armed333,0u); flags333(slot,1,1); }
            store<uint32_t>(click333,0u);
            flags333(slot,3,1);
        }
        if(Game_GetBit4OfWordB60C60(ptr333(slot)) ||
           load<uint32_t>(slot+state333)!=9u || !load<uint32_t>(slot+part333) ||
           !load<uint32_t>(load<uint32_t>(slot+part333)+
#if GA2_DISC_IS(EIGOU_1)
             0x3ecu
#else
             0x3bcu
#endif
           ) || static_cast<int32_t>(load<uint32_t>(load<uint32_t>(slot+part333)+count333))<=0) {
            flags333(slot,4,0);
        } else if(static_cast<int32_t>(load<uint32_t>(slot+elapsed333))>=
                  static_cast<int32_t>(load<uint32_t>(slot+max333))) {
            const uint32_t state=load<uint32_t>(slot+0x170u);
            bool changed=false;
            if(state==2u && Common_DispatchKeyToObjects_C00361(ptr333(elem),
                  Game_GetIndexIfWord71C(ptr333(sys),0x1e))) {
                const uint32_t q=load<uint32_t>(load<uint32_t>(load<uint32_t>(sound333[GA2_DISC])+0xcu)+0x14u);
                store<uint32_t>(q+0x174u,1u);
                flags333(slot,4,1); Game_SetWordMember_C01697(ptr333(slot),5u); changed=true;
            }
            if(!changed &&
               Common_DispatchKeyToObjects_C00361(ptr333(elem),Game_GetIndexIfWord71C(ptr333(sys),0x1d))) {
                const uint32_t q=load<uint32_t>(load<uint32_t>(load<uint32_t>(sound333[GA2_DISC])+0xcu)+0x14u);
                store<uint32_t>(q+0x174u,0u);
                flags333(slot,4,1); Game_SetWordMember_C01697(ptr333(slot),5u); changed=true;
            }
            if(!changed) flags333(slot,4,0);
        }
        if(Game_GetBit0OfWordB60C60(ptr333(slot))) {
            const float t=load<float>(time333)+dt;
            store<float>(time333,t);
            if(::ga2::floatFromBits(0x3dccccccu)<=t) {
                flags333(slot,0,0); store<uint32_t>(time333,0u);
            }
        }
        if(Game_GetBit2OfWordB60C60(ptr333(slot))) {
            flags333(slot,2,0);
            Game_CreateModelTasks_C01920(ptr333(slot),ptr333(slot+matrix333),
                gptr<uint32_t>(slot+vec333),static_cast<int32_t>(load<uint32_t>(armed333)));
            Game_ClearProjectedItemsForState_C02223(ptr333(load<uint32_t>(slot+part333)),
                ptr333(slot+vec333),static_cast<int32_t>(load<uint32_t>(slot+output333)));
            store<uint32_t>(armed333,0u);
        }
    }

    visible333(s,1); visible333(s+0x24u,1); visible333(s+0x4cu,1); visible333(s+0x78u,1);
    visible333(load<uint32_t>(s+0xa4u),1); visible333(load<uint32_t>(s+0xa8u),1);
    visible333(load<uint32_t>(s+0x70u),1); visible333(load<uint32_t>(s+0x74u),0);
    visible333(load<uint32_t>(s+0x9cu),1); visible333(load<uint32_t>(s+0xa0u),0);
    const int32_t n=load<int32_t>(slot+count333), m=load<int32_t>(slot+value333);
    const int32_t d=load<int32_t>(slot+denom333), e=load<int32_t>(slot+denom2_333);
    if(!d) trap::breakAt(kAddr_Game_UpdateCollisionCursor_C02680+0x7a8u,
                                 kAddr_Game_UpdateCollisionCursor_C02680+0x7a4u);
    const int32_t a=static_cast<int32_t>(static_cast<uint32_t>(trap::divLo(static_cast<int32_t>(static_cast<uint32_t>(n)*99u),d))+1u);
    const int32_t b=static_cast<int32_t>(static_cast<uint32_t>(trap::divLo(static_cast<int32_t>(static_cast<uint32_t>(m)*99u),e))+1u);
    const uint32_t def=load<uint32_t>(pulse333-4u);
    if(a<11) {
        visible333(load<uint32_t>(s+0x74u),1);
        if(!load<uint32_t>(s+0xc8u)) {
            cgStart333(sys,indexed333(load<uint32_t>(s+0x70u)),1);
            store<uint32_t>(s+0xc8u,1u);
        }
        if(load<uint32_t>(s+0xd0u)==def)
            store<uint32_t>(s+0xd0u,Game_AcquireSoundEntry_C01874(0x3cu,slot+0x190u));
    } else if(load<uint32_t>(s+0xc8u)==1u) {
        cgStart333(sys,indexed333(load<uint32_t>(s+0x70u)),2);
        store<uint32_t>(s+0xc8u,0u);
        const uint32_t handle=load<uint32_t>(s+0xd0u);
        if(handle!=def) {
            (void)Common_ReleaseBankSlot_C01875(handle);
            store<uint32_t>(s+0xd0u,def);
        }
    }
    if(b<11) {
        visible333(load<uint32_t>(s+0xa0u),1);
        if(!load<uint32_t>(s+0xccu)) {
            cgStart333(sys,indexed333(load<uint32_t>(s+0x9cu)),1);
            store<uint32_t>(s+0xccu,1u);
        }
        if(load<uint32_t>(s+0xd0u)==def)
            store<uint32_t>(s+0xd0u,Game_AcquireSoundEntry_C01874(0x6eu,slot+0x190u));
    } else if(load<uint32_t>(s+0xccu)==1u) {
        cgStart333(sys,indexed333(load<uint32_t>(s+0x9cu)),2);
        store<uint32_t>(s+0xccu,0u);
        const uint32_t handle=load<uint32_t>(s+0xd4u);
        if(handle!=def) {
            (void)Common_ReleaseBankSlot_C01875(handle);
            store<uint32_t>(s+0xd4u,def);
        }
    }
}
#endif
GA2_END_DISC_NS
