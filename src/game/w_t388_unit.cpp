// Unit dispatch and directional emitter.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t35_vu.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
// orig zettai 0x1712d0, mugen-1 0x17bbb8, mugen-2 0x172d70, eigou-1 0x17fa20, eigou-2 0x17c6d8; cluster C01929
void CUnit_vfn_2(gptr<void> self,float dt)
{
    ::ga2::GuestFrame f(0x20);
    w114::save(f,0,16); w114::save(f,8,31); store<float>(f.addr()+0x10,::ga2::g_env.ctx->f[20]);
    struct Saved { uint32_t sp; ~Saved(){ ::ga2::g_env.ctx->f[20]=load<float>(sp+0x10); } } saved{f.addr()};
    ::ga2::g_env.ctx->f[20]=dt;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t enabled=0x184;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t enabled=0x180;
#else
    constexpr uint32_t enabled=0x178;
#endif
    if (!load<uint32_t>(self.addr+enabled)) {
#if GA2_DISC_IS(EIGOU_1)
        Game_ClearSubObjectWord_C02217(self);
        Game_HideCgListsOfObject_C02200(self);
#else
        constexpr uint32_t subOffset=GA2_FAMILY_IS(A)?0x624:0x684;
        const uint32_t sub=load<uint32_t>(self.addr+subOffset);
        const uint32_t slot=load<uint32_t>(sub)+0x60;
        const uint32_t adjusted=sub+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
        const uint64_t word=::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(slot+4),gptr<void>(adjusted));
        store<uint32_t>(static_cast<uint32_t>(word),0);
#endif
        return;
    }
#if GA2_FAMILY_IS(A)
    C06884(dt,self);
    (void)CObjBase_vfn_2(self);
    Game_StepSceneObjectVisual_C06915(self.addr,dt);
    Game_UpdateSceneMarker_C06902(self);
#else
    C02139(self,dt);
    (void)CObjBase_vfn_2(self);
    Game_StepSceneObjectVisual_C02211(self.addr,dt);
    C02190(self);
#endif
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x18ba58, eigou-1 0x1910f0, eigou-2 0x18c578; cluster C02161
void C02161(gptr<void> self,gptr<void> source,gptr<void> emitter,gptr<void> config)
{
    namespace vu=::ga2::vu0;
    ::ga2::GuestFrame f(0x50);
    w114::save(f,0x30,16); w114::save(f,0x38,17); w114::save(f,0x40,31);
    const uint32_t sp=f.addr(), matrix=load<uint32_t>(emitter.addr+4);
    for (uint32_t i=0;i<3;++i) {
        const float delta=load<float>(source.addr+0x190+4*i)-load<float>(matrix+0x30+4*i);
        store<float>(sp+4*i,delta); store<float>(sp+0x10+4*i,delta);
    }
    store<uint32_t>(sp+0xc,0x3f800000u); store<uint32_t>(sp+0x1c,0x3f800000u);
    auto vf4=vu::lqc2(sp+0x10); auto vf5=t35vu::squaredLength(vu::reg(5),vf4); auto vf6=vu::reg(6);
    t35vu::normalise(vf4,vf5,vf6);
    vu::set(4,vf4); vu::set(5,vf5); vu::set(6,vf6); vu::sqc2(sp+0x10,vf6);
    store<uint32_t>(sp+0x20,0); store<uint32_t>(sp+0x24,0);
    store<uint32_t>(sp+0x28,0x3f800000u); store<uint32_t>(sp+0x2c,0);
    t35vu::multiplyRows(sp+0x20,load<uint32_t>(emitter.addr+4),sp+0x20,1);
    vf4=vu::lqc2(sp+0x10); vf5=vu::lqc2(sp+0x20);
    vf4=vu::mul<vu::XYZ>(vf4,vf4,vf5);
    vf4=vu::add<vu::X>(vf4,vf4,vu::bc<vu::y>(vf4));
    vf4=vu::add<vu::X>(vf4,vf4,vu::bc<vu::z>(vf4));
    vu::set(4,vf4); vu::set(5,vf5); ::ga2::setGpr128(25,vu::qmfc2(vf4));
    if (vu::lane<vu::x>(vf4)<0.0f) return;
    Game_CreateMatrixAndSprite_C02154(self,emitter,config);
    const float random=static_cast<float>(static_cast<int32_t>(Common_RandomNext31()));
    const float variation=::ga2::fdivS(load<float>(config.addr+0x10)*random,::ga2::floatFromBits(0x4effffffu));
    const float interval=load<float>(config.addr+0xc)+variation;
    store<float>(emitter.addr+0x10,load<float>(emitter.addr+0x10)+interval);
}
#endif
GA2_END_DISC_NS
