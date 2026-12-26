#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack=0x01fc0000u,kList=0x00960000u,kFirst=0x00950000u,kSecond=0x00950200u;
constexpr uint32_t kManagerSlot[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kEntry[5]={0x001215c8u,0x001217e0u,0x00121648u,0x001217e0u,0x001217e0u};
constexpr uint32_t kAfterOpen[5]={0x00121668u,0x00121880u,0x001216e8u,0x00121880u,0x00121880u};
constexpr unsigned d=GA2_DISC;
void text(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void boot(Env &e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();put32(kManagerSlot[d],1u);}
void concatenate(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e);
 text(kFirst,"model.bin");text(kSecond,"folder/");put32(kList,0x12345678u);
 const auto r=invoke<&C00581>(e,guest,kEntry[d],gptr<void>(kList),gptr<const char>(kFirst),gptr<const char>(kSecond),0u,0x44u);
 const uint32_t sp=kStack-0xc0u;
 GA2T_CHECK(r==0u);GA2T_CHECK(std::memcmp(mem(sp),"folder/model.bin",16u)==0 && *mem(sp+16u)==0u);
 GA2T_CHECK(get32(kList)==0x12345678u);
 GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && ::t115test::get(e.ctx,31u)==kReturn);
 GA2T_CHECK(get64(sp+0xb8u)==kReturn);GA2T_CHECK(e.preserved());
 GA2T_CHECK(get64(sp-8u)==kAfterOpen[d]);
}
void lengthLimit(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e);
 char a[65],b[65];std::memset(a,'a',64u);a[64]=0;std::memset(b,'b',64u);b[64]=0;
 std::memcpy(mem(kFirst),a,sizeof(a));std::memcpy(mem(kSecond),b,sizeof(b));
 const uint32_t sp=kStack-0xc0u;std::memset(mem(sp),0xa5,0x80u);
 const auto r=invoke<&C00581>(e,guest,kEntry[d],gptr<void>(kList),gptr<const char>(kFirst),gptr<const char>(kSecond),9u,0x55u);
 GA2T_CHECK(r==0u);GA2T_CHECK(*mem(sp)==0xa5u && *mem(sp+0x7fu)==0xa5u);
 GA2T_CHECK(::t115test::get(e.ctx,29u)==kStack && ::t115test::get(e.ctx,31u)==kReturn);
 GA2T_CHECK(get64(sp+0xb8u)==kReturn);GA2T_CHECK(e.preserved());
}
}
int runW576C00581(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){concatenate(guest);lengthLimit(guest);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW576C00581);
}
GA2_END_DISC_NS
