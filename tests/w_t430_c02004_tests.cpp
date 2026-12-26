#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t unit=0x900000, peer=0x910000;
constexpr uint32_t entries[]={0x176b70,0x181738,0x178610,0x185620,0x182258};
#if GA2_FAMILY_IS(A)
constexpr uint32_t link=0x2fc, valid=0x364, hp=0x1d0, threshold=0x1e4, flag=0x1f4;
constexpr uint32_t state=0x2f4, timer=0x2f8, action=0x5ec, first=0x33, point=0x180, randomPair=0x36c;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t link=0x360, valid=0x3ec, hp=0x208, threshold=0x224, flag=0x238;
constexpr uint32_t state=0x354, timer=0x35c, action=0x720, first=0x3d, point=0x190, randomPair=0x3f8;
#else
constexpr uint32_t link=0x340, valid=0x3bc, hp=0x204, threshold=0x218, flag=0x22c;
constexpr uint32_t state=0x334, timer=0x33c, action=0x648, first=0x33, point=0x190, randomPair=0x3c8;
#endif

enum class Scenario { Missing, Disabled, Dead, Special, Transfer, AboveLimit, Outside, Aim };
void crestCase430(bool guest, Scenario which)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(unit+link,which==Scenario::Missing ? 0 : peer);
    put32(peer+valid,which==Scenario::Disabled ? 0 : 1);
    put32(peer+0x184,1);
    put32(peer+hp,which==Scenario::Dead ? 0 : 3);
    put32(peer+0x168,10);
    put32(peer+0x16c,GA2_DISC_IS(EIGOU_1) ? 0x14 : 10);
    put32(peer+point,floatBitsOf(3.f));
    put32(peer+point+4,floatBitsOf(4.f));
    put32(unit+0x168,which==Scenario::Outside ? first-1 : first+4);
    put32(unit+threshold,4);
    put32(unit+threshold+4,which==Scenario::AboveLimit ? 5 : (which==Scenario::Aim || which==Scenario::Outside) ? 4 : 3);
    if (which==Scenario::Transfer) put32(unit+0x168,first+1);
    put32(unit+state,91); put32(unit+timer,92); put32(unit+action,93);
    put32(unit+flag,which==Scenario::Special || which==Scenario::Disabled);
    put32(peer+randomPair,floatBitsOf(1.f));
    put32(peer+randomPair+4,floatBitsOf(2.f));
    put32(kData_RngState_7fd890,5);
    put32(kData_RngState_7fd890+28,6);
    invoke<&CUnitOldCrest_vfn_12>(env,guest,entries[GA2_DISC],gptr<void>(unit),0.25f);
    const bool reset=which==Scenario::Missing || which==Scenario::Disabled ||
                     (which==Scenario::Dead && GA2_DISC_IS(EIGOU_1));
    const bool special=which==Scenario::Special || (which==Scenario::AboveLimit && GA2_FAMILY_IS(A)) || (which==Scenario::Dead && !GA2_DISC_IS(EIGOU_1));
    const bool transfer=which==Scenario::Transfer;
    GA2T_CHECK(get32(unit+link)==(reset ? unit : peer));
    GA2T_CHECK(get32(unit+state)==(reset || special ? 0u : transfer ? 2u : 91u));
    GA2T_CHECK(get32(unit+timer)==(reset || special || transfer ? 0u : 92u));
    GA2T_CHECK(get32(unit+action)==(reset ? 0u : 93u));
    const bool randomize=which==Scenario::Special || which==Scenario::Disabled;
    GA2T_CHECK(get32(kData_RngState_7fd890)==(randomize ? 6u : 5u));
    if (randomize) {
        GA2T_CHECK(get32(unit+randomPair)==0x358637bdu);
        GA2T_CHECK(get32(peer+randomPair)==floatBitsOf(1.f));
        GA2T_CHECK(get32(peer+randomPair+4)==floatBitsOf(2.f));
    }
    GA2T_CHECK(env.preserved());
}
}
int runW430C02004()
{
    const int before=::ga2test::counters().failures;
    for (bool guest : {false,true})
        for (Scenario c : {Scenario::Missing,Scenario::Disabled,Scenario::Dead,Scenario::Special,
                           Scenario::Transfer,Scenario::AboveLimit,Scenario::Outside,Scenario::Aim})
            crestCase430(guest,c);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW430C02004);
}
GA2_END_DISC_NS
