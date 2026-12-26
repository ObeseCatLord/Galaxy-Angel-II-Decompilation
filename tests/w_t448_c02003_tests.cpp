#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, target=0x920000u, replacement=0x930000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t targetOff=0x360, validOff=0x3ec, healthOff=0x208, remainingOff=0x21c;
constexpr uint32_t fallbackOff=0xb7c, stateOff=0x354, stateAuxOff=0x35c, auxiliaryOff=0x720;
constexpr uint32_t resetOff=0x240, pendingOff=0x238, radiusOff=0x968, stateTag=0x14;
constexpr uint32_t firstFlagOff=0x22c, secondFlagOff=0x230, compareAOff=0x228, compareBOff=0x224;
#else
constexpr uint32_t targetOff=0x340, validOff=0x3bc, healthOff=0x204, remainingOff=0x210;
constexpr uint32_t fallbackOff=0xa7c, stateOff=0x334, stateAuxOff=0x33c, auxiliaryOff=0x648;
constexpr uint32_t resetOff=0x234, pendingOff=0x22c, radiusOff=0x860, stateTag=0x0a;
constexpr uint32_t firstFlagOff=0x220, secondFlagOff=0x224, compareAOff=0x21c, compareBOff=0x218;
#endif
void seedValid()
{
    put32(self+targetOff,target); put32(self+remainingOff,1);
#if GA2_DISC_IS(EIGOU_1)
    put32(target+0x184,1);
#endif
    put32(target+validOff,1); put32(target+healthOff,1);
    put32(target+0x16c,stateTag); put32(target+(GA2_DISC_IS(EIGOU_1)?0x7c0:0x6e0),floatBitsOf(1.f));
    put32(self+0x190+0x16c,stateTag); put32(self+0x190+(GA2_DISC_IS(EIGOU_1)?0x7c0:0x6e0),floatBitsOf(0.f));
    put32(self+0x190,floatBitsOf(0.f)); put32(self+0x194,floatBitsOf(0.f)); put32(self+0x198,floatBitsOf(0.f));
    put32(target+0x190,floatBitsOf(3.f)); put32(target+0x194,floatBitsOf(4.f)); put32(target+0x198,floatBitsOf(0.f));
    put32(target+radiusOff,floatBitsOf(0.5f));
    put32(self+firstFlagOff,1); put32(self+secondFlagOff,1);
    put32(self+compareAOff,7); put32(self+compareBOff,2);
    put32(self+fallbackOff,0); put32(self+stateOff,9);
}
void checkC02003(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    auto call=[&] { env.prepare(); invoke<&CUnitOldCrest_vfn_8>(env,guest,kAddr_CUnitOldCrest_vfn_8,gptr<void>(self),0.125f); };

    // Invalid link without fallback resets all listed fields and points the link back to self.
    put32(self+targetOff,0); put32(self+fallbackOff,0); put32(self+pendingOff,0);
    put32(self+stateOff,6); put32(self+stateAuxOff,7); put32(self+auxiliaryOff,8); put32(self+resetOff,9);
    call();
    GA2T_CHECK(get32(self+stateOff)==0 && get32(self+stateAuxOff)==0 && get32(self+auxiliaryOff)==0);
    GA2T_CHECK(get32(self+targetOff)==self && get32(self+resetOff)==0);
    GA2T_CHECK(!guest || env.preserved());

    // Fallback mode adopts the saved replacement, sets state 4, and clears its two auxiliaries.
    put32(self+targetOff,0); put32(self+targetOff+4,replacement); put32(self+fallbackOff,1);
    put32(self+stateOff,8); put32(self+stateAuxOff,7); put32(self+auxiliaryOff,8); put32(self+resetOff,9);
    call();
    GA2T_CHECK(get32(self+stateOff)==4 && get32(self+targetOff)==replacement);
    GA2T_CHECK(get32(self+auxiliaryOff)==0 && get32(self+resetOff)==0);
    GA2T_CHECK(get32(self+stateAuxOff)==7 && (!guest || env.preserved()));

    // Valid link and both flags set with a non-less comparison select state 3 after real VU distance math.
    seedValid(); call();
    GA2T_CHECK(get32(self+stateOff)==3 && get32(self+targetOff)==target);
    GA2T_CHECK(floatBitsOf(env.ctx.vu0_q)==floatBitsOf(5.f));
    GA2T_CHECK(env.preserved());

    // A zero first flag takes the C02164 and C01955 path. Give the real emitter
    // an empty vector and the real aim updater an unknown state, so both callees
    // take their defined no-op exits while the caller's distance remains visible.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t vectorOff=0x3d8, aimStateOff=0x720;
#else
    constexpr uint32_t vectorOff=0x3a8, aimStateOff=0x648;
#endif
    put32(self+vectorOff+4,0x940000u); put32(self+vectorOff+8,0x940000u);
    put32(self+firstFlagOff,0); put32(self+stateOff,9);
    put32(self+aimStateOff,0x7fffffffu);
    call();
    GA2T_CHECK(get32(self+stateOff)==9);
    GA2T_CHECK(get32(self+targetOff)==target);
    GA2T_CHECK(get32(self+aimStateOff)==0x7fffffffu);
    GA2T_CHECK(floatBitsOf(env.ctx.vu0_q)==floatBitsOf(5.f));
    GA2T_CHECK(env.preserved());
}
}
int runW448C02003()
{
    const auto savedEnvironment = ::ga2::g_env;
    const int before=::ga2test::counters().failures;
    checkC02003(false); checkC02003(true);
    ::ga2::g_env = savedEnvironment;
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW448C02003);
}
#endif
GA2_END_DISC_NS
