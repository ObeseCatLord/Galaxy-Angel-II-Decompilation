#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x910000u, inner=0x920000u, block=0x930000u, table=0x940000u, owner=0x950000u;
void run(bool guest) {
    Env e; if(!e.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); std::memset(mem(self),0,0x20u); std::memset(mem(owner),0,0xe00u);
    put32(self,inner); put32(inner+8u,block); *mem(block+2u)=0xffu;
    put32(self+8u,table); put32(table+4u,0x12345678u); put32(0x2f7070u,owner);
    put32(owner+0xd80u,1u); put32(owner+0xc70u,0xfeedbeefu);
    const auto result=invoke<&C02933>(e,guest,kAddr_C02933,gptr<void>(self));
    GA2T_CHECK(static_cast<uint64_t>(result)==1u);
    GA2T_CHECK(get32(owner+0xc70u)==0xfeedbeefu);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==::t115test::kStack);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW533C02933() { const int before=::ga2test::counters().failures; for(bool guest:{false,true}) run(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW533C02933);
}
GA2_END_DISC_NS
#endif
