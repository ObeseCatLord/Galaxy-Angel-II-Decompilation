// Synthetic state-dispatch tests using the disc-specific listing offsets.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object404=0x900000, game404=0x910000;
constexpr uint32_t slots404[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
void seed404(Env &env,uint32_t mode)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(slots404[GA2_DISC],game404);
    put32(game404+(GA2_FAMILY_IS(A)?0x448u:GA2_DISC_IS(EIGOU_1)?0x4f0u:0x450u),mode);
}
void list404(bool guest,uint32_t mode)
{
    Env env; if(!env.ok) return; seed404(env,mode);
    put32(object404+0x7c,0x81); // +0x60 list flags
    put32(object404+0x90,1); // previous list state, changed only by mode-zero transition
    env.prepare();
#if GA2_FAMILY_IS(A)
    invoke<&C06942>(env,guest,kAddr_C06942,0.25f,gptr<void>(object404));
#else
    invoke<&C02311>(env,guest,kAddr_C02311,0.25f,gptr<void>(object404));
#endif
    GA2T_CHECK(get32(object404+0x7c)==(mode<=4?0x80u:0x81u));
    GA2T_CHECK(get32(object404+0x90)==(mode==0?0u:1u));
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void camera404(bool guest,uint32_t mode)
{
    Env env; if(!env.ok) return; seed404(env,mode);
    constexpr uint32_t lists[]{0x60,0x84,0xac,0xd0,0xf4,0x118};
    for(uint32_t off:lists) put32(object404+off+0x1c,0x81);
    put32(object404+0x140,0x12345678);
    env.prepare();
    invoke<&C07024>(env,guest,kAddr_C07024,0.5f,gptr<void>(object404));
    for(uint32_t off:lists) GA2T_CHECK(get32(object404+off+0x1c)==(mode<=5?0x80u:0x81u));
    GA2T_CHECK(get32(object404+0x140)==0x12345678);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW404Dispatch()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        for(uint32_t mode:{0u,1u,2u,3u,4u,5u,0xffffffffu}) list404(guest,mode);
#if GA2_FAMILY_IS(A)
        for(uint32_t mode:{0u,1u,3u,4u,5u,6u,0xffffffffu}) camera404(guest,mode);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW404Dispatch);
}
GA2_END_DISC_NS
