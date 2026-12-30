// Emitter range, cooldown, and facing checks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
// orig mugen-1 0x18bd68, eigou-1 0x191400, eigou-2 0x18c888; cluster C02163
void C02163(::ga2::gptr<void> self,::ga2::gptr<void> source,::ga2::gptr<void> emitter,
            ::ga2::gptr<void> config,float value,float dt)
{
    namespace vu=::ga2::vu0;
    using ::ga2::load; using ::ga2::store;
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0x30,16); w114::save(frame,0x38,17); w114::save(frame,0x40,31);
    const uint32_t sp=frame.addr();
    if (!(value<=load<float>(config.addr+0xc)) || !(load<float>(config.addr+0x10)<=value)) return;
    float timer=load<float>(emitter.addr+0x10);
    if (timer<=0.0f) {
        const uint32_t matrix=load<uint32_t>(emitter.addr+4);
        if (matrix) {
            constexpr uint32_t special=GA2_DISC_IS(EIGOU_1)?0x3fu:0x35u;
            if (load<uint32_t>(self.addr+0x168)==special) {
                Game_SwapCollisionEffect_C02054(emitter,self);
            } else {
                for (uint32_t i=0;i<3;++i) {
                    const float delta=load<float>(source.addr+0x190+4*i)-load<float>(matrix+0x30+4*i);
                    store<float>(sp+4*i,delta);
                    store<float>(sp+0x10+4*i,delta);
                }
                store<uint32_t>(sp+0x1c,load<uint32_t>(sp+0xc));
                auto vf4=vu::lqc2(sp+0x10);
                auto vf5=t35vu::squaredLength(vu::reg(5),vf4);
                auto vf6=vu::reg(6);
                t35vu::normalise(vf4,vf5,vf6);
                vu::set(4,vf4); vu::set(5,vf5); vu::set(6,vf6);
                vu::sqc2(sp+0x10,vf6);
                store<uint32_t>(sp+0x20,0); store<uint32_t>(sp+0x24,0);
                store<uint32_t>(sp+0x28,0x3f800000); store<uint32_t>(sp+0x2c,0);
                t35vu::multiplyRows(sp+0x20,matrix,sp+0x20,1);
                vf4=vu::lqc2(sp+0x10); vf5=vu::lqc2(sp+0x20);
                vf4=vu::mul<vu::XYZ>(vf4,vf4,vf5);
                vf4=vu::add<vu::X>(vf4,vf4,vu::bc<vu::y>(vf4));
                vf4=vu::add<vu::X>(vf4,vf4,vu::bc<vu::z>(vf4));
                vu::set(4,vf4); vu::set(5,vf5);
                if (vu::lane<vu::x>(vf4)<0.0f) return;
                Game_CreateOwnedAndSprite_C02159(self,emitter,config);
                // The sprite call clears f13, which the common cooldown tail subtracts.
                dt=0.0f;
            }
            timer=load<float>(emitter.addr+0x10)+load<float>(config.addr+8);
        }
    }
    store<float>(emitter.addr+0x10,timer-dt);
}
GA2_END_DISC_NS
#endif
