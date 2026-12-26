#include "ga2/data_addr_wave_t175.h"
#include "ga2gen.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t181_support.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
constexpr uint32_t kEntry[5]={0x203630u,0x21cd60u,0x2050d8u,0x229a18u,0x21ddd0u};
constexpr uint32_t kSelf=0x00950700u,kDb=0x00950400u,kManager=0x00950600u,kPool=0x00700000u,kSlots=0x00702000u,kTags=0x00702100u,kFree=0x00702200u;
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kManagerSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSectionA[5]={0x2e6498u,0x303c28u,0x2e8138u,0x312488u,0x3050b8u};
constexpr uint32_t kBaseKey[5]={0x2e64b0u,0x303c40u,0x2e8150u,0x3124a0u,0x3050d0u};
constexpr uint32_t kSectionB[5]={0x2e64b8u,0x303c48u,0x2e8158u,0x3124a8u,0x3050d8u};
constexpr uint32_t kV8[5]={0x2d6578u,0x2f2d90u,0x2d80c0u,0x300fd0u,0x2f3e50u};
constexpr uint32_t kV24[5]={0x2d65b8u,0x2f2dd0u,0x2d8100u,0x301010u,0x2f3e90u};
constexpr uint32_t kV2c[5]={0x2d65a0u,0x2f2db8u,0x2d80e8u,0x300ff8u,0x2f3e78u};
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<100u;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s.push_back(c);}return s;}
void seedHandles(){std::memset(mem(kPool),0,0x4000u);store<uint32_t>(kPool+4u,kSlots);store<uint32_t>(kPool+8u,kSlots+0x10u);store<uint32_t>(kPool+0x14u,kTags);store<uint32_t>(kPool+0x18u,kTags+0x10u);store<uint32_t>(kPool+0x20u,kFree);store<uint32_t>(kPool+0x24u,kFree);store<uint32_t>(kPool+0x28u,kFree+0x10u);store<uint32_t>(kPool+0x2cu,kFree+0x20u);for(uint32_t i=0;i<4u;i++)store<uint32_t>(kFree+i*4u,i);store<uint32_t>(kData_Ptr_HandleTables_t105,kPool);store<uint32_t>(kData_Word_NoSlotHandle_t175,0x0badc0deu);}
void check(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
 e.prepare();seedHandles();t44idx::setupLibc();t181test::seedDefaultHeap();
 // Axl_FindNodeByName walks a circular list; the empty cache is represented by the head linking to itself.
 put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
 put32(kData_NodeList_7fb700+4u,kData_NodeList_7fb700);
 // The indexed CIdxRead below is the populated thumbnail table. Keep named-file entries empty so the deliberately
 // unsupported synthetic paths remain misses and the existing zero-resource assertions stay meaningful.
 std::memset(mem(kData_NamedTables),0,8u*0x28u);
 const std::string secA=textAt(kSectionA[GA2_DISC]),secB=textAt(kSectionB[GA2_DISC]);
 const std::string base=textAt(kBaseKey[GA2_DISC]);
 std::vector<t44idx::Entry> aEntries{{base,"assets/"}};
 for(uint32_t i=0;i<10u;i++)aEntries.push_back({"#"+std::to_string(i),"missing_"+std::to_string(i)+".unsupported"});
 std::vector<t44idx::Entry> bEntries;
 bEntries.push_back({"#0","thumb_a.unsupported"});bEntries.push_back({"#1","thumb_b.unsupported"});
 t44idx::buildTable({{secA,aEntries},{secB,bEntries}});
 std::memset(mem(kSelf),0xcc,0x200u);std::memset(mem(kDb),0,0x200u);store<uint32_t>(kDb+0x150u,t44idx::kReader);store<uint32_t>(kDbSlot[GA2_DISC],kDb);store<uint32_t>(kManagerSlot[GA2_DISC],kManager);
 constexpr uint32_t value=kManager;const uint32_t sp=get(e.ctx,29u);
 (void)invoke<&C04155>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),value);
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
 GA2T_CHECK(load<uint32_t>(kSelf+8u)==kV8[GA2_DISC]&&load<uint32_t>(kSelf+0x24u)==kV24[GA2_DISC]&&load<uint32_t>(kSelf+0x2cu)==kV2c[GA2_DISC]);
 GA2T_CHECK(load<uint32_t>(kSelf+0x34u)==0x12u&&load<uint32_t>(kSelf+0x48u)==value&&load<uint32_t>(kSelf+0x30u)!=0u);
 for(uint32_t i=0;i<10u;i++)GA2T_CHECK(load<uint32_t>(kSelf+0x8cu+4u*i)==0u);
 GA2T_CHECK(load<uint32_t>(kSelf+0x4cu)==0u&&load<uint32_t>(kSelf+0x50u)==0u&&load<uint32_t>(kSelf+0xccu)==0x3f000000u);
 GA2T_CHECK(load<uint32_t>(kSelf+0xb8u)==1u&&load<uint32_t>(kSelf+0xb4u)==4u&&load<uint32_t>(kSelf+0xbcu)==0u);
}
}}
namespace tests {int runW676C04155(){const int before=::ga2test::counters().failures;check(false);check(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW676C04155);}
GA2_END_DISC_NS
