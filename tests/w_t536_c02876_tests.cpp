#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t command=0x900000u, inner=0x901000u, bytes=0x902000u;
constexpr uint32_t framework=0x910000u, element=0x920000u, child=0x930000u, vt=0x940000u, table=0x950000u;
constexpr uint32_t slots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
void setup(Env &e,int8_t value,bool noElement=false) {
    clearArena(); e.prepare(); stubs().reset();
    put32(slots[GA2_DISC],framework); put32(framework+0x24,noElement?0u:element);
    put32(element,child); put32(element+0x40,0); put32(element+0x48,table); put32(element+0x4c,1);
    put32(table+4u*static_cast<uint32_t>(value),0x12345678u);
    put32(child,vt); vtableSlot(child,vt,0x48u,0,stubAddress(0));
    put32(command,inner); put32(inner+8,bytes); *mem(bytes+2)=static_cast<uint8_t>(value);
}
void one(bool guest,int8_t value,bool noElement=false) {
    Env e; if(!e.ok)return; setup(e,value,noElement);
    const uint32_t oldSp=static_cast<uint32_t>(get(e.ctx,29u));
    const uint64_t r=invoke<&C02876>(e,guest,kAddr_C02876,gptr<void>(command));
    GA2T_CHECK(r==0u);
    const bool expected=!noElement && (GA2_DISC_IS(ZETTAI)||GA2_DISC_IS(MUGEN_2)||value<39);
    GA2T_CHECK(stubs().seen.size()==(expected?1u:0u));
    if(expected && stubs().seen.size()==1u) {
        GA2T_CHECK(stubs().seen[0].a0==child && stubs().seen[0].a1==0x12345678u);
        GA2T_CHECK(stubs().seen[0].sp==oldSp-0x20u-0x30u-kCalloutGap);
        const uint64_t saved[]{element,slots[GA2_DISC],command,pattern(19u)};
        for(unsigned r=0;r<4u;++r) GA2T_CHECK(stubs().seen[0].frame[r]==saved[r]);
        GA2T_CHECK(stubs().seen[0].frame[4]==kAddr_C02876+(GA2_FAMILY_IS(A)?0x74u:0x80u));
    }
    GA2T_CHECK(get(e.ctx,29u)==oldSp && e.preserved());
}
}
int runW536C02876(){ const int before=::ga2test::counters().failures; for(bool guest:{false,true}) { one(guest,38); one(guest,39); one(guest,1,true); } return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW536C02876);
}
GA2_END_DISC_NS
