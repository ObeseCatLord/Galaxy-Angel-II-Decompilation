// Title transition callback and inactive scene checks.
#include "ga2gen.h"
#include "w_t115_support.h"
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void title398(bool guest)
{
    constexpr uint32_t self=0x900000,list=0x910000,manager=0x920000,object=0x930000,table=0x940000;
    constexpr uint32_t managerSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t tables[]{0,0x2f9b20,0x2dee90,0x307da0,0x2fae50};
    constexpr uint32_t stateOff=GA2_DISC_IS(EIGOU_1)?0x88u:GA2_FAMILY_IS(A)?0x68u:0xa0u;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(self+0xc,list); put32(list,list);
    put32(managerSlots[GA2_DISC],manager); put32(manager,object); put32(object+0x34,table);
    put16(table+0x10,12); put32(table+0x14,stubAddress(0));
    auto run=[&] { env.prepare(); invoke<&CScene_Title_vfn_2>(env,guest,kAddr_CScene_Title_vfn_2,gptr<void>(self),0.25f); };
    run(); GA2T_CHECK(stubs().seen.empty());
#if GA2_DISC_IS(EIGOU_1)
    // These states call C01023 and C01024, both immediate-return entries.
    put32(self+8,1); put32(self+0x8c,0x12345678);
    for(uint32_t state:{2u,3u}) {
        put32(self+stateOff,state); run();
        GA2T_CHECK(get32(self+stateOff)==state && get32(self+0x8c)==0x12345678);
        GA2T_CHECK(stubs().seen.empty() && (!guest || env.preserved()));
    }
#endif
    put32(self+8,1); put32(self+stateOff,GA2_DISC_IS(MUGEN_2)?7:6);
    if(GA2_DISC_IS(ZETTAI)) put32(self+0x58,0);
    else {
        put32(self+(GA2_DISC_IS(MUGEN_2)?0x48:GA2_DISC_IS(EIGOU_1)?0x68:0x80),0);
        put32(self+(GA2_DISC_IS(MUGEN_2)?0x5c:GA2_DISC_IS(EIGOU_1)?0x7c:0x94),0);
        put32(tables[GA2_DISC],0);
    }
    run(); GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].a0==object+12 && stubs().seen[0].a1==2 && stubs().seen[0].a2==(GA2_DISC_IS(EIGOU_2)?2u:1u));
    GA2T_CHECK(get32(self+8)==1 && (!guest || env.preserved()));
}
}
int runW398Title()
{
    const int before=::ga2test::counters().failures;
    title398(false); title398(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW398Title);
}
GA2_END_DISC_NS
