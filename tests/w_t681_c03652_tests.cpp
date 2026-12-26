#include "ga2/data_addr_n6_b.h"
#include "w_t44_idx_env.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests{namespace{using namespace t115test;using ::ga2::load;constexpr uint32_t kEntry[5]={0x1e3d20u,0x1fc2e8u,0x1e57c8u,0x206b20u,0x1fcec8u};constexpr uint32_t self=0x00960000u;void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();e.prepare();std::memset(mem(self),0,0x200u);constexpr uint32_t event=0x00970000u, node=0x00980000u,db=0x009b0000u;
 constexpr uint32_t slot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
 t44idx::setupLibc();t44idx::buildTable({{"unused",{{"#0","0"}}}});
 put32(slot[GA2_DISC],db);put32(db+0x150u,t44idx::kReader);
 put32(event,event);put32(event+4u,event);put32(kData_FixedPool_2b6690+12u,2u);put32(kData_FixedPool_2b6690+16u,node);put32(node,node+0x200u);
 invoke<&Game_ConstructEventLogTask_C03652>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(self),event);GA2T_CHECK(load<uint32_t>(self+0x50u)==event);GA2T_CHECK(load<uint32_t>(self+0x48u)==0u);GA2T_CHECK(load<uint32_t>(self+0x4cu)==0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
for(uint32_t off=0x54u;off<=0xecu;off+=4u){
 const uint32_t expected=off==0x54u?node:(off==0xe0u||off==0xe4u)?0x3e800000u:0u;
 GA2T_CHECK(load<uint32_t>(self+off)==expected);
 }
#endif
GA2T_CHECK(e.preserved());}}}
namespace tests{int runW681C03652(){int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}GA2T_REGISTER(runW681C03652);}
GA2_END_DISC_NS
