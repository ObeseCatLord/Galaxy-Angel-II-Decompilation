#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstdint>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
constexpr uint32_t kEntry[5]={0x203110u,0x21c840u,0x204bb8u,0x2294f8u,0x21d8b0u};
constexpr uint32_t kDb=0x00950400u,kSelf=0x00950700u,kManager=0x00950600u;
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kManagerSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSections[5]={0x2e6498u,0x303c28u,0x2e8138u,0x312488u,0x3050b8u};
constexpr uint32_t kSecond[5]={0x2e64b8u,0x303c48u,0x2e8158u,0x3124a8u,0x3050d8u};
std::string textAt(uint32_t p){std::string s;for(unsigned i=0;i<100;++i){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s.push_back(c);}return s;}
void check(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t44idx::setupLibc();std::strcpy(reinterpret_cast<char*>(mem(kSections[GA2_DISC])),"THUMB");
 std::strcpy(reinterpret_cast<char*>(mem(kSecond[GA2_DISC])),"MODEL");
 t44idx::buildTable({{"THUMB",{}},{"MODEL",{{"#0","first.zzz"},{"#1","second.zzz"}}}});
 store<uint32_t>(kDb+0x150u,t44idx::kReader);store<uint32_t>(kDbSlot[GA2_DISC],kDb);store<uint32_t>(kManagerSlot[GA2_DISC],kManager);
 for(uint32_t o=0;o<0xe0u;o+=4u)store<uint32_t>(kSelf+o,0xccccccccu);
 store<uint32_t>(kSelf+0x48u,kManager);const uint32_t sp=get(e.ctx,29u);
 (void)invoke<&Game_LoadAdvMatPlayThumbnail_C04151>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf));
 GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());
 for(uint32_t i=0;i<10;++i)GA2T_CHECK(load<uint32_t>(kSelf+0x8cu+4u*i)==0u);
 GA2T_CHECK(load<uint32_t>(kSelf+0x4cu)==0u&&load<uint32_t>(kSelf+0x50u)==0u&&load<uint32_t>(kSelf+0x68u)==0u);
 for(uint32_t i=0;i<14u;++i)GA2T_CHECK(load<uint32_t>(kSelf+0x54u+4u*i)==0u);
 GA2T_CHECK(load<uint32_t>(kSelf+0xccu)==0x3f000000u&&load<uint32_t>(kSelf+0xc0u)==0u);
 GA2T_CHECK(load<uint32_t>(kSelf+0xb8u)==1u&&load<uint32_t>(kSelf+0xb4u)==4u&&load<uint32_t>(kSelf+0xbcu)==0u);
 GA2T_CHECK(load<uint32_t>(t44idx::kReader+4u)==1u);
}
}
int runW626C04151(){const int before=counters().failures;check(false);check(true);return counters().failures-before;}
GA2T_REGISTER(runW626C04151);
}
GA2_END_DISC_NS
