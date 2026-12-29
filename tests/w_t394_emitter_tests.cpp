// Synthetic emitter target selection and cooldown coverage.
#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void emitter394(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t self=0x900000, game=0x910000, target=0x920000;
    constexpr uint32_t entries=0x930000, config=0x940000, matrix=0x950000;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gameSlot=0x2f7070, vectorOffset=0x3d8, targetOffset=0x360, mode=0x3a8;
    constexpr uint32_t min=0x3d4, max=0x3d0, alive=0x3ec, scale=0x7c0, state=0x14;
    constexpr uint32_t list=0x7d8, table=0xea4;
#else
    constexpr uint32_t gameSlot=GA2_DISC_IS(MUGEN_1)?0x2e8fbc:0x2ea06c;
    constexpr uint32_t vectorOffset=0x3a8, targetOffset=0x340, mode=0x388;
    constexpr uint32_t min=0x3a4, max=0x3a0, alive=0x3bc, scale=0x6e0, state=0xa;
    constexpr uint32_t list=0x714, table=0xcb8;
#endif
    put32(gameSlot,game); put32(self+targetOffset,target);
    put32(self+vectorOffset+4,entries); put32(self+vectorOffset+8,entries+0x30);
    put32(self+min,floatBitsOf(0.f)); put32(self+max,floatBitsOf(20.f));
    put32(target+0x16c,state); put32(target+scale,floatBitsOf(0.f));
    put32(target+0x190,floatBitsOf(5.f)); put32(target+alive,1);
    put32(game+0x178,target); put32(game+list,0x0000ff00);
    put32(game+table,config); put32(config+4,1); put32(config+0x84,6);
    put32(config+0x8c,floatBitsOf(2.f)); put32(config+0x90,floatBitsOf(1.f));
    put32(entries+4,matrix); put32(entries+0x10,floatBitsOf(1.f));
    put32(entries+0x18+4,matrix); put32(entries+0x18+8,1); put32(entries+0x18+0x10,floatBitsOf(3.f));
    // Retarget both entries, decrement the first timer and leave the gated second unchanged.
    put32(self+mode,1);
    env.prepare(); invoke<&C02164>(env,guest,kAddr_C02164,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(entries+0x14)==target && get32(entries+0x18+0x14)==target);
    GA2T_CHECK(get32(entries+0x10)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(entries+0x18+0x10)==floatBitsOf(3.f));
    GA2T_CHECK(!guest || env.preserved());
    // An out-of-range target prevents any cooldown updates.
    put32(self+mode,0); put32(self+max,floatBitsOf(4.f));
    env.prepare(); invoke<&C02164>(env,guest,kAddr_C02164,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(entries+0x10)==floatBitsOf(0.75f));
    GA2T_CHECK(!guest || env.preserved());
    // A rejected shot leaves the displacement and normalized direction in VF4 and VF6.
    put32(self+max,floatBitsOf(20.f));
    put32(self+vectorOffset+8,entries+0x18);
    put32(matrix+0x30,floatBitsOf(2.f));
    put32(matrix+0x20,floatBitsOf(1.f));
    for(uint32_t kind:{4u,5u}) {
        put32(config+4,kind);
        for(bool tooFar:{true,false}) {
            put32(config+0x10,floatBitsOf(tooFar?4.f:10.f));
            put32(config+0x14,floatBitsOf(tooFar?0.f:6.f));
            env.prepare();
            env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
            invoke<&C02164>(env,guest,kAddr_C02164,0.25f,gptr<void>(self));
            GA2T_CHECK(env.ctx.vu0_vf[4][0]==3.f);
            GA2T_CHECK(env.ctx.vu0_vf[5][0]==3.f);
            GA2T_CHECK(env.ctx.vu0_vf[6][0]>0.999f && env.ctx.vu0_vf[6][0]<1.001f);
            GA2T_CHECK(get32(entries+0x10)==floatBitsOf(0.75f));
            GA2T_CHECK(!guest || env.preserved());
        }
    }
    // Empty vectors do not read the target.
    put32(self+vectorOffset+8,entries); put32(self+targetOffset,0);
    env.prepare(); invoke<&C02164>(env,guest,kAddr_C02164,0.25f,gptr<void>(self));
    GA2T_CHECK(get32(entries+0x10)==floatBitsOf(0.75f));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW394Emitter()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) emitter394(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW394Emitter);
}
#endif
GA2_END_DISC_NS
