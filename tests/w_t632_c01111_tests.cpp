#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u,kManager=0x00970000u,kEntry=0x00143058u;
void setup(Env &e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();t44idx::setupLibc();
    t44idx::putText(0x308540,"FILES"); t44idx::putText(0x3083b8,"BASE"); t44idx::putText(0x3083c8,"NAME");
    const std::string section="FILES",baseKey="BASE",nameKey="NAME";
    put32(0x18u,0u);
    constexpr uint32_t texture=0xa60000;
    put32(kData_NodeList_7fb700,texture+0x1c); put32(texture+0x1c,kData_NodeList_7fb700);
    t44idx::putText(texture+0x34,"tile"); put32(texture+0x18,4);
 std::vector<t44idx::Entry> entries{{baseKey,"synthetic/"},{nameKey,"missing.bad"}};
 for(int i=0;i<8;++i)entries.push_back({"#"+std::to_string(i),"tile"});
 for(int i=0;i<8;++i)entries.push_back({"#"+std::to_string(i+8),i==3?"":"tile"});
 t44idx::buildTable({{section,std::move(entries)}});
 std::memset(mem(kSelf),0,0xa0u);put32(kSelf+4u,kManager);put32(kManager,kManager);put32(kManager+4u,kManager);
 put32(0x002e0c08u,1u);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e);
 invoke<&C01111>(e,guest,kEntry,gptr<void>(kSelf),gptr<::ga2::types::CIdxRead>(t44idx::kReader));
 GA2T_CHECK(get32(kSelf+0x14u)==0u&&get32(kSelf+0x38u)==0u);
 for(uint32_t i=0;i<8u;++i){GA2T_CHECK(get32(kSelf+0x18u+4u*i)==0u);GA2T_CHECK(get32(kSelf+0x3cu+8u*i)==0u);GA2T_CHECK(get32(kSelf+0x40u+8u*i)==0xa60000u);GA2T_CHECK(get32(kSelf+0x7cu+4u*i)==(i==3?0u:0xa60000u));}
 GA2T_CHECK(get32(kSelf+0x9cu)==0u&&get32(0x18u)==8u&&get32(0xa60018)==19u);
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);
 for(unsigned i=0;i<7u;++i)GA2T_CHECK(get64(kStack-0x40u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(kStack-8u)==kReturn&&e.preserved());
}
}
int runW632C01111(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW632C01111);
}
#endif
GA2_END_DISC_NS
