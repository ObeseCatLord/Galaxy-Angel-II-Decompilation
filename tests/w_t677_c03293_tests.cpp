#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t kEntry[5]={0x1d0d50u,0x1e8860u,0x1d27f0u,0x1f2818u,0x1e9440u};
constexpr uint32_t kV8[5]={0x2d5bf8u,0x2f2410u,0x2d7740u,0x300650u,0x2f34d0u};
constexpr uint32_t kV24[5]={0x2d5c38u,0x2f2450u,0x2d7780u,0x300690u,0x2f3510u};
constexpr uint32_t kV2c[5]={0x2d5c20u,0x2f2438u,0x2d7768u,0x300678u,0x2f34f8u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4650u,0x301d20u,0x2e62f0u,0x310390u,0x303150u};
constexpr uint32_t kKey[5]={0x2e4668u,0x301d38u,0x2e6308u,0x3103a8u,0x303168u};
constexpr uint32_t kListSection[5]={0x2e4670u,0x301d40u,0x2e6310u,0x3103b0u,0x303170u};
constexpr uint32_t kTextureOffset[5]={0x60u,0x60u,0x60u,0x68u,0x60u};
constexpr uint32_t kTextureCount[5]={26u,26u,26u,30u,26u};
constexpr uint32_t kShift[5]={0u,0u,0u,0x18u,0u};
constexpr uint32_t kPool[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kManagerSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSelf=0x00960000u,kGroup=0x00970000u,kDb=0x00982000u,kTextureNode=0x009a0000u;
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<96u;i++){const char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s.push_back(c);}return s;}
void seed(Env &e){
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();t44idx::setupLibc();
    put32(kData_NodeList_7fb700,kTextureNode+0x1cu);
    std::memset(mem(kTextureNode),0,0x60u);
    put32(kTextureNode+0x1cu,kData_NodeList_7fb700);
    put16(kTextureNode+0x54u,32u);put16(kTextureNode+0x56u,16u);
    std::vector<t44idx::Entry> textures{{textAt(kKey[GA2_DISC]),"suffix"}};
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];++i)textures.push_back({"#"+std::to_string(i),""});
    std::vector<t44idx::Entry> list{{textAt(kKey[GA2_DISC]),"suffix"}};
    for(uint32_t i=0;i<(GA2_DISC==3u?6u:4u);++i)list.push_back({"#"+std::to_string(i),""});
    t44idx::buildTable({{textAt(kSection[GA2_DISC]),textures},{textAt(kListSection[GA2_DISC]),list}});
    put32(kDb+0x150u,t44idx::kReader);put32(kDbSlot[GA2_DISC],kDb);
    AxlFixedMemPool_Init(gptr<void>(kPool[GA2_DISC]),0x00983000u,0x400u,0x80u);
    put32(kGroup,kGroup);put32(kGroup+4u,kGroup);
    put32(kManagerSlot[GA2_DISC],kGroup);
}
void run(bool guest){
    Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e);
    std::memset(mem(kSelf),0,0x240u);
    const uint32_t sp=get(e.ctx,29u);
    (void)invoke<&C03293>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),kGroup);
    GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
    GA2T_CHECK(load<uint32_t>(kSelf+8u)==kV8[GA2_DISC]);
    GA2T_CHECK(load<uint32_t>(kSelf+0x24u)==kV24[GA2_DISC]);
    GA2T_CHECK(load<uint32_t>(kSelf+0x2cu)==kV2c[GA2_DISC]);
    GA2T_CHECK(load<uint32_t>(kSelf+0x34u)==0x11u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x48u)==kGroup&&load<uint32_t>(kSelf+0x4cu)==0u);
    // C00086 stores its task handle at +0x30. This fixture deliberately has no handle-table
    // slot, so the native returns the disc's NoSlotHandle word; particle textures start at +0x60.
    GA2T_CHECK(load<uint32_t>(kSelf+0x30u)==load<uint32_t>(kData_Word_NoSlotHandle_t175));
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];++i)
        GA2T_CHECK(load<uint32_t>(kSelf+kTextureOffset[GA2_DISC]+i*4u)==kTextureNode);
    GA2T_CHECK(load<uint32_t>(kTextureNode+0x18u)==kTextureCount[GA2_DISC]);
    GA2T_CHECK(load<uint64_t>(kTextureNode+0x10u)==((uint64_t(31u)<<14u)|(uint64_t(15u)<<34u)|10u));
    GA2T_CHECK(load<uint32_t>(kSelf+(0xc8u+kShift[GA2_DISC]))==0x18u);
    GA2T_CHECK(load<uint32_t>(kSelf+(0xccu+kShift[GA2_DISC]))==0x20u);
    GA2T_CHECK(load<uint32_t>(kSelf+(0xd8u+kShift[GA2_DISC]))==0x20u);
    GA2T_CHECK(load<uint32_t>(kSelf+(0xdcu+kShift[GA2_DISC]))==0x28u);
    GA2T_CHECK(load<uint32_t>(kSelf+(0x1a4u+kShift[GA2_DISC]))==0xbf800000u);
}
}}
namespace tests {
int runW677C03293(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW677C03293);
}
GA2_END_DISC_NS
