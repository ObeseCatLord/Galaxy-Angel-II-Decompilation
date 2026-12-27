#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test; using ::ga2::load;
constexpr uint32_t kSelf=0x00960000u,kDb=0x00961000u,kManager=0x00962000u,kArray0=0x00980000u,kArray1=0x00982000u;
constexpr uint32_t kEntry[5]={0x1d25d0u,0x1ea800u,0x1d4070u,0x1f47f0u,0x1eb3e0u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4af8u,0x3021c8u,0x2e6798u,0x310940u,0x3035f8u};
constexpr uint32_t kKey[5]={0x2e4b10u,0x3021e0u,0x2e67b0u,0x310958u,0x303610u};
constexpr uint32_t kPathCount[5]={100u,128u,100u,128u,128u};
constexpr uint32_t kManagerSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<128;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s+=c;}return s;}
void check(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare();t44idx::setupLibc();
std::vector<t44idx::Entry> values{{textAt(kKey[GA2_DISC]),"suffix"},{"#0","unsupported.one"},{"#1","unsupported.two"}};
t44idx::buildTable({{textAt(kSection[GA2_DISC]),values}});std::memset(mem(kDb),0,0x200u);std::memset(mem(kSelf),0,0x600u);std::memset(mem(kArray0),0,0x2200u);std::memset(mem(kArray1),0,0x2200u);
put32(kDb+0x4cu+0x2cu,kArray0);put32(kDb+0x4cu+0x30u,kArray0+0x28u*kPathCount[GA2_DISC]);put32(kDb+0x84u+0x2cu,kArray1);put32(kDb+0x84u+0x30u,kArray1+0x28u*kPathCount[GA2_DISC]);put32(kDb+0x150u,t44idx::kReader);put32(kDbSlot[GA2_DISC],kDb);put32(kManagerSlot[GA2_DISC],kManager);put32(kSelf+0x48u,kManager);
// Object sizes at the corresponding C03698 allocation sites. Poison both
// arrays, including the first word beyond the object as an overrun guard.
constexpr uint32_t sizes[]={0x394u,0x474u,0x394u,0x474u,0x474u};
constexpr uint32_t end=kSelf+sizes[GA2_DISC];
std::memset(mem(kSelf+0x74u),0xa5u,end-(kSelf+0x74u)+4u);
(void)invoke<&Game_RefreshAdvResourceCache_C03336>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf));
GA2T_CHECK(get(e.ctx,29u)==kStack);GA2T_CHECK(e.preserved());GA2T_CHECK(load<uint32_t>(kSelf+0x4cu)==0u&&load<uint32_t>(kSelf+0x50u)==0u);GA2T_CHECK(load<uint32_t>(kSelf+0x54u)==0u&&load<uint32_t>(kSelf+0x58u)==0u&&load<uint32_t>(kSelf+0x5cu)==0u&&load<uint32_t>(kSelf+0x60u)==0u);GA2T_CHECK(load<uint32_t>(kSelf+0x64u)==0u&&load<uint32_t>(kSelf+0x68u)==0u);
for(uint32_t p=kSelf+0x74u;p<end;p+=4u) GA2T_CHECK(load<uint32_t>(p)==0u);
GA2T_CHECK(load<uint32_t>(end)==0xa5a5a5a5u);
}
}}
namespace tests {int runW656C03336(){int before=::ga2test::counters().failures;check(false);check(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW656C03336);}
GA2_END_DISC_NS
