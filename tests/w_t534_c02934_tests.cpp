#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x910000u, scene=0x920000u, child=0x930000u, stream=0x940000u, table=0x950000u;
void run(bool guest) {
    Env e; if(!e.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); std::memset(mem(scene),0,0x40u); std::memset(mem(child),0,0xaf00u);
    put32(0x2fe2e8u,scene); put32(scene+0x1cu,child);
    put32(self,stream); put32(stream+4u,0x10000u); put32(stream+8u,table); put32(stream+0x10u,0xabcdef01u); put32(table+4u,0x28u);
    put32(child+0xaea0u,0u);
    auto result=invoke<&C02934>(e,guest,kAddr_C02934,gptr<uint32_t>(self));
    GA2T_CHECK(static_cast<uint64_t>(result)==0u);
    GA2T_CHECK(get32(stream+8u)==table && get32(stream+0x10u)==0xabcdef01u);
    put32(child+0xaea0u,1u);
    result=invoke<&C02934>(e,guest,kAddr_C02934,gptr<uint32_t>(self));
    GA2T_CHECK(static_cast<uint64_t>(result)==0u);
    GA2T_CHECK(get32(stream+8u)==0x10028u && get32(stream+0x10u)==0u);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==::t115test::kStack);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW534C02934() { const int before=::ga2test::counters().failures; for(bool guest:{false,true}) run(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW534C02934);
}
GA2_END_DISC_NS
#endif
