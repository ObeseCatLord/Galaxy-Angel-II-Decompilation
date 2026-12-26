#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t119.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x00950000u, root=0x00951000u, owner=0x00952000u, paths=0x00953000u;
constexpr uint32_t text0=0x00954000u,text1=0x00954100u,text2=0x00954200u;
constexpr uint32_t entry[5]={0x188398u,0x195888u,0x189e38u,0x19af38u,0x1963e8u};
void textAt(uint32_t p,const char *s){std::strcpy(reinterpret_cast<char*>(mem(p)),s);}
void seed(Env &e,bool withOwner){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare(); t36test::seedHeap(kData_Heap_Default,0xa00000u,0x20000u); t44idx::setupLibc(); t157test::seedStdio();
 std::memset(mem(self),0,0x100u); textAt(text0,"list/first");textAt(text1,"list/second");textAt(text2,"list/third");
 put32(paths,text0);put32(paths+4u,text1);put32(paths+8u,text2);
 if(withOwner){std::memset(mem(owner),0,0x50u);put32(kData_Ptr_2b6640_t119,root);put32(root+4u,owner);put32(owner+0x28u,owner+0x28u);put32(owner+0x2cu,owner+0x28u);}
}
void run(bool guest,bool withOwner){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e,withOwner);const uint32_t sp=get(e.ctx,29u);
 invoke<&C02257>(e,guest,entry[GA2_DISC],gptr<void>(self),gptr<gptr<const char>>(paths),withOwner?3:-2);
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
 GA2T_CHECK(get64(sp-0x40u)==pattern(16u)&&get64(sp-0x38u)==pattern(17u));
 GA2T_CHECK(get64(sp-0x30u)==pattern(18u)&&get64(sp-0x28u)==pattern(19u));
 GA2T_CHECK(get64(sp-0x20u)==pattern(20u)&&get64(sp-0x18u)==pattern(21u)&&get64(sp-0x10u)==kReturn);
 if(!withOwner){for(uint32_t o=0x60u;o<=0x84u;o+=4u)GA2T_CHECK(get32(self+o)==0u);return;}
 for(uint32_t i=0;i<3u;++i){const uint32_t model=get32(self+0x60u+i*4u);GA2T_CHECK(model!=0u);if(!model)continue;
  GA2T_CHECK(get32(model+0x18u)==1u&&get32(model+0x14u)==0u&&get32(model+0x7cu)==0u);
  GA2T_CHECK(get32(model+0x64u)==0u&&get32(model+0x68u)==0u&&get32(model+0x70u)==0u&&get32(model+0x74u)==0u&&get32(model+0x78u)==0u);
  GA2T_CHECK(get32(model+0xe0u)==0u&&get32(model+0xe4u)==0u&&get32(model+0xe8u)==1u);
 }
 for(uint32_t i=3u;i<10u;++i)GA2T_CHECK(get32(self+0x60u+i*4u)==0u);
}
}
int runW609C02257(){const int b=::ga2test::counters().failures;for(bool guest:{false,true}){run(guest,true);run(guest,false);}return ::ga2test::counters().failures-b;}
GA2T_REGISTER(runW609C02257);
}
GA2_END_DISC_NS
