// Synthetic scene slot and target steering cases.
#include "ga2gen.h"
#include "game/w_t376_budget.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, other=0x910000u, scene=0x920000u;
constexpr uint32_t slots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};

void prepare376(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(slots[GA2_DISC],scene);
}
void repairBudgetCases376()
{
    // A deficit of 6 at rate 2 costs 12 ticks. Cover partial, exact and surplus budgets.
    const auto partial=t376::applyRepairBudget(5,10,4,2.f);
    GA2T_CHECK(partial.remaining==0 && partial.left==6);
    const auto exact=t376::applyRepairBudget(12,10,4,2.f);
    GA2T_CHECK(exact.remaining==0 && exact.left==10);
    const auto surplus=t376::applyRepairBudget(15,10,4,2.f);
    GA2T_CHECK(surplus.remaining==3 && surplus.left==10);
    const auto negative=t376::applyRepairBudget(-2,10,4,2.f);
    GA2T_CHECK(negative.remaining==0 && negative.left==3);
}
void slotCases376(bool guest)
{
    Env env; if(!env.ok) return;
    prepare376(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t index=0x620;
    auto run=[&] { invoke<&C06849>(env,guest,kAddr_C06849,gptr<void>(self)); };
#else
    constexpr uint32_t index=GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    auto run=[&] { invoke<&C01945>(env,guest,kAddr_C01945,gptr<void>(self)); };
#endif
    // A negative index must not access the scene pointer.
    put32(slots[GA2_DISC],0);
    put32(self+index,0xffffffffu); run();
    put32(self+index,0x80000000u); run();
    // A nonnegative index reaches the scene routine, whose gate is closed.
    put32(slots[GA2_DISC],scene);
    put32(self+index,0); run();
    put32(self+index,7); run();
    GA2T_CHECK(get32(self+index)==7);
    GA2T_CHECK(!guest || env.preserved());
}
void targetCases376(bool guest)
{
    Env env; if(!env.ok) return;
    prepare376(env);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t target=0x2fc,state=0x2f8,status=0x2f4,pending=0x1f4;
    constexpr uint32_t active=0x364,left=0x1d0,radius=0x554;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t target=0x360,state=0x35c,status=0x354,pending=0x238;
    constexpr uint32_t active=0x3ec,left=0x208,radius=0x60c;
#else
    constexpr uint32_t target=0x340,state=0x33c,status=0x334,pending=0x22c;
    constexpr uint32_t active=0x3bc,left=0x204,radius=0x564;
#endif
    auto run=[&] { invoke<&C01961>(env,guest,kAddr_C01961,gptr<void>(self),0.25f); };
    put32(self+state,3); put32(self+status,9);
    run();
    GA2T_CHECK(get32(self+target)==self && get32(self+state)==0 && get32(self+status)==0);
    // An inactive target also resets the claim.
    put32(self+target,other); put32(other+active,0); put32(self+state,3);
    run();
    GA2T_CHECK(get32(self+target)==self && get32(self+state)==0);
    // A negative remaining time must be rejected as a signed word.
    put32(self+target,other); put32(self+state,3);
    put32(other+active,1); put32(other+left,0x80000000u);
#if GA2_DISC_IS(EIGOU_1)
    put32(other+0x184,1);
#endif
    run();
    GA2T_CHECK(get32(self+target)==self && get32(self+state)==0);
#if GA2_DISC_IS(EIGOU_1)
    // Eigou-1 has an additional target validity gate.
    put32(self+target,other); put32(self+state,3);
    put32(other+left,1); put32(other+0x184,0);
    run();
    GA2T_CHECK(get32(self+target)==self && get32(self+state)==0);
#endif
    // With no eligible records in the scene table, the repair picker rejects
    // the claim and clears the auxiliary flags before returning.
    constexpr uint32_t flags=GA2_FAMILY_IS(A)?0x5ecu:(GA2_DISC_IS(EIGOU_1)?0x720u:0x648u);
    put32(self+target,other); put32(self+state,0); put32(self+flags,0x55);
    put32(other+active,1); put32(other+left,1);
#if GA2_DISC_IS(EIGOU_1)
    put32(other+0x184,1);
#endif
    run();
    GA2T_CHECK(get32(self+target)==self && get32(self+flags)==0);
    // Outside the radius, steer toward the live target without spending repair ticks.
    put32(self+target,other); put32(self+state,3);
    put32(other+active,1); put32(other+left,1);
#if GA2_DISC_IS(EIGOU_1)
    put32(other+0x184,1);
#endif
    put32(scene+radius,floatBitsOf(2.f));
    constexpr uint32_t position=GA2_FAMILY_IS(A)?0x180u:0x190u;
    put32(self+position,floatBitsOf(8.f));
    put32(other+position,0);
    put32(self+pending,0);
    run();
    GA2T_CHECK(get32(self+target)==other && get32(self+state)==3);
    GA2T_CHECK(get32(other+left)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void boundaryCases376(bool guest)
{
    Env env; if(!env.ok) return;
    prepare376(env);
    constexpr uint32_t index=GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    constexpr uint32_t status=GA2_DISC_IS(EIGOU_1)?0x354:0x334;
    constexpr uint32_t state=GA2_DISC_IS(EIGOU_1)?0x35c:0x33c;
    constexpr uint32_t pending=GA2_DISC_IS(EIGOU_1)?0x238:0x22c;
    constexpr uint32_t target=GA2_DISC_IS(EIGOU_1)?0x370:0x350;
    // The point and segment start coincide; the distance is zero.
    put32(self+0x190,floatBitsOf(1000.f));
    put32(self+index,0xffffffffu);
    put32(self+status,7); put32(self+state,8); put32(self+pending,0);
    put32(self+target,0); put32(self+target+0x10,0);
    invoke<&C02170>(env,guest,kAddr_C02170,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+status)==0 && get32(self+state)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW376Scene()
{
    const int before=::ga2test::counters().failures;
    repairBudgetCases376();
    for(bool guest:{false,true}) {
        slotCases376(guest); targetCases376(guest);
#if !GA2_FAMILY_IS(A)
        boundaryCases376(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW376Scene);
}
GA2_END_DISC_NS
