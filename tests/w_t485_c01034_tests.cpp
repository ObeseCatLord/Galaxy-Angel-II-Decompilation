#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00940000u, arg=0x00950000u;
constexpr uint32_t firstOff=GA2_FAMILY_IS(A)?0x1f0u:GA2_DISC_IS(EIGOU_1)?0x254u:0x1f4u;
constexpr uint32_t secondOff=GA2_FAMILY_IS(A)?0x1f4u:GA2_DISC_IS(EIGOU_1)?0x258u:0x1f8u;

uint64_t entrySp(Env &env) { return t115test::get(env.ctx,29u); }
void setup(Env &env, uint32_t active, uint32_t first, int32_t second)
{
    clearArena();
    env.prepare();
    put32(self+8u,active);
    put32(self+0x0cu,0xfeedbeefu);
    put32(arg+firstOff,first);
    put32(arg+secondOff,static_cast<uint32_t>(second));
}
void checkFrame(const Env &env, uint64_t sp)
{
    const uint32_t frame=static_cast<uint32_t>(sp)-0x30u;
    GA2T_CHECK(t115test::get(env.ctx,29u)==sp);
    GA2T_CHECK(get64(frame+0x00u)==pattern(16u));
    GA2T_CHECK(get64(frame+0x08u)==pattern(17u));
    GA2T_CHECK(get64(frame+0x10u)==pattern(18u));
    GA2T_CHECK(get64(frame+0x18u)==pattern(19u));
    GA2T_CHECK(get64(frame+0x20u)==kReturn);
}
void inactive(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env,0u,0x1eu,0);
    const uint64_t sp=entrySp(env);
    invoke<&CConfigWin2_vfn_8>(env,guest,kAddr_CConfigWin2_vfn_8,gptr<void>(self),gptr<void>(arg),int64_t{0});
    GA2T_CHECK(get32(self+8u)==0u && get32(self+0x0cu)==0xfeedbeefu);
    checkFrame(env,sp);
    GA2T_CHECK(env.preserved());
}
void modeOneClears(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env,1u,0x77u,1);
    const uint64_t sp=entrySp(env);
    invoke<&CConfigWin2_vfn_8>(env,guest,kAddr_CConfigWin2_vfn_8,gptr<void>(self),gptr<void>(arg),int64_t{1});
    GA2T_CHECK(get32(self+8u)==0u && get32(self+0x0cu)==0xfeedbeefu);
    checkFrame(env,sp);
    GA2T_CHECK(env.preserved());
}
void otherModePreserves(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env,1u,0x77u,0);
    const uint64_t sp=entrySp(env);
    invoke<&CConfigWin2_vfn_8>(env,guest,kAddr_CConfigWin2_vfn_8,gptr<void>(self),gptr<void>(arg),int64_t{2});
    GA2T_CHECK(get32(self+8u)==1u && get32(self+0x0cu)==0xfeedbeefu);
    checkFrame(env,sp);
    GA2T_CHECK(env.preserved());
}
void modeZeroSecondNonzero(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env,1u,0x1eu,7);
    const uint64_t sp=entrySp(env);
    invoke<&CConfigWin2_vfn_8>(env,guest,kAddr_CConfigWin2_vfn_8,gptr<void>(self),gptr<void>(arg),int64_t{0});
    GA2T_CHECK(get32(self+8u)==0u && get32(self+0x0cu)==0xfeedbeefu);
    checkFrame(env,sp);
    GA2T_CHECK(env.preserved());
}
void modeZeroNon30Clears(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env,1u,0x20u,0);
    const uint64_t sp=entrySp(env);
    invoke<&CConfigWin2_vfn_8>(env,guest,kAddr_CConfigWin2_vfn_8,gptr<void>(self),gptr<void>(arg),int64_t{0});
    GA2T_CHECK(get32(self+8u)==0u && get32(self+0x0cu)==0xfeedbeefu);
    checkFrame(env,sp);
    GA2T_CHECK(env.preserved());
}

void modeZeroCode30(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env,1u,0x1eu,0);
    const uint64_t sp=entrySp(env);
    invoke<&CConfigWin2_vfn_8>(env,guest,kAddr_CConfigWin2_vfn_8,gptr<void>(self),gptr<void>(arg),int64_t{0});
    GA2T_CHECK(get32(self+8u)==0u && get32(self+0x0cu)==2u);
    checkFrame(env,sp);
    GA2T_CHECK(env.preserved());
}
}

int runW485C01034()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        inactive(guest);
        modeOneClears(guest);
        otherModePreserves(guest);
        modeZeroSecondNonzero(guest);
        modeZeroNon30Clears(guest);
        modeZeroCode30(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW485C01034);
}
GA2_END_DISC_NS
#endif
