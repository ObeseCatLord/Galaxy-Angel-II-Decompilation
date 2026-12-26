#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t kEntry=0x20d3a8u,kHandleSlot=0x2e0a40u,kEventSlot=0x2feff8u,kInterfaceSlot=0x2feff0u,kListSlot=0x2f80c0u;
constexpr uint32_t kSelf=0x009a0000u,kHandles=0x009a1000u,kSlots=0x009a2000u,kGen=0x009a2100u,kEvent=0x009a3000u,kInterface=0x009a4000u;
constexpr uint32_t kListed=0x009a5000u,kFirst=0x009a6000u,kSecond=0x009a7000u,kTarget1=0x009a8000u,kTarget2=0x009a9000u,kCmd=0x009aa000u,kOut=0x009ab000u;
constexpr uint32_t kProtected[13]={0xa8u,0xb0u,0xb8u,0xc0u,0xc8u,0xd0u,0xd8u,0xe0u,0xe8u,0xecu,0xf4u,0xfcu,0x104u};
void run(bool guest,uint64_t mode){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();std::memset(mem(kSelf),0,0x120u);std::memset(mem(kHandles),0,0x100u);std::memset(mem(kEvent),0,0x100u);std::memset(mem(kInterface),0,0x100u);
 put32(kHandleSlot,kHandles);put32(kEventSlot,kEvent);put32(kInterfaceSlot,kInterface);put32(kListSlot,kListed);
 put32(kHandles+4u,kSlots);put32(kHandles+8u,kSlots+16u);put32(kHandles+0x14u,kGen);
 for(uint32_t i=0;i<4u;++i)put32(kGen+4u*i,1u);
 put32(kSlots+4u,kTarget1);put32(kSlots+8u,kTarget2);put32(kSlots+12u,kTarget2);
 put32(kEvent+0x18u,0x00010001u);put32(kEvent+0x20u,0x00010003u);put32(kInterface+4u,0x00010002u);
 put32(kListed,kFirst);put32(kListed+4u,kSecond);put32(kFirst+0x78u,kFirst+0x100u);put32(kFirst+0x100u,kFirst+0x78u);put32(kSecond+0x78u,kSecond+0x100u);put32(kSecond+0x100u,kSecond+0x78u);put32(kFirst+0x108u,3u);put32(kSecond+0x108u,3u);put32(kFirst+0x10cu,0x777u);put32(kSecond+0x10cu,0x888u);
 put32(kTarget1+0xccu,kTarget1+0xccu);put32(kTarget2+0xccu,kTarget2+0xccu);
 put32(kSelf+8u,kCmd);put32(kSelf+0x10u,kOut);put32(kCmd+0x30u,0u);put32(kSelf+0x40u,0x12345678u);put32(kSelf+0x44u,0u);
 std::memset(mem(kOut),0x6bu,0x80u);
 for(uint32_t i=0;i<13u;++i){const uint32_t n=(i==8u?4u:8u);for(uint32_t b=0;b<n;++b)::ga2::store<uint8_t>(kSelf+kProtected[i]+b,static_cast<uint8_t>(0x21u+i*7u+b));}
 const uint32_t sp=get(e.ctx,29u);(void)invoke<&Game_RefreshEventModeAndInterface_C03749>(e,guest,kEntry,gptr<void>(kSelf),mode);
 GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get64(sp-0xc0u+0xb8u)==kReturn);
 GA2T_CHECK(get32(kSelf+0x40u)==0u&&get32(kSelf+0x44u)==1u);GA2T_CHECK(get32(kTarget2+0xacu)==0xffffffffu);
 for(uint32_t i=0;i<13u;++i){const uint32_t n=(i==8u?4u:8u);for(uint32_t b=0;b<n;++b)GA2T_CHECK(::ga2::load<uint8_t>(kSelf+kProtected[i]+b)==static_cast<uint8_t>(0x21u+i*7u+b));}
 GA2T_CHECK(get32(kOut)==0x6b6b6b6bu);GA2T_CHECK(get32(kFirst+0x10cu)==0u&&get32(kSecond+0x10cu)==0u);GA2T_CHECK(get32(kFirst+0x108u)==1u&&get32(kSecond+0x108u)==1u);GA2T_CHECK(get32(kHandleSlot)==kHandles&&get32(kEventSlot)==kEvent&&get32(kInterfaceSlot)==kInterface);
 GA2T_CHECK(get32(kTarget1+0xb0u)==0xffffffffu&&get32(kTarget1+0xb4u)==0u);
}
}
int runW648C03749(){const int before=counters().failures;for(bool guest:{false,true})for(uint64_t mode:{0ull,0x12345678ull,0x100000001ull})run(guest,mode);return counters().failures-before;}
GA2T_REGISTER(runW648C03749);
}
GA2_END_DISC_NS
#endif
