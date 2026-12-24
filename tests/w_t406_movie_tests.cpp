#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t bgmSlots[]={0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
constexpr uint32_t bgmTail[]={0x7840,0xab80,0x8380,0xd880,0xab80};
constexpr uint32_t resourceSlots[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t listSlots[]={0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
constexpr uint32_t movieSlots[]={0x2d3d84,0x2f0384,0x2d5884,0x2fe484,0x2f1444};
constexpr uint32_t statusSlots[]={0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
void movie406(bool guest)
{
    Env env; if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t owner=0x900000,args=0x910000,bgm=0x920000,lists=0x930000;
    constexpr uint32_t first=0x940000,second=0x950000,db=0x960000,movie=0x970000,control=0x980000,status=0x990000;
    put32(bgmSlots[GA2_DISC],bgm); put32(listSlots[GA2_DISC],lists);
    put32(lists,first); put32(lists+4,second); put32(first+0x78,first+0x78); put32(second+0x78,second+0x78);
    put32(resourceSlots[GA2_DISC],db); put32(movieSlots[GA2_DISC],movie);
    put32(movie+4,control); put32(statusSlots[GA2_DISC],status);
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(owner+4,8);
    auto result=invoke<&C03776>(env,guest,kAddr_C03776,gptr<void>(owner),uint64_t(0),uint64_t(1),int64_t(0x100000001ll),gptr<uint32_t>(args));
    GA2T_CHECK(result==4 && get32(owner+4)==8);
    result=invoke<&C03776>(env,guest,kAddr_C03776,gptr<void>(owner),uint64_t(0),uint64_t(1),int64_t(1),gptr<uint32_t>(args));
    GA2T_CHECK(result==1 && get32(owner+4)==8);
    put32(bgm+bgmTail[GA2_DISC],0xffffffffu);
    result=invoke<&C03776>(env,guest,kAddr_C03776,gptr<void>(owner),uint64_t(0),uint64_t(1),int64_t(1),gptr<uint32_t>(args));
    GA2T_CHECK(result==4 && get32(owner+4)==0);
    put32(control+0x30,2); put32(status+0x50,9); put32(status+0x48,0);
    result=invoke<&C03776>(env,guest,kAddr_C03776,gptr<void>(owner),uint64_t(0),uint64_t(1),int64_t(1),gptr<uint32_t>(args));
    GA2T_CHECK(result==0 && get32(status+0x50)==0 && (get32(status+0x48)&0x100u));
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW406Movie()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) movie406(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW406Movie);
}
GA2_END_DISC_NS
