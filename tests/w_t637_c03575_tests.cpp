#include "ga2gen.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <string>
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test; using ::ga2::load;
constexpr uint32_t kSelf=0x00960000u,kDb=0x00961000u,kManager=0x00962000u,kTables=0x00970000u,kSlots=0x00972000u,kTags=0x00972100u,kFree=0x00972200u;
constexpr uint32_t kEntry[5]={0x1ddbd8u,0x1f60b0u,0x1df680u,0x200500u,0x1f6c90u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u},kMgrSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSection[5]={0x2e5098u,0x302760u,0x2e6d38u,0x310ed8u,0x303b90u};
constexpr uint32_t kVtable[5]={0x2d5f98u,0x2f27b0u,0x2d7ae0u,0x3009f0u,0x2f3870u};
constexpr uint32_t kGlobal[5]={0x2cda28u,0x2ea058u,0x2cf548u,0x2f8158u,0x2eb108u};
std::string textAt(uint32_t p){std::string s;for(unsigned i=0;i<128;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s+=c;}return s;}
void seed(Env &e){clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare();std::memset(mem(kTables),0,0x4000);put32(kTables+4,kSlots);put32(kTables+8,kSlots+0x10);put32(kTables+0x14,kTags);put32(kTables+0x18,kTags+0x10);put32(kTables+0x20,kFree);put32(kTables+0x24,kFree);put32(kTables+0x28,kFree+0x10);put32(kTables+0x2c,kFree+0x20);for(uint32_t i=0;i<4;i++)put32(kFree+4*i,i);put32(kData_Ptr_HandleTables_t105,kTables);put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);t44idx::setupLibc();t44idx::buildTable({{textAt(kSection[GA2_DISC]),{{textAt(kSection[GA2_DISC]+0x10u),""},{"#0","asset.unsupported"}}}});put32(kDb+0x150,t44idx::kReader);put32(kDbSlot[GA2_DISC],kDb);put32(kMgrSlot[GA2_DISC],kManager);std::memset(mem(kSelf),0,0x800);}
void caseOne(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);
    // Only the Zettai and Mugen 2 constructors clear this word.
    put32(kSelf+0x60u,0x12345660u);
    (void)invoke<&Game_ConstructFaceWindow_C03575>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf),0x12345678u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x60u)==(GA2_FAMILY_IS(A)?0u:0x12345660u));
    GA2T_CHECK(load<uint32_t>(kSelf+8)==kVtable[GA2_DISC]);GA2T_CHECK(load<uint32_t>(kSelf+0x48)==0x12345678u);GA2T_CHECK(load<uint32_t>(kSelf+0x4c)==0u&&load<uint32_t>(kSelf+0x50)==0u);if(GA2_DISC_IS(MUGEN_1)||GA2_DISC_IS(EIGOU_1)||GA2_DISC_IS(EIGOU_2)) GA2T_CHECK(load<uint32_t>(kSelf+0x54)==0xffffffffu&&load<uint32_t>(kSelf+0x58)==0u);else GA2T_CHECK(load<uint32_t>(kSelf+0x54)==0u&&load<uint32_t>(kSelf+0x58)==0xffffffffu);GA2T_CHECK(load<uint32_t>(kSelf+0x5c)==0u);GA2T_CHECK(load<uint32_t>(kGlobal[GA2_DISC])==0u);GA2T_CHECK(get(e.ctx,29)==kStack&&e.preserved());}
}}
namespace tests {int runW637C03575(){int b=::ga2test::counters().failures;caseOne(false);caseOne(true);return ::ga2test::counters().failures-b;}GA2T_REGISTER(runW637C03575);}
GA2_END_DISC_NS
