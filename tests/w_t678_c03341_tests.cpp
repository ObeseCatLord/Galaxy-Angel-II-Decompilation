#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
constexpr uint32_t kEntry[5]={0x1d2c10u,0x1eae40u,0x1d46b0u,0x1f4e30u,0x1eba20u};
constexpr uint32_t kSelf=0x00960000u,kDb=0x00961000u,kManager=0x00962000u,kArray0=0x00980000u,kArray1=0x00982000u;
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4af8u,0x3021c8u,0x2e6798u,0x310940u,0x3035f8u};
constexpr uint32_t kKey[5]={0x2e4b10u,0x3021e0u,0x2e67b0u,0x310958u,0x303610u};
constexpr uint32_t kPaths[5]={100u,128u,100u,128u,128u};
constexpr uint32_t kManagerSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kV8[5]={0x2d5ca8u,0x2f24c0u,0x2d77f0u,0x300700u,0x2f3580u};
constexpr uint32_t kV24[5]={0x2d5ce8u,0x2f2500u,0x2d7830u,0x300740u,0x2f35c0u};
constexpr uint32_t kV2c[5]={0x2d5cd0u,0x2f24e8u,0x2d7818u,0x300728u,0x2f35a8u};
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<100u;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s.push_back(c);}return s;}
void check(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
 e.prepare();
 constexpr uint32_t kPool=0xb00000u,kSlots=0xb02000u,kTags=0xb02100u,kFree=0xb02200u;
            std::memset(mem(kPool), 0, 0x4000u);
            put32(kPool + 4u, kSlots);
            put32(kPool + 8u, kSlots + 0x10u);
            put32(kPool + 0x14u, kTags);
            put32(kPool + 0x18u, kTags + 0x10u);
            put32(kPool + 0x20u, kFree);
            put32(kPool + 0x24u, kFree);
            put32(kPool + 0x28u, kFree + 0x10u);
            put32(kPool + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
 t44idx::setupLibc();
 std::memset(mem(kSelf),0,0x600u);std::memset(mem(kDb),0,0x200u);std::memset(mem(kArray0),0,0x2200u);std::memset(mem(kArray1),0,0x2200u);
 put32(kDb+0x4cu+0x2cu,kArray0);put32(kDb+0x4cu+0x30u,kArray0+0x28u*kPaths[GA2_DISC]);put32(kDb+0x84u+0x2cu,kArray1);put32(kDb+0x84u+0x30u,kArray1+0x28u*kPaths[GA2_DISC]);put32(kDb+0x150u,t44idx::kReader);put32(kDbSlot[GA2_DISC],kDb);put32(kManagerSlot[GA2_DISC],kManager);put32(kSelf+0x48u,kManager);
 t44idx::buildTable({{textAt(kSection[GA2_DISC]),{{textAt(kKey[GA2_DISC]),"suffix"},{"#0","unsupported.one"},{"#1","unsupported.two"}}}});
 constexpr uint32_t value=0x76543210u;const uint32_t sp=get(e.ctx,29u);
 (void)invoke<&C03341>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),value);
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
 GA2T_CHECK(load<uint32_t>(kSelf+8u)==kV8[GA2_DISC]&&load<uint32_t>(kSelf+0x24u)==kV24[GA2_DISC]&&load<uint32_t>(kSelf+0x2cu)==kV2c[GA2_DISC]);
 GA2T_CHECK(load<uint32_t>(kSelf+0x34u)==0x11u&&load<uint32_t>(kSelf+0x48u)==value&&load<uint32_t>(kSelf+0x30u)!=0x0badc0deu && load<uint32_t>(kSlots+4u*(load<uint32_t>(kSelf+0x30u)&0xffffu))==kSelf);
 GA2T_CHECK(load<uint32_t>(kSelf+0x6cu)==0xffffffffu&&load<uint32_t>(kSelf+0x70u)==0xffffffffu);
 for(uint32_t i=0;i<kPaths[GA2_DISC];i++){GA2T_CHECK(load<uint32_t>(kSelf+0x74u+i*4u)==0u);GA2T_CHECK(load<uint32_t>(kSelf+0x274u+i*4u)==0u);}
 GA2T_CHECK(load<uint32_t>(kSelf+0x64u)==0u&&load<uint32_t>(kSelf+0x68u)==0u);
}
}}
namespace tests {int runW678C03341(){const int before=::ga2test::counters().failures;check(false);check(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW678C03341);}
GA2_END_DISC_NS
