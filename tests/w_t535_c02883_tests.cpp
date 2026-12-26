#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x910000u, scene=0x920000u, child=0x930000u, stream=0x940000u, table=0x950000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t gate=0x8b4cu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t gate=0x9d9cu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t gate=0x8b54u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t gate=0xaeb0u;
#else
constexpr uint32_t gate=0x9da0u;
#endif
void run(bool guest) {
    Env e; if(!e.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); std::memset(mem(scene),0,0x40u); std::memset(mem(child),0,gate+4u);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,child);
    put32(self,stream); put32(stream+4u,0x10000u); put32(stream+8u,table); put32(stream+0x10u,0xdeadbeefu); put32(table+4u,0x34u);
    put32(child+gate,7u);
    auto result=invoke<&C02883>(e,guest,kAddr_C02883,gptr<uint32_t>(self));
    GA2T_CHECK(static_cast<uint64_t>(result)==0u);
    GA2T_CHECK(get32(stream+8u)==table && get32(stream+0x10u)==0xdeadbeefu);
    put32(child+gate,0u);
    result=invoke<&C02883>(e,guest,kAddr_C02883,gptr<uint32_t>(self));
    GA2T_CHECK(static_cast<uint64_t>(result)==0u);
    GA2T_CHECK(get32(stream+8u)==0x10034u && get32(stream+0x10u)==0u);
    GA2T_CHECK(::t115test::get(e.ctx,29u)==::t115test::kStack);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW535C02883() { const int before=::ga2test::counters().failures; for(bool guest:{false,true}) run(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW535C02883);
}
GA2_END_DISC_NS
