#include "ga2gen.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u;
constexpr uint32_t kEntry[5]={0x001589d0u,0x0015ee28u,0x0015a468u,0x00160e88u,0x0015f858u};
constexpr uint32_t kCache[5]={0x1ecu,0x1f0u,0x1ecu,0x250u,0x1f0u};
constexpr uint32_t kArray[5]={0x124u,0x128u,0x124u,0x158u,0x128u};
constexpr uint32_t kCount[5]={48u,48u,48u,60u,48u};
constexpr unsigned d=GA2_DISC;
constexpr uint32_t files[]={0x2deca0,0x2fb9b8,0x2e0948,0x309d68,0x2fcdd0};
constexpr uint32_t slots[]={0x2bcfa4,0x2d94bc,0x2beac0,0x2e755c,0x2da560};
void text(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void boot(Env &e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();t44idx::setupLibc();t157test::seedStdio();std::memset(mem(kSelf),0,0x300u);text(files[d],"synthetic/"); put32(slots[d],0x950100u); put32(slots[d]+4u,0x950120u); text(0x950100u,"BASE"); text(0x950120u,"PATH"); text(files[d]+24,"MSG%d");}
void frameCheck(){
 GA2T_CHECK(get64(kStack-0x80u+0x40u)==pattern(16u));GA2T_CHECK(get64(kStack-0x80u+0x48u)==pattern(17u));
 GA2T_CHECK(get64(kStack-0x80u+0x50u)==pattern(18u));GA2T_CHECK(get64(kStack-0x80u+0x58u)==pattern(19u));
 GA2T_CHECK(get64(kStack-0x80u+0x60u)==pattern(20u));GA2T_CHECK(get64(kStack-0x80u+0x68u)==pattern(21u));
 GA2T_CHECK(get64(kStack-0x80u+0x70u)==kReturn);
}
void cachedCase(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e);put32(kSelf+kCache[d],7u);put32(kSelf+0x48u,0u);
 invoke<&C01527>(e,guest,kEntry[d],gptr<void>(kSelf),7u);
 GA2T_CHECK(get32(kSelf+kCache[d])==7u);GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);
 frameCheck();GA2T_CHECK(e.preserved());}
void refreshMissCase(bool guest,uint32_t oldCache){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e);put32(kSelf+kCache[d],oldCache);put32(kSelf+0x48u,0u);
 if(static_cast<int32_t>(oldCache)<0)for(uint32_t i=0;i<kCount[d];++i)put32(kSelf+kArray[d]+4u*i,0xdead0000u+i);
 invoke<&C01527>(e,guest,kEntry[d],gptr<void>(kSelf),9u);
 GA2T_CHECK(get32(kSelf+kCache[d])==9u);for(uint32_t i=0;i<kCount[d];++i)GA2T_CHECK(get32(kSelf+kArray[d]+4u*i)==0u);
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);frameCheck();GA2T_CHECK(e.preserved());}
}
int runW613C01527(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){cachedCase(guest);refreshMissCase(guest,0xffffffffu);refreshMissCase(guest,3u);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW613C01527);
}
GA2_END_DISC_NS
