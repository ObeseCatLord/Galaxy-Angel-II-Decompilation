#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t181.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t181_support.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test; using ::ga2::load;
constexpr uint32_t kSelf=0x00960000u,kList=0x00962000u,kDb=0x00963000u,kAxoNode=0x00980000u;
constexpr uint32_t kEntry[5]={0x1e0ae8u,0x1f9150u,0x1e2590u,0x2038b8u,0x1f9d30u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u},kMgrSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSection[5]={0x2e5120u,0x3027f0u,0x2e6dc0u,0x310f70u,0x303c20u},kKey[5]={0x2e5138u,0x302808u,0x2e6dd8u,0x310f88u,0x303c38u},kSection2[5]={0x2e5140u,0x302810u,0x2e6de0u,0x310f90u,0x303c40u};
constexpr uint32_t kPool[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u},kPoolMem=0x009a0000u;
constexpr uint32_t kNodeArg[5]={0x1e0be8u,0x1f9250u,0x1e2690u,0x2039b8u,0x1f9e30u};
std::string textAt(uint32_t p){std::string s;for(unsigned i=0;i<128;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s+=c;}return s;}
void seed(Env &e){clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
e.prepare(); t44idx::setupLibc();
t44idx::putText(kSection[GA2_DISC],"PARTS");t44idx::putText(kKey[GA2_DISC],"KEY");t44idx::putText(kSection2[GA2_DISC],"ASSET");
t44idx::buildTable({{textAt(kSection[GA2_DISC]),{{textAt(kKey[GA2_DISC]),""},{"#0","unused.unsupported"},{"#1","unused.unsupported"},{"#2","unused.unsupported"}}},{textAt(kSection2[GA2_DISC]),{{textAt(kKey[GA2_DISC]),""},{"#0","asset.unsupported"}}}});
put32(kDb+0x150,t44idx::kReader);put32(kDbSlot[GA2_DISC],kDb);put32(kMgrSlot[GA2_DISC],0x00964000u);
std::memset(mem(kSelf),0,0x700u);std::memset(mem(kList),0,0x20u);put32(kList,kList);put32(kList+4,kList);put32(kSelf+0x54,kList);
// Axl_FindNodeByName's real circular list has a matching basename, so C00191 can reuse it and avoid file I/O.
std::memset(mem(kAxoNode),0,0x60u);put32(kData_NodeList_7fb700,kAxoNode+0x1cu);put32(kAxoNode+0x1cu,kData_NodeList_7fb700);std::memcpy(mem(kAxoNode+0x34u),"asset",6u);
t181test::seedDefaultHeap(); AxlFixedMemPool_Init(::ga2::gptr<void>(kPool[GA2_DISC]),kPoolMem,0x80u,0x80u);
}
void one(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);(void)invoke<&Game_ConstructEventParticleTask_C03601>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf),kList);
GA2T_CHECK(load<uint32_t>(kSelf+0x58u)==0u&&load<uint32_t>(kSelf+0x5cu)==0u&&load<uint32_t>(kSelf+0x60u)==0u);
const uint32_t sorted=load<uint32_t>(kSelf+0x64u);GA2T_CHECK(sorted!=0u&&load<uint32_t>(sorted+0xcu)==0x7d2u&&load<uint32_t>(sorted+0x78u)==kNodeArg[GA2_DISC]&&load<uint32_t>(sorted+0x7cu)==kSelf);
GA2T_CHECK(load<uint32_t>(kSelf+0x68u)==kAxoNode&&load<uint32_t>(kAxoNode+0x18u)==1u);
GA2T_CHECK(load<uint32_t>(kSelf+0x4cu)==0u&&load<uint32_t>(kSelf+0x48u)==0u&&load<uint32_t>(kSelf+0x70u)==0u);
const uint32_t cacheOff=GA2_DISC==3?0x6a8u:((GA2_DISC==1||GA2_DISC==4)?0x680u:0x67cu);const uint32_t cache=load<uint32_t>(kSelf+cacheOff);GA2T_CHECK(cache!=0u);GA2T_CHECK(load<uint32_t>(cache+0x1c00u)==0u&&load<uint32_t>(cache+0x1c08u)==0u&&load<uint32_t>(cache+0x1c0cu)==0u);
GA2T_CHECK(load<uint32_t>(kSelf+0x54u)==kList);
GA2T_CHECK(load<uint32_t>(kSelf+0x08u)!=0u&&load<uint32_t>(kSelf+0x24u)!=0u&&load<uint32_t>(kSelf+0x2cu)!=0u);
GA2T_CHECK(load<uint32_t>(kSelf+(GA2_DISC==3?0xc4u:((GA2_DISC==0||GA2_DISC==2)?0x98u:0x9cu)))==0xffffffffu);
GA2T_CHECK(load<uint32_t>(kSelf+0x68u)==kAxoNode);
GA2T_CHECK(get(e.ctx,29)==kStack&&get(e.ctx,31)==kReturn&&e.preserved());}
}}
namespace tests {int runW679C03601(){int b=::ga2test::counters().failures;one(false);one(true);return ::ga2test::counters().failures-b;}GA2T_REGISTER(runW679C03601);}
GA2_END_DISC_NS
