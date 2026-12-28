#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x17d318, mugen-2 0x17edb8; cluster C06882
// Update the enemy's selected-unit state and steering.
void CUnitEnemy_vfn_4(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,31);
    store<uint32_t>(frame.addr()+0x30,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    ::ga2::g_env.ctx->f[20]=dt;
    if (load<uint32_t>(self.addr+0x2f0)==1) {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t sceneSlot=0x2cca6c;
#else
        constexpr uint32_t sceneSlot=0x2ce58c;
#endif
        uint32_t scene=load<uint32_t>(sceneSlot);
        int32_t key=load<int32_t>(scene+0x544);
        uint32_t selected=Game_GetTableWord174(gptr<void>(scene),key);
        bool resetSwing=false;
        if (load<uint32_t>(selected+0x2fc)==self.addr) {
            scene=load<uint32_t>(sceneSlot);
            key=load<int32_t>(scene+0x544);
            selected=Game_GetTableWord174(gptr<void>(scene),key);
            resetSwing=load<int32_t>(selected+0x5ec)>=6;
        }
        if (resetSwing) {
            store<uint32_t>(self.addr+0x21c,0);
            store<uint32_t>(self.addr+0x1a8,0);
            Game_ResetSwingAndStep(self,dt);
        } else {
            const uint32_t mode=load<uint32_t>(self.addr+0x2f4);
            if (mode==0) Game_SelectNearbyUnit_C06887(self,dt);
            else if (mode==1) Game_UpdateBoundarySteering_C06888(self,dt);
            else if (mode==2 || mode==3) {
                const uint32_t target=load<uint32_t>(self.addr+0x2fc);
                if (target!=0 && load<uint32_t>(target+0x364)!=0 &&
                    (mode==3 || load<int32_t>(target+0x1d0)>0)) {
                    if (mode==2) {
                        const uint32_t entry=load<uint32_t>(self.addr+8)+0x28;
                        const int32_t adjust=load<int16_t>(entry);
                        // The table accessor leaves its indexed base in a1.
                        // The caller sets f12 before jalr and a0 in the delay slot.
                        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),
                            gptr<void>(self.addr+static_cast<uint32_t>(adjust)),dt);
                    } else {
                        store<uint32_t>(self.addr+0x2f4,2);
                        (void)Game_CallResolveTransitionIfNoCrossing_C01699(
                            gptr<void>(load<uint32_t>(sceneSlot)),gptr<float>(frame.addr()),
                            gptr<float>(self.addr+0x180),gptr<float>(target+0x180));
                        Game_TrackTargetDirection_C06891(self,gptr<float>(frame.addr()),dt);
                    }
                } else {
                    const uint32_t randomize=load<uint32_t>(self.addr+0x1f4);
                    store<uint32_t>(self.addr+0x2f4,0);
                    store<uint32_t>(self.addr+0x2f8,0);
                    store<uint32_t>(self.addr+0x2fc,self.addr);
                    store<uint32_t>(self.addr+0x1fc,0);
                    if (randomize!=0) Game_RandomizeFloatPair(self);
                }
            }
        }
    }
    ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(frame.addr()+0x30));
}
#endif
GA2_END_DISC_NS
