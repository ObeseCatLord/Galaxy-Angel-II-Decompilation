#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t entry[5]={0x1a9ec0u,0x1b7db8u,0x1ab960u,0x1bd820u,0x1b8950u};
constexpr uint32_t gameSlot[5]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t managerOffset[5]={0x458u,0x460u,0x458u,0x500u,0x460u};
constexpr uint32_t table[5]={0x2cd508u,0x2e99d0u,0x2cf028u,0x2f7a80u,0x2eaa80u};
constexpr uint32_t marker[5][10]={{0x2e34e8u,0x2e34f0u,0x2e34f8u,0x2e3500u,0x2e3508u,0x2e3510u,0u,0u,0u,0u},{0x3009e8u,0x3009f0u,0x3009f8u,0x300a00u,0x300a08u,0x300a10u,0x300a18u,0x300a20u,0x300a28u,0x300a30u},{0x2e5188u,0x2e5190u,0x2e5198u,0x2e51a0u,0x2e51a8u,0x2e51b0u,0u,0u,0u,0u},{0x30ef88u,0x30ef90u,0x30ef98u,0x30efa0u,0x30efa8u,0x30efb0u,0x30efb8u,0x30efc0u,0x30efc8u,0x30efd0u},{0x301e18u,0x301e20u,0x301e28u,0x301e30u,0x301e38u,0x301e40u,0x301e48u,0x301e50u,0x301e58u,0x301e60u}};
constexpr uint32_t offset[5][10]={{0x60u,0x84u,0xacu,0xd0u,0xf4u,0x118u,0u,0u,0u,0u},{0x60u,0x84u,0xacu,0xd8u,0x104u,0x108u,0xd0u,0xd4u,0xfcu,0x100u},{0x60u,0x84u,0xacu,0xd0u,0xf4u,0x118u,0u,0u,0u,0u},{0x60u,0x84u,0xacu,0xd8u,0x104u,0x108u,0xd0u,0xd4u,0xfcu,0x100u},{0x60u,0x84u,0xacu,0xd8u,0x104u,0x108u,0xd0u,0xd4u,0xfcu,0x100u}};
constexpr uint32_t self=0x009c0000u,game=0x009c1000u,manager=0x009c2000u,path=0x009c3000u,arr=0x009c4000u;
void putText(uint32_t p,const char*s){std::strcpy(reinterpret_cast<char*>(mem(p)),s);}
uint32_t list696(unsigned branch){
 return GA2_DISC!=0u&&GA2_DISC!=2u&&branch>=4u?arr+0x1000u:self+offset[GA2_DISC][branch];
}
void setup(Env&e,unsigned branch){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();std::memset(mem(self),0,0x180u);std::memset(mem(game),0,0x600u);std::memset(mem(manager),0,0x100u);
 put32(gameSlot[GA2_DISC],game);put32(game+managerOffset[GA2_DISC],manager);
 for(unsigned i=0;i<10u;++i)if(marker[GA2_DISC][i]!=0u)putText(marker[GA2_DISC][i],i==branch?".pick":".nope");
 std::strcpy(reinterpret_cast<char*>(mem(path)),"fixture.pick");
 const uint32_t list=list696(branch),vector=arr+branch*0x100u;if(list==arr+0x1000u)put32(self+offset[GA2_DISC][branch],list);put32(list+8u,vector);put32(list+0xcu,vector+0x40u);put32(list+0x10u,0u);put32(vector,0xeeeeeeeeu);
 for(unsigned i=0;i<45u;++i)put32(table[GA2_DISC]+i*4u,0u);
}
void check(bool guest,unsigned branch){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e,branch);const uint32_t sp=get(e.ctx,29u);const uint64_t ra=get(e.ctx,31u);
 (void)invoke<&Game_ApplySysModelColorToResourceCache_C02686>(e,guest,entry[GA2_DISC],gptr<void>(self),gptr<const char>(path));
 GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get(e.ctx,31u)==ra);GA2T_CHECK(get32(list696(branch)+8u)==arr+branch*0x100u+4u);GA2T_CHECK(get32(arr+branch*0x100u)==0u);
 const bool tail=branch!=((GA2_DISC==0u||GA2_DISC==2u)?5u:9u);
 for(unsigned i=0;i<8u;++i){
  // The tail call reuses the low half of the saved s6 slot for the appended word.
  const uint64_t expected=(tail&&i==6u)?(pattern(22u)&0xffffffff00000000ull):pattern(16u+i);
  GA2T_CHECK(get64(sp-0x50u+i*8u)==expected);
 }
 GA2T_CHECK(get64(sp-0x10u)==pattern(30u)&&get64(sp-8u)==ra);
}
}
int runW696C02686(){const int before=counters().failures;for(bool guest:{false,true})for(unsigned branch=0;branch<((GA2_DISC==0u||GA2_DISC==2u)?6u:10u);++branch)check(guest,branch);return counters().failures-before;}
GA2T_REGISTER(runW696C02686);
}
GA2_END_DISC_NS
