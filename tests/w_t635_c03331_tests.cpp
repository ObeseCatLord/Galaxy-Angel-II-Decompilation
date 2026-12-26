#include "ga2gen.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <string>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test; using ::ga2::load; using ::ga2::store;
constexpr uint32_t kSelf=0x00960000u,kDb=0x00961000u,kManager=0x00962000u,kTables=0x00970000u,kSlots=0x00972000u,kTags=0x00972100u,kFree=0x00972200u;
constexpr uint32_t kEntry[5]={0x1d23f8u,0x1ea628u,0x1d3e98u,0x1f4618u,0x1eb208u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u},kMgrSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSection[5]={0x2e4ac0u,0x302190u,0x2e6760u,0x310908u,0x3035c0u},kKey[5]={0x2e4ad0u,0x3021a0u,0x2e6770u,0x310918u,0x3035d0u};
constexpr uint32_t kVtable[5]={0x2d5c50u,0x2f2468u,0x2d7798u,0x3006a8u,0x2f3528u};
std::string textAt(uint32_t p){std::string s;for(unsigned i=0;i<128;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s+=c;}return s;}
void seed(Env &e){clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare(); std::memset(mem(kTables),0,0x4000); put32(kTables+4,kSlots);put32(kTables+8,kSlots+0x10);put32(kTables+0x14,kTags);put32(kTables+0x18,kTags+0x10);put32(kTables+0x20,kFree);put32(kTables+0x24,kFree);put32(kTables+0x28,kFree+0x10);put32(kTables+0x2c,kFree+0x20);for(uint32_t i=0;i<4;i++)put32(kFree+4*i,i);put32(kData_Ptr_HandleTables_t105,kTables);put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
t44idx::setupLibc(); t44idx::buildTable({{textAt(kSection[GA2_DISC]),{{textAt(kKey[GA2_DISC]),""},{"#0","one.unsupported"},{"#1","two.unsupported"},{"#2","three.unsupported"}}}});put32(kDb+0x150,t44idx::kReader);put32(kDbSlot[GA2_DISC],kDb);put32(kMgrSlot[GA2_DISC],kManager);std::memset(mem(kSelf),0,0x800);}
void caseOne(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);(void)invoke<&Game_ConstructGuideWindow_C03331>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf),0x12345678u);GA2T_CHECK(load<uint32_t>(kSelf+8)==kVtable[GA2_DISC]);GA2T_CHECK(load<uint32_t>(kSelf+0x48)==0x12345678u);GA2T_CHECK(load<uint32_t>(kSelf+0x58)==0u&&load<uint32_t>(kSelf+0x5c)==0u);GA2T_CHECK(get(e.ctx,29)==kStack&&e.preserved());}
}}
namespace tests {int runW635C03331(){int b=::ga2test::counters().failures;caseOne(false);caseOne(true);return ::ga2test::counters().failures-b;} GA2T_REGISTER(runW635C03331);}
GA2_END_DISC_NS
