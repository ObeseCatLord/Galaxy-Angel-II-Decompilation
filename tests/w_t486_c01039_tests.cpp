#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00900000u, kOther=0x00910000u;
constexpr uint32_t kEntry[]{0u,0x0013f158u,0u,0x0013ed68u,0x0013ff88u};
constexpr uint32_t kFirstOff[]{0u,0x1f4u,0u,0x254u,0x1f4u};
constexpr uint32_t kSecondOff[]{0u,0x1f8u,0u,0x258u,0x1f8u};

void seed(Env &env,uint32_t active,uint32_t first,int32_t second,uint32_t state)
{
    clearArena();
    env.prepare();
    std::memset(mem(kSelf),0,0x80u);
    std::memset(mem(kOther),0,0x300u);
    put32(kSelf+0x08u,active);
    put32(kSelf+0x0cu,state);
    put32(kOther+kFirstOff[GA2_DISC],first);
    put32(kOther+kSecondOff[GA2_DISC],static_cast<uint32_t>(second));
}

void caseRun(bool guest,uint32_t active,uint32_t first,int32_t second,int64_t mode,
             uint32_t expectedActive,uint32_t expectedState)
{
    Env env;
    if(!env.ok) return;
    seed(env,active,first,second,0xa1b2c3d4u);
    const uint64_t entrySp=::t115test::get(env.ctx,29u);
    const uint64_t s0=pattern(16u),s1=pattern(17u),s2=pattern(18u),s3=pattern(19u),ra=kReturn;
    (void)invoke<&CConfigWin3_vfn_8>(env,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<void>(kOther),mode);
    GA2T_CHECK(get32(kSelf+0x08u)==expectedActive);
    GA2T_CHECK(get32(kSelf+0x0cu)==expectedState);
    GA2T_CHECK(::t115test::get(env.ctx,29u)==entrySp);
    GA2T_CHECK(get64(entrySp-0x30u)==s0);
    GA2T_CHECK(get64(entrySp-0x28u)==s1);
    GA2T_CHECK(get64(entrySp-0x20u)==s2);
    GA2T_CHECK(get64(entrySp-0x18u)==s3);
    GA2T_CHECK(get64(entrySp-0x10u)==ra);
    GA2T_CHECK(env.preserved());
}

void cases(bool guest)
{
    // The inactive guard precedes both getters.
    caseRun(guest,0u,0x1fu,0,0,0u,0xa1b2c3d4u);
    // Mode 1 closes the window; other nonzero mode leaves it unchanged.
    caseRun(guest,1u,0x1fu,0,1,0u,0xa1b2c3d4u);
    caseRun(guest,1u,0x1fu,0,2,1u,0xa1b2c3d4u);
    // Mode zero with a nonzero second word clears active.
    caseRun(guest,1u,0x1fu,7,0,0u,0xa1b2c3d4u);
    // Choice 30 sets state 2, then the common delay-path store clears active.
    caseRun(guest,1u,0x1eu,0,0,0u,2u);
    // Other choices clear active without changing the state word.
    caseRun(guest,1u,0x12345678u,0,0,0u,0xa1b2c3d4u);
}
}

int runW486C01039()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) cases(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW486C01039);
}
#endif
GA2_END_DISC_NS
