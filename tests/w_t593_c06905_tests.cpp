#include "ga2gen.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u, kGame=0x00970000u, kList=0x00980000u;
constexpr uint32_t kItems=0x00990000u, kPath=0x00950000u, kSelected=0x009a0000u, kArray=0x009b0000u;
constexpr uint32_t kManagerSlot[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kEntry[5]={0x00182a10u,0u,0x001844b0u,0u,0u};
constexpr uint32_t kSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr unsigned d=GA2_DISC;
void text(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void boot(Env &e){
 clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare(); stubs().reset();
 put32(kData_GamePtr_2cca6c,kGame); put32(kGame+0x458u,kList); put32(kManagerSlot[d],1u);
 text(kPath,"folder/panel.unsupported");
 for(unsigned i=0;i<5u;++i) text(kSuffix[d][i],".not-supported");
 put32(kList,kList); put32(kList+4u,kList);
 const uint32_t cgList=kSelf+0x8a8u;
 put32(cgList+4u,kItems); put32(cgList+8u,kItems); put32(cgList+0xcu,kItems+8u);
 put32(cgList+0x10u,0u); put32(cgList+0x1cu,1u);
 put32(kSelf+0x81cu,kArray); put32(kSelf+0x828u,1u); put32(kArray+4u,kSelected);
 put32(kSelected+8u,0u); put32(kSelected+0x10u,0xffffffffu);
 put32(kSelected+0x3cu,0x41200000u); put32(kSelected+0x40u,0x41a00000u);
 put32(kSelected+0x4cu,0x41f00000u); put32(kSelected+0x50u,0x42280000u);
}
void rectangleAndAppend(bool guest){
 Env e; GA2T_CHECK(e.ok); if(!e.ok)return; boot(e);
 invoke<&C06905>(e,guest,kEntry[d],gptr<void>(kSelf),gptr<const char>(kPath),5u);
 const uint32_t cgList=kSelf+0x8a8u;
 GA2T_CHECK(get32(cgList+8u)==kItems+4u && get32(kItems)==0u);
 GA2T_CHECK((get32(cgList+0x1cu)&1u)==0u);
 GA2T_CHECK(get32(kSelf+0x8c0u)==0x41a80000u);
 GA2T_CHECK(get(e.ctx,29u)==kStack && get(e.ctx,31u)==kReturn);
 GA2T_CHECK(get64(kStack-0x40u+0x10u)==pattern(16u));
 GA2T_CHECK(get64(kStack-0x40u+0x18u)==pattern(17u));
 GA2T_CHECK(get64(kStack-0x40u+0x20u)==pattern(18u));
 GA2T_CHECK(get64(kStack-0x40u+0x28u)==pattern(19u));
 GA2T_CHECK(get64(kStack-0x40u+0x30u)==pattern(20u));
 GA2T_CHECK(get64(kStack-0x40u+0x38u)==kReturn);
 GA2T_CHECK(e.preserved());
}
}
#if GA2_FAMILY_IS(A)
int runW593C06905(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})rectangleAndAppend(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW593C06905);
#endif
}
GA2_END_DISC_NS
