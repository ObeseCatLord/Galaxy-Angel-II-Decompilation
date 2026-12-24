#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t eye=0x900000, framework=0x910000, image=0x920000, fade=0x930000, post=0x940000;
void eye397(bool guest,uint32_t state,float time,float dt)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_DISC_IS(ZETTAI)
    put32(0x2d3be4,framework); put32(0x2b68f0,image); put32(0x2b68f4,fade); put32(0x2cdb80,post);
#elif GA2_DISC_IS(MUGEN_1)
    put32(0x2f01e4,framework); put32(0x2d2df0,image); put32(0x2d2df4,fade); put32(0x2ea1b0,post);
#elif GA2_DISC_IS(MUGEN_2)
    put32(0x2d56e4,framework); put32(0x2b83f0,image); put32(0x2b83f4,fade); put32(0x2cf6a0,post);
#elif GA2_DISC_IS(EIGOU_1)
    put32(0x2fe2e4,framework); put32(0x2e0e70,image); put32(0x2e0e74,fade); put32(0x2f82b0,post);
#else
    put32(0x2f12a4,framework); put32(0x2d3e70,image); put32(0x2d3e74,fade); put32(0x2eb260,post);
#endif
    put32(eye+0x5c,state); put32(eye+0x60,floatBitsOf(time)); put32(eye+0x58,0xffffffffu);
#if GA2_DISC_IS(ZETTAI)
    put32(image+0x7840,0x80000000u);
#elif GA2_DISC_IS(MUGEN_2)
    put32(image+0x8380,0x80000000u);
#elif GA2_DISC_IS(EIGOU_1)
    put32(image+0xd880,0x80000000u);
#else
    put32(image+0xab80,0x80000000u);
#endif
    put32(fade+4,1); put32(post+0x48,1);
    invoke<&AdvMode_CEyeCatch_vfn_2>(env,guest,kAddr_AdvMode_CEyeCatch_vfn_2,gptr<void>(eye),dt);
    if(state==1 && time+dt<2.f) {
        GA2T_CHECK(get32(eye+0x5c)==2); GA2T_CHECK(get32(eye+0x60)==0);
    } else if(state==1) {
        GA2T_CHECK(get32(eye+0x5c)==1); GA2T_CHECK(get32(eye+0x60)==floatBitsOf(time+dt));
    } else if(state==4) {
        GA2T_CHECK(get32(eye+0x5c)==0); GA2T_CHECK(get32(fade+4)==0);
        GA2T_CHECK(get32(fade+8)==0x80000000u); GA2T_CHECK(get32(fade+0xc)==0x3f000000u);
    } else {
        GA2T_CHECK(get32(eye+0x5c)==state); GA2T_CHECK(get32(eye+0x60)==floatBitsOf(time));
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW397EyeCatch()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) {
        eye397(guest,0,1.f,0.25f);
        eye397(guest,1,1.f,0.25f);
        eye397(guest,1,1.75f,0.25f);
        eye397(guest,2,1.f,0.25f);
        eye397(guest,3,1.f,0.25f);
        eye397(guest,4,1.f,0.25f);
        eye397(guest,5,1.f,0.25f);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW397EyeCatch);
}
GA2_END_DISC_NS
