#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
struct SavedFloat402 {
    uint32_t address;
    ~SavedFloat402() { ::ga2::g_env.ctx->f[20]=load<float>(address); }
};
#if GA2_FAMILY_IS(A)
void unitCallback402(uint32_t object,uint32_t slot,float dt)
{
    const uint32_t entry=load<uint32_t>(object+8)+slot;
    const uint32_t adjusted=object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),gptr<void>(adjusted),dt);
}
void animation402(uint32_t object,uint64_t state)
{
    const uint32_t animator=load<uint32_t>(object+0x624), entry=load<uint32_t>(animator)+0x28;
    const uint32_t adjusted=animator+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    ::ga2::call<void(gptr<void>,uint64_t)>(load<uint32_t>(entry+4),gptr<void>(adjusted),state);
}
uint64_t animationReady402(uint32_t object)
{
    const uint32_t animator=load<uint32_t>(object+0x624), entry=load<uint32_t>(animator)+0x38;
    const uint32_t adjusted=animator+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
    return ::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(entry+4),gptr<void>(adjusted));
}
#endif
}
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x18c5e8; cluster C02126
// Advance an enemy attack or reset its target when it is no longer valid.
void CUnitEnemy_vfn_9(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20); w114::save(frame,0,16); w114::save(frame,8,31);
    store<float>(frame.addr()+0x10,::ga2::g_env.ctx->f[20]); SavedFloat402 saved{frame.addr()+0x10};
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t s=self.addr, target=load<uint32_t>(s+0x360);
    if(target && load<uint32_t>(target+0x184) && load<uint32_t>(target+0x3ec) &&
       load<int32_t>(target+0x208)>0 && load<int32_t>(s+0x21c)>0 && target!=s) {
        if(load<uint32_t>(s+0x22c) && load<uint32_t>(s+0x230) &&
           load<int32_t>(s+0x228)>=load<int32_t>(s+0x224)) {
            store<uint32_t>(s+0x354,3); return;
        }
        C02164(dt,self);
        const uint32_t entry=load<uint32_t>(s+8)+0x28;
        const uint32_t adjusted=s+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry)));
        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),gptr<void>(adjusted),dt);
        return;
    }
    const uint32_t randomize=load<uint32_t>(s+0x238);
    store<uint32_t>(s+0x354,0); store<uint32_t>(s+0x35c,0); store<uint32_t>(s+0x720,0);
    store<uint32_t>(s+0x360,s); store<uint32_t>(s+0x240,0);
    if(randomize) Game_RandomizeFloatPair(self);
}
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x187ce0, eigou-2 0x188800; cluster C07297
// Update the enemy's movement or retarget an inactive target.
void Game_UnitEnemyUpdate_C07297(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x30); w114::save(frame,0x10,16); w114::save(frame,0x18,17); w114::save(frame,0x20,31);
    store<float>(frame.addr()+0x28,::ga2::g_env.ctx->f[20]); SavedFloat402 saved{frame.addr()+0x28};
    ::ga2::g_env.ctx->f[20]=dt;
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x330)!=1) return;
    constexpr uint32_t slot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
    const uint32_t game=load<uint32_t>(slot); const int32_t index=load<int32_t>(game+0x554);
    const uint32_t selected=index>0?Game_GetTableWord178(gptr<void>(game),index):0;
    if(selected && load<uint32_t>(selected+0x340)==s && load<int32_t>(selected+0x648)>=6) {
        store<uint32_t>(s+0x258,0); store<uint32_t>(s+0x1b8,0);
        Game_ResetSwingAndStep(self,dt); return;
    }
    if(load<uint32_t>(s+0x334)!=3) { CUnit_vfn_4(self,dt); return; }
    const uint32_t target=load<uint32_t>(s+0x340);
    if(target && load<uint32_t>(target+0x3bc)) {
        store<uint32_t>(s+0x334,2);
        (void)Game_CallResolveTransitionIfNoCrossing_C01699(gptr<void>(load<uint32_t>(slot)),gptr<float>(frame.addr()),gptr<float>(s+0x190),gptr<float>(target+0x190));
        Game_TrackTargetDirection_C02148(self,gptr<float>(frame.addr()),dt); return;
    }
    const uint32_t randomize=load<uint32_t>(s+0x22c);
    store<uint32_t>(s+0x334,0); store<uint32_t>(s+0x33c,0); store<uint32_t>(s+0x340,s); store<uint32_t>(s+0x234,0);
    if(randomize) Game_RandomizeFloatPair(self);
}
#endif
#if GA2_FAMILY_IS(A)
// orig zettai 0x172088, mugen-2 0x173b28; cluster C06854
// Dispatch the crest unit state and advance its animation state.
void Game_UnitCrestUpdate_C06854(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20); w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t s=self.addr;
    if(load<uint32_t>(s+0x2f0)!=1) return;
    switch(load<uint32_t>(s+0x2f4)) {
    case 0: Game_SelectNearbyUnit_C06887(self,dt); break;
    case 1: Game_UpdateBoundarySteering_C06888(self,dt); break;
    case 2: unitCallback402(s,0x40,dt); break;
    case 3: unitCallback402(s,0x48,dt); break;
    case 4: Game_UnitRetarget_C06858(self,dt); break;
    case 5: unitCallback402(s,0x50,dt); break;
    case 6: C01960(self,dt); break;
    case 7: C01961(self,dt); break;
    default: break;
    }
    if(load<int32_t>(s+0x1dc)<=0) return;
    if(load<uint32_t>(s+0x168)==4 && load<int32_t>(s+0x5ec)>=3) return;
    const uint32_t state=load<uint32_t>(s+0x2f4);
    if(state!=2 && state!=3 && state!=5) {
        if(state==0 && load<uint32_t>(s+0x1f4) && load<float>(s+0x36c)!=0.f) return;
        if(load<uint32_t>(s+0x970)==2) {
            store<uint32_t>(s+0x970,3); animation402(s,3);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),s+0x180,self);
        }
        if(load<uint32_t>(s+0x970)==1 && animationReady402(s)==0) {
            store<uint32_t>(s+0x970,2); animation402(s,2); Game_QueueTreesOfKind9D_C01878(s);
        }
    }
    if(load<uint32_t>(s+0x970)==3 && animationReady402(s)!=1) {
        store<uint32_t>(s+0x970,0); animation402(s,0); Game_QueueTreesOfKind9D_C01878(s);
    }
}
#endif
GA2_END_DISC_NS
