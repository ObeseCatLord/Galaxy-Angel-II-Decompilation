// C02580 transition cases, using the original call-in entry on each disc.
#include "w_t115_support.h"
#include "ga2/bits.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj=0x00900000u,sys=0x00910000u,target=0x00920000u,mgr=0x00921000u;
constexpr uint32_t sysGlobal[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
void camera310(bool guest)
{
    Env e;
    if (!e.ok) return;
    e.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memset(mem(obj),0,0x200u);
    std::memset(mem(sys),0,0x700u);
    std::memset(mem(target),0,0x1200u);
    put32(sysGlobal[GA2_DISC],sys);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(sys+0x448u,1u);
    constexpr uint32_t pos=0x180u;
#elif GA2_DISC_IS(EIGOU_1)
    put32(sys+0x4f0u,1u);
    constexpr uint32_t pos=0x190u;
#else
    put32(sys+0x450u,1u);
    constexpr uint32_t pos=0x190u;
#endif
    auto run=[&](float dt) {
        return invoke<&Game_UpdateMapViewCamera_C02580>(e,guest,kAddr_Game_UpdateMapViewCamera_C02580,dt,gptr<void>(obj));
    };
    // The disabled flag returns immediately when the system is already in use.
    put32(obj+0x174u,1u);
    put32(obj+0x150u,1u);
    run(1.f);
    GA2T_CHECK(get32(obj+0x150u)==1u);
    put32(obj+0x174u,0u);
    // A zero length transition completes and copies the next state.
    put32(obj+0x154u,3u);
    put32(obj+0x160u,floatBitsOf(2.f));
    put32(obj+0x168u,floatBitsOf(4.f));
    put32(obj+0x180u,floatBitsOf(2.f));
    put32(obj+0x188u,floatBitsOf(4.f));
    run(0.25f);
    GA2T_CHECK(get32(obj)==floatBitsOf(2.f) && get32(obj+8u)==floatBitsOf(4.f));
    GA2T_CHECK(get32(obj+0x150u)==3u);
    // A tracked target with no remaining time snaps to its scaled coordinates.
    put32(obj+0x150u,2u); put32(obj+0x154u,0u); put32(obj+0x170u,target);
    put32(target+pos,floatBitsOf(1000.f)); put32(target+pos+8u,floatBitsOf(2000.f));
    run(1.f);
    const float eps=::ga2::floatFromBits(0x3a83126eu);
    GA2T_CHECK(get32(obj)==floatBitsOf(1000.f*eps) && get32(obj+8u)==floatBitsOf(2000.f*eps));
    GA2T_CHECK(get32(obj+0x150u)==0u);
    // If the saved view is already on the target, finish even with time left.
    // The fixed destination still differs and must be ignored in tracked mode.
    put32(obj+0x150u,2u); put32(obj+0x154u,3u);
    put32(obj+0x178u,floatBitsOf(1.f)); put32(obj+0x17cu,floatBitsOf(1.f));
    put32(obj+0x180u,floatBitsOf(1.f)); put32(obj+0x188u,floatBitsOf(2.f));
    run(0.25f);
    GA2T_CHECK(get32(obj+0x178u)==floatBitsOf(0.75f) && get32(obj+0x150u)==3u);
    GA2T_CHECK(get32(obj)==floatBitsOf(1000.f*eps) && get32(obj+8u)==floatBitsOf(2000.f*eps));
    // State 3 follows the live manager only while it has a target.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t managerOffset=0x514u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t managerOffset=0x5c4u;
#else
    constexpr uint32_t managerOffset=0x524u;
#endif
    put32(sys+managerOffset,mgr);
    put32(mgr+0x24u,1u); put32(mgr+0x20u,target);
    put32(obj+0x150u,3u);
    run(0.5f);
    GA2T_CHECK(get32(obj)==floatBitsOf(1000.f*eps) && get32(obj+8u)==floatBitsOf(2000.f*eps));
    put32(mgr+0x24u,0u);
    put32(obj,0x12345678u);
    run(0.5f);
    GA2T_CHECK(get32(obj)==0x12345678u);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW310Camera()
{
    const int before=::ga2test::counters().failures;
    camera310(false); camera310(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW310Camera);
}
GA2_END_DISC_NS
