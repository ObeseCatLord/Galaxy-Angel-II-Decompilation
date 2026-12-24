// Synthetic selection and view shake cases.
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00900000u, sys=0x00910000u, root=0x00920000u, cam=0x00930000u;
constexpr uint32_t fwAddr[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t sysAddr[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t rootAddr[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
void fp(uint32_t a,float v) { put32(a,floatBitsOf(v)); }
void shake310(bool guest)
{
    Env e;
    if (!e.ok) return;
    e.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    std::memset(mem(self),0,0x130u);
    std::memset(mem(sys),0,0x700u);
    std::memset(mem(root),0,0x100u);
    std::memset(mem(cam),0,0x100u);
    put32(fwAddr[GA2_DISC],root+0x100u);
    fp(root+0x108u,1.f);
    put32(sysAddr[GA2_DISC],sys);
    put32(rootAddr[GA2_DISC],root);
    put32(root+0xcu,root+0x40u);
    put32(root+0x44u,cam);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(sys+0x448u,1u);
#else
#if GA2_DISC_IS(EIGOU_1)
    put32(sys+0x4f0u,1u);
#else
    put32(sys+0x450u,1u);
#endif
#endif
    auto run=[&](float dt) {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        return invoke<&Game_UpdateViewShake_C06981>(e,guest,kAddr_Game_UpdateViewShake_C06981,dt,gptr<void>(self));
#else
        return invoke<&Game_UpdateViewShake_C02406>(e,guest,kAddr_Game_UpdateViewShake_C02406,dt,gptr<void>(self));
#endif
    };
    fp(self+0xb0u,0.25f);
    run(0.125f);
    GA2T_CHECK(get32(self+0xb0u)==floatBitsOf(0.375f));
    fp(self+0xb0u,1.5f);
    run(0.25f);
    GA2T_CHECK(get32(self+0xb0u)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(self+0xacu)==floatBitsOf(0.5f));
    GA2T_CHECK(get32(self+0xa0u)==2u && get32(self+0xa4u)==1u);
    GA2T_CHECK(!guest || e.preserved());
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
void selection310(bool guest)
{
    Env e;
    if (!e.ok) return;
    e.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t range=0x00940000u,out=0x00941000u,handle=0x00942000u,event=0x00944000u;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t handlesGlobal=0x2d29c0u,eventGlobal=0x2f0e68u;
#else
    constexpr uint32_t handlesGlobal=0x2d3a40u,eventGlobal=0x2f1f28u;
#endif
    std::memset(mem(root),0,0x100u);
    std::memset(mem(self),0,0x110u);
    std::memset(mem(handle),0,0x144cu);
    std::memset(mem(event),0,0x100u);
    put32(fwAddr[GA2_DISC],root);
    put32(handlesGlobal,handle);
    put32(eventGlobal,event);
    // A valid handle resolves to an entry object even with an empty range.
    constexpr uint32_t gen=0x00950000u, slots=0x00950100u, entry=0x00950200u;
    std::memset(mem(gen),0,0x300u);
    put32(handle+4u,slots); put32(handle+8u,slots+4u); put32(handle+0x14u,gen);
    put32(gen,1u); put32(slots,entry); put32(event+0x20u,0x10000u);
    put32(entry+0x50u,0u);
    put32(range,0u); put32(range+4u,5u); put32(range+8u,4u);
    put32(self+0xf8u,9u);
    auto run=[&](int64_t dir,int64_t count) {
        return invoke<&Game_ChangeEventSelection_C07316>(e,guest,kAddr_Game_ChangeEventSelection_C07316,
            gptr<void>(self),0ull,dir,count,gptr<int32_t>(range),gptr<int32_t>(out));
    };
    GA2T_CHECK(run(0,2)==4u && get32(self+0xf8u)==9u);
    GA2T_CHECK(run(0,3)==1u && get32(self+0xf8u)==5u);
    GA2T_CHECK(run(0,0x100000000ll)==1u && get32(self+0xf8u)==5u);
    GA2T_CHECK(run(0,-0x100000000ll)==4u);
    put32(self+0xf8u,11u);
    GA2T_CHECK(run(0x100000000ll,3)==1u && get32(self+0xf8u)==11u);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
}
int runW310View()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) {
        shake310(guest);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        selection310(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW310View);
}
GA2_END_DISC_NS
