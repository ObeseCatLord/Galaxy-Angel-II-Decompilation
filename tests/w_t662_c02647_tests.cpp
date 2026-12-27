#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t kEntry[5]={0x1a6510u,0x1b3ea8u,0x1a7fb0u,0x1b9960u,0x1b4a40u};
constexpr uint32_t kGameSlot[5]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t kManagerOffset[5]={0x458u,0x460u,0x458u,0x500u,0x460u};
constexpr uint32_t kManagerRegistry[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kCallbackTable[5]={0x2cd468u,0x2e9950u,0x2cef88u,0x2f7a00u,0x2eaa00u};
constexpr uint32_t kNeedles[5][4]={{0x2e3388u,0x2e3390u,0x2e3398u,0x2e33a0u},{0x3008b8u,0x3008c0u,0x3008c8u,0x3008d0u},{0x2e5028u,0x2e5030u,0x2e5038u,0x2e5040u},{0x30ee58u,0x30ee60u,0x30ee68u,0x30ee70u},{0x301ce8u,0x301cf0u,0x301cf8u,0x301d00u}};
// Immediate operands of the marker and gauge bindings on each disc.
constexpr uint32_t kMarker[5]={0x1a5bb8u,0x1b3538u,0x1a7658u,0x1b8ff0u,0x1b40d0u};
constexpr uint32_t kGauge[5]={0x1a5760u,0x1b3160u,0x1a7200u,0x1b8c18u,0x1b3cf8u};
static_assert(kAddr_Game_DrawTargetRangeMarker_C02643==kMarker[GA2_DISC]);
static_assert(kAddr_Game_DrawSpriteWhenGaugeFull_C02641==kGauge[GA2_DISC]);
constexpr uint32_t kSelf=0x009c0000u,kGame=0x009c1000u,kManager=0x009c2000u,kPath=0x009c3000u,kArray=0x009c4000u;
constexpr uint32_t kOffsets[5]={0x60u,0xf0u,0x84u,0xa8u,0xccu};
void text(uint32_t p,const char*s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void setup(Env &e,unsigned branch){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();std::memset(mem(kSelf),0,0x180u);std::memset(mem(kGame),0,0x600u);put32(kGameSlot[GA2_DISC],kGame);put32(kGame+kManagerOffset[GA2_DISC],kManager);put32(kManagerRegistry[GA2_DISC],kManager);
 for(uint32_t i=0;i<15u;++i)put32(kCallbackTable[GA2_DISC]+i*4u,branch==0u&&i==4u?0x12345678u:0u);
 for(unsigned i=0;i<4u;++i){const char *tag[4]={"ALPHA","BETA","GAMMA","DELTA"};text(kNeedles[GA2_DISC][i],tag[i]);}
 const char* marker[5]={"ALPHA","BETA","GAMMA","DELTA","none"};
 std::strcpy(reinterpret_cast<char*>(mem(kPath)),marker[branch]);std::strcat(reinterpret_cast<char*>(mem(kPath)),".unsupported");
 const uint32_t offset=kOffsets[branch],list=kSelf+offset,arr=kArray+branch*0x100u;put32(list+8u,arr);put32(list+0xcu,arr+0x40u);put32(list+0x10u,0u);put32(arr,0xaaaaaaaaU);
}
void check(bool guest,unsigned branch){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e,branch);const uint32_t sp=get(e.ctx,29u);const uint64_t ra=get(e.ctx,31u);
 (void)invoke<&Game_ApplySysModelColorToResourceCache_C02647>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<const char>(kPath),gptr<const char>(0u));
 GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get(e.ctx,31u)==ra);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get64(sp-0x50u+0x48u)==ra);
#else
 GA2T_CHECK(get64(sp-0x50u+0x40u)==ra);
#endif
 const uint32_t list=kSelf+kOffsets[branch],arr=kArray+branch*0x100u;GA2T_CHECK(get32(list+8u)==arr+4u&&get32(arr)==0u);
 for(unsigned i=0;i<5u;++i)if(i!=branch){const uint32_t untouched=kSelf+kOffsets[i];GA2T_CHECK(get32(untouched+8u)==0u);}
}
}
int runW662C02647(){const int before=counters().failures;for(bool guest:{false,true})for(unsigned branch=0;branch<5u;++branch)check(guest,branch);return counters().failures-before;}
GA2T_REGISTER(runW662C02647);
}
GA2_END_DISC_NS
