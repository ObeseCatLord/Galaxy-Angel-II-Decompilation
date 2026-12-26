#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t kEntry[5]={0x1e9750u,0x201f30u,0x1eb1f8u,0u,0x202b98u};
constexpr uint32_t kHandleSlot[5]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0u,0x2d3a40u};
constexpr uint32_t kEventSlot[5]={0x2d4814u,0x2f0e68u,0x2d6314u,0u,0x2f1f28u};
constexpr uint32_t kListSlot[5]={0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0u,0x2eb080u};
constexpr uint32_t kSelf=0x00980000u,kHandles=0x00981000u,kSlots=0x00982000u,kGen=0x00982100u,kEvent=0x00983000u;
constexpr uint32_t kFirst=0x00984000u,kSecond=0x00985000u,kListed=0x00986000u,kCmd=0x00987000u,kOut=0x00988000u,kTarget=0x00989000u;
constexpr uint32_t kSlotBase[5]={0x80u,0x90u,0x80u,0u,0x90u};
void run(bool guest,uint64_t mode){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();std::memset(mem(kSelf),0,0x180u);std::memset(mem(kTarget),0,0x120u);
 put32(kHandleSlot[GA2_DISC],kHandles);put32(kEventSlot[GA2_DISC],kEvent);put32(kListSlot[GA2_DISC],kListed);
 put32(kHandles+4u,kSlots);put32(kHandles+8u,kSlots+8u);put32(kHandles+0x14u,kGen);put32(kGen+4u,1u);put32(kSlots+4u,kTarget);
 put32(kEvent+0x18u,0x00010001u);put32(kEvent+0x20u,0x00010001u);
 put32(kListed,kFirst);put32(kListed+4u,kSecond);put32(kFirst+0x78u,kFirst+0x100u);put32(kFirst+0x100u,kFirst+0x78u);put32(kSecond+0x78u,kSecond+0x100u);put32(kSecond+0x100u,kSecond+0x78u);put32(kFirst+0x108u,3u);put32(kSecond+0x108u,3u);put32(kFirst+0x10cu,0x777u);put32(kSecond+0x10cu,0x888u);
 put32(kTarget+0xccu,kTarget+0xccu);put32(kSelf+8u,kCmd);put32(kSelf+0x10u,kOut);put32(kSelf+0x40u,0xabcdef01u);
 put32(kCmd+0x30u,0u);std::memset(mem(kOut),0x5a,0x80u);
 constexpr uint32_t f[8]={0xa8u,0xb0u,0xb8u,0xc0u,0xc8u,0xd0u,0xd8u,0xe0u};
 for(uint32_t i=0;i<8u;++i)put64(kSelf+f[i],0x1100000000000000ull+i*0x0101010101010101ull);
 const uint32_t sp=get(e.ctx,29u);(void)invoke<&Game_RefreshEventModeSlots_C07216>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),mode);
 GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get64(sp-0xa0u+0x98u)==kReturn);
 GA2T_CHECK(get32(kSelf+0x40u)==0u);for(uint32_t i=0;i<8u;++i)GA2T_CHECK(get64(kSelf+f[i])==0x1100000000000000ull+i*0x0101010101010101ull);
 GA2T_CHECK(get32(kOut)==0x5a5a5a5au);GA2T_CHECK(get32(kFirst+0x10cu)==0u&&get32(kSecond+0x10cu)==0u);GA2T_CHECK(get32(kFirst+0x108u)==1u&&get32(kSecond+0x108u)==1u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get32(kTarget+0x80u)==0xffffffffu&&get32(kTarget+0x84u)==0u);
#else
 GA2T_CHECK(get32(kTarget+0x90u)==0xffffffffu&&get32(kTarget+0x94u)==0u);
#endif
 GA2T_CHECK(get32(kHandleSlot[GA2_DISC])==kHandles&&get32(kEventSlot[GA2_DISC])==kEvent);
}
}
int runW646C07216(){const int before=counters().failures;for(bool guest:{false,true})for(uint64_t mode:{0ull,0x12345678ull,0x100000001ull})run(guest,mode);return counters().failures-before;}
GA2T_REGISTER(runW646C07216);
}
GA2_END_DISC_NS
#endif
