#include "ga2gen.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;
constexpr uint32_t kEntry[5]={0x201d00u,0x21b3f0u,0x2037a8u,0x2280a8u,0x21c460u};
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kListSlot[5]={0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
constexpr uint32_t kMgrSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kAllocGlobal[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kPool[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kPoolName[5]={0x2da310u,0x2f6b20u,0x2dbe90u,0x304da0u,0x2f7c20u};
constexpr uint32_t kDebugName[5]={0x2da290u,0x2f6aa0u,0x2dbe10u,0x304d20u,0x2f7ba0u};
constexpr uint32_t kBaseFormat[5]={0x2e6420u,0x303bb0u,0x2e80c0u,0x312410u,0x305040u};
constexpr uint32_t kNameFormat[5]={0x2e6428u,0x303bb8u,0x2e80c8u,0x312418u,0x305048u};
constexpr uint32_t kDb=0x00910000u,kTable=0x00920000u,kObject=0x00921000u,kSelf=0x00922000u,kManager=0x00923000u;
constexpr uint32_t kAux=0x00924000u,kRows=0x00925000u,kData=0x00926000u,kAllocator=0x00927000u,kCopy=0x00928000u,kName=0x00929000u;
void formatForFixture(uint32_t dst,uint32_t format,uint64_t value){(void)Libc_sprintf_C05663(gptr<char>(dst),gptr<const char>(format),value,0u,0u,0u,0u,0u,0.f,0.f,0.f,0.f,0.f,0.f,0.f,0.f);}
void seed(Env &e,bool match){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 t157test::seedStdio();e.prepare();std::memcpy(mem(kBaseFormat[GA2_DISC]),"%s%s",5u);std::memcpy(mem(kNameFormat[GA2_DISC]),"advmat%03d",11u);std::memset(mem(kDb),0,0x240u);std::memset(mem(kObject),0,0x200u);std::memset(mem(kSelf),0,0x80u);
 put32(kDbSlot[GA2_DISC],kDb);put32(kListSlot[GA2_DISC],kTable);put32(kMgrSlot[GA2_DISC],kManager);put32(kSelf+0x48u,kManager);
 const uint32_t rec=kDb+0x14u+3u*0x38u;std::memcpy(mem(rec),"base",5u);put32(rec+0x2cu,0x0092b000u);put32(rec+0x30u,0x0092b028u);std::memcpy(mem(0x0092b000u),"part",5u);
 put32(kTable,kObject);put32(kObject+0x78u,kObject+0x78u);
 if(match){
   formatForFixture(kName,kNameFormat[GA2_DISC],0u);std::memcpy(mem(0x0092b100u),"basepart",9u);
   put32(kObject+0x78u,kRows+0x88u);put32(kRows+0x88u,kObject+0x78u);std::memcpy(mem(kRows),mem(kName),std::strlen(reinterpret_cast<const char*>(mem(kName)))+1u);
   put32(kRows+0x90u,0u);put32(kRows+0xa0u,kData);put32(kRows+0xa8u,kAux);put32(kAux+0x38u,1u);put32(kAux+0x3cu,kRows+0x100u);
   put32(kRows+0x100u,0x0092b100u);put32(kRows+0x104u,0u);put32(kRows+0x108u,4u);put32(kRows+0x10cu,0u);put32(kAux+0x34u,kData);std::memcpy(mem(kData),"DATA",4u);
   stubs().reset();put32(kAllocGlobal[GA2_DISC],kAllocator);put32(kAllocator,kManager+0x100u);put32(kAllocator+4u,stubAddress(0));put32(kAllocator+8u,stubAddress(1));
   put32(kPool[GA2_DISC]+0xcu,0u);put32(kPool[GA2_DISC]+0x10u,0u);stubs().results[0]={kCopy};
 } else stubs().reset();
}
void check(bool guest,uint64_t key,bool inRange,bool match){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;seed(e,match);const uint32_t sp=get(e.ctx,29u);
 const auto result=invoke<&Game_FindOrOpenAdvMatResource_C04127>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),key);
 GA2T_CHECK(result==0u);GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get64(sp-0xa0u+0x98u)==kReturn);
 if(inRange){GA2T_CHECK(std::memcmp(mem(sp-0xa0u),"basepart",9u)==0);GA2T_CHECK(get32(kDbSlot[GA2_DISC])==kDb&&get32(kSelf+0x48u)==kManager);}
 if(match){GA2T_CHECK(stubs().seen.size()==2u);if(stubs().seen.size()==2u){GA2T_CHECK(stubs().seen[0].a1==4u&&stubs().seen[0].a2==0x10u&&stubs().seen[0].a3==kPoolName[GA2_DISC]);GA2T_CHECK(stubs().seen[1].a1==kCopy&&stubs().seen[1].a2==kDebugName[GA2_DISC]);}GA2T_CHECK(std::memcmp(mem(kCopy),"DATA",4u)==0);}
}
}
int runW647C04127(){const int before=counters().failures;for(bool guest:{false,true}){check(guest,0u,true,false);check(guest,1u,false,false);check(guest,0u,true,true);}return counters().failures-before;}
GA2T_REGISTER(runW647C04127);
}
GA2_END_DISC_NS
