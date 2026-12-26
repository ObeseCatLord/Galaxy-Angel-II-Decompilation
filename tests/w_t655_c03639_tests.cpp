#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_n4_a.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::load; using ::ga2::store;
constexpr uint32_t kSelf=0x00960000u,kDb=0x009b0000u,kManager=0x00962000u;
constexpr uint32_t kEntry[5]={0x1e16e8u,0x1f9cc8u,0x1e3190u,0x204470u,0x1fa8a8u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e51a0u,0x302870u,0x2e6e40u,0x310ff0u,0x303ca0u};
constexpr uint32_t kKey[5]={0x2e51b0u,0x302880u,0x2e6e50u,0x311000u,0x303cb0u};
constexpr uint32_t kHeap[5]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<128;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s+=c;}return s;}
void check(bool guest,bool payload){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare();t44idx::setupLibc();
t44idx::putText(kSection[GA2_DISC],"PARTS");t44idx::putText(kKey[GA2_DISC],"KEY");
std::vector<t44idx::Entry> values;
values.push_back({textAt(kKey[GA2_DISC]),"suffix"});
for(int i=0;i<3;i++)values.push_back({"#"+std::to_string(i),"item.unsupported"});
for(int i=3;i<17;i++)values.push_back({"#"+std::to_string(i),(payload&&(i==3||i==4))?"atlas.any":std::string(129,'x')});
t44idx::buildTable({{textAt(kSection[GA2_DISC]),values}});
std::memset(mem(kSelf),0,0x100u);put32(kDb+0x150u,t44idx::kReader);put32(kDbSlot[GA2_DISC],kDb);put32(kData_FixedPool_2b6690+0xcu,2u);put32(kData_FixedPool_2b6690+0x10u,0x00980000u);std::memset(mem(0x00980000u),0,0x200u);put32(0x00980000u,0x00980200u);put32(0x00980200u,0u);put32(kSelf+0x50u,kSelf+0x50u);put32(kSelf+0x54u,kSelf+0x50u);put32(0x2b6688u,kManager);put32(0x2d2b88u,kManager);put32(0x2b8188u,kManager);put32(0x2e0c08u,kManager);put32(0x2d3c08u,kManager);put32(kSelf+0x50u,kSelf+0x50u);put32(kSelf+0x54u,kSelf+0x50u);if(payload){constexpr uint32_t node=0x009a0000u;put32(kData_NodeList_7fb700,node+0x1cu);put32(node+0x1cu,kData_NodeList_7fb700);std::memcpy(mem(node+0x34u),"atlas",6u);store<uint16_t>(node+0x54u,32u);store<uint16_t>(node+0x56u,16u);put32(node+0x18u,0u);}else{put32(kData_NodeList_7fb700,kData_NodeList_7fb700);}
(void)invoke<&Game_LoadAdvParticleEventResources_C03639>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf));
GA2T_CHECK(get(e.ctx,29u)==kStack);GA2T_CHECK(e.preserved());GA2T_CHECK(load<uint32_t>(kSelf+0x54u)==0x00980000u);GA2T_CHECK(load<uint32_t>(kSelf+0xe0u)==0x3e800000u);GA2T_CHECK(load<uint32_t>(kSelf+0xe4u)==0x3e800000u);GA2T_CHECK(load<uint32_t>(kSelf+0xe8u)==0u);if(!payload){for(uint32_t off=0x58;off<0xa0;off+=4)GA2T_CHECK(load<uint32_t>(kSelf+off)==0u);}else{constexpr uint32_t node=0x009a0000u;GA2T_CHECK(load<uint32_t>(kSelf+0x64u)==node&&load<uint32_t>(kSelf+0x68u)==node);GA2T_CHECK(load<uint32_t>(node+0x18u)==2u);const uint64_t expected=(uint64_t{31}<<14u)|(uint64_t{13}<<34u)|10u;GA2T_CHECK(load<uint64_t>(node+0x10u)==expected);}
}
}}
namespace tests {int runW655C03639(){int before=::ga2test::counters().failures;check(false,false);check(true,false);check(false,true);check(true,true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW655C03639);}
GA2_END_DISC_NS
