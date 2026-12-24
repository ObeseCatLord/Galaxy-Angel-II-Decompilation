#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, target=0x910000, table=0x920000, sub=0x930000, result=0x940000;
#if !GA2_DISC_IS(EIGOU_1)
void friend403(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t subOff=GA2_FAMILY_IS(A)?0x624:0x684;
    put32(object+subOff,sub); vtableSlot(sub,table,0x60,-8,stubAddress(0));
    put32(result,0xabcdef01); stubs().results[0]={result};
    invoke<&CUnitFriend_vfn_2>(env,guest,kAddr_CUnitFriend_vfn_2,gptr<void>(object),0.25f);
    GA2T_CHECK(get32(result)==0);
    GA2T_CHECK(stubs().seen.size()==1 && stubs().seen[0].a0==sub-8);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if !GA2_FAMILY_IS(A)
void unit403(bool guest,uint32_t branch)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t tgt=0x360, alive=0x3ec, health=0x208, state=0x354, aux=0x720;
    put32(target+0x184,branch==3?0u:1u);
#else
    constexpr uint32_t tgt=0x340, alive=0x3bc, health=0x204, state=0x334, aux=0x648;
#endif
    if(branch==2) { put32(object+alive,1); put32(object+health,10);
#if GA2_DISC_IS(EIGOU_1)
        put32(object+0x184,1);
#endif
    }
    put32(object+tgt,branch==0?0u:branch==2?object:target);
    put32(target+alive,branch==4?0u:1u); put32(target+health,branch==5?0u:10u);
    put32(object+state,7); put32(object+state+8,8); put32(object+aux,9);
    put32(object+8,table); put16(table+0x28,static_cast<uint16_t>(-8)); put32(table+0x2c,stubAddress(0));
    invoke<&C02171>(env,guest,kAddr_C02171,gptr<void>(object),0.25f);
    if(branch==1) {
        GA2T_CHECK(stubs().seen.size()==1);
        if(stubs().seen.size()==1) {
            GA2T_CHECK(stubs().seen[0].a0==object-8);
            GA2T_CHECK(stubs().seen[0].f12==0x3e800000);
            GA2T_CHECK(stubs().seen[0].f20==0x3e800000);
        }
        GA2T_CHECK(get32(object+tgt)==target && get32(object+state)==7);
    } else {
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(get32(object+tgt)==object && get32(object+tgt+4)==object);
        GA2T_CHECK(get32(object+state)==0 && get32(object+state+8)==0 && get32(object+aux)==0);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW403Unit()
{
    const int before=::ga2test::counters().failures;
    for(bool guest : {false,true}) {
#if !GA2_DISC_IS(EIGOU_1)
        friend403(guest);
#endif
#if !GA2_FAMILY_IS(A)
        for(uint32_t branch : {0u,1u,2u,4u,5u}) unit403(guest,branch);
#if GA2_DISC_IS(EIGOU_1)
        unit403(guest,3);
#endif
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW403Unit);
}
GA2_END_DISC_NS
