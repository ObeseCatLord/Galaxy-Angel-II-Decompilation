#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n4_a.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::load; using ::ga2::store;
constexpr uint32_t kSelf=0x00960000u;
constexpr uint32_t kEntry[5]={0x1ceba0u,0x1e66a8u,0x1d0640u,0x1f05f8u,0x1e7288u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4650u,0x301d20u,0x2e62f0u,0x310390u,0x303150u};
constexpr uint32_t kKey[5]={0x2e4668u,0x301d38u,0x2e6308u,0x3103a8u,0x303168u};
constexpr uint32_t kListSection[5]={0x2e4670u,0x301d40u,0x2e6310u,0x3103b0u,0x303170u};
constexpr uint32_t kTextureOffset[5]={0x60u,0x60u,0x60u,0x68u,0x60u};
constexpr uint32_t kTextureNode=0x009a0000u;
constexpr uint32_t kTextureCount[5]={26u,26u,26u,30u,26u};
constexpr uint32_t kShift[5]={0u,0u,0u,0x18u,0u};
std::string readText(uint32_t p){std::string s;for(uint32_t i=0;i<96u;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s.push_back(c);}return s;}
void seedTextureNodeCache(){
    constexpr uint32_t head=kData_NodeList_7fb700;
    put32(head,kTextureNode+0x1cu);put32(kTextureNode+0x1cu,head);
    put32(kTextureNode+0x18u,0u);
    std::memset(mem(kTextureNode+0x34u),0,1u); // IDX path values are empty; cache a valid empty-name texture node.
    put16(kTextureNode+0x54u,32u);put16(kTextureNode+0x56u,16u);
}
void run(bool guest){
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();seedTextureNodeCache();t44idx::setupLibc();
    std::vector<t44idx::Entry> rows;
    rows.push_back({readText(kKey[GA2_DISC]),"suffix"});
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];i++)rows.push_back({"#"+std::to_string(i),""});
    t44idx::buildTable({{readText(kSection[GA2_DISC]),rows},{readText(kListSection[GA2_DISC]),{{readText(kKey[GA2_DISC]),"suffix"},{"#0",""},{"#1",""},{"#2",""},{"#3",""}}}});
    std::memset(mem(kSelf),0,0x220u);
    constexpr uint32_t kDb=0x00982000u,kList=0x00981000u;
    put32(kSelf+0x48u,kList);put32(kList,kList);put32(kList+4,kList);
    put32(kDbSlot[GA2_DISC],kDb);put32(kDb+0x150u,t44idx::kReader);
    constexpr uint32_t pools[]={0x2b6690,0x2d2b90,0x2b8190,0x2e0c10,0x2d3c10};
    AxlFixedMemPool_Init(::ga2::gptr<void>(pools[GA2_DISC]),0x983000,0x400,0x80);
    (void)invoke<&Game_LoadAdvParticleTextures_C03285>(e,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf));
    GA2T_CHECK(e.preserved());GA2T_CHECK(load<uint32_t>(kSelf+0xc8u+kShift[GA2_DISC])==0x18u);
    GA2T_CHECK(load<uint32_t>(kSelf+0xccu+kShift[GA2_DISC])==0x20u&&load<uint32_t>(kSelf+0xd8u+kShift[GA2_DISC])==0x20u);
    GA2T_CHECK(load<uint32_t>(kSelf+0xdcu+kShift[GA2_DISC])==0x28u);
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];i++)GA2T_CHECK(load<uint32_t>(kSelf+kTextureOffset[GA2_DISC]+i*4u)==kTextureNode);
    GA2T_CHECK(load<uint32_t>(kTextureNode+0x18u)==kTextureCount[GA2_DISC]);
    GA2T_CHECK(load<uint64_t>(kTextureNode+0x10u)==((uint64_t(31u)<<14u)|(uint64_t(15u)<<34u)|10u));
    GA2T_CHECK(load<uint32_t>(kSelf+0x1a4u+kShift[GA2_DISC])==0xbf800000u);
}
}}
namespace tests {int runW660C03285(){int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;} GA2T_REGISTER(runW660C03285);}
GA2_END_DISC_NS
