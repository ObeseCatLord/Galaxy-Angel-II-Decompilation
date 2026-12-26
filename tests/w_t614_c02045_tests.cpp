#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u,kHolder=0x00970000u,kOwner=0x00971000u,kHead=0x00972000u,kTail=0x00972100u;
constexpr uint32_t kArray=0x00980000u,kManager=0x00990000u,kPath=0x00950000u;
constexpr uint32_t kVectorOffset[5]={0x9b0u,0xaa0u,0x9b0u,0xba0u,0xaa0u};
constexpr uint32_t kCountSlot[5]={0x2ccfd0u,0x2e9558u,0x2ceaf0u,0x2f7608u,0x2ea608u};
constexpr uint32_t kExtraSlot[5]={0x2ccfd4u,0x2e955cu,0x2ceaf4u,0x2f760cu,0x2ea60cu};
constexpr uint32_t kManagerSlot[5]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t kEntry[5]={0x00179610u,0x00184308u,0x0017b0b0u,0x00188228u,0x00184e28u};
constexpr unsigned d=GA2_DISC;
void text(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void scene(){
 constexpr uint32_t pool=0x00a00000u,slots=0x00a02000u,tags=0x00a02100u,free=0x00a02200u;
 put32(kData_Ptr_HandleTables_t105,pool);put32(pool+4u,slots);put32(pool+8u,slots+0x10u);
 put32(pool+0x14u,tags);put32(pool+0x18u,tags+0x10u);put32(pool+0x20u,free);put32(pool+0x24u,free);put32(pool+0x28u,free+0x10u);put32(pool+0x2cu,free+0x20u);
 for(uint32_t i=0;i<4u;++i)put32(free+4u*i,i);
 put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);put32(kData_Ptr_SceneHolder_t195,kHolder);put32(kData_Ptr_Holder_t205,kHolder);
 put32(kHolder+4u,kOwner);put32(kOwner+0x2cu,kHead);put32(kHead,kTail);put32(kHead+4u,kTail);put32(kTail,kHead);put32(kTail+4u,kHead);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 constexpr uint32_t table=0x800u,stride=0x7cu;
#elif GA2_DISC_IS(EIGOU_1)
 constexpr uint32_t table=0xea4u,stride=0x80u;
#else
 constexpr uint32_t table=0xcb8u,stride=0x80u;
#endif
 put32(kHolder+table,0x009a0000u);put32(kData_Word_FlyerIndex_t205,0u);
 (void)stride;
}
void boot(Env &e,uint32_t oldCount){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 stubs().reset();e.prepare();t44idx::setupLibc();t157test::seedStdio();t36test::seedHeap(kData_Heap_Default,0x00b00000u,0x00040000u);scene();std::memset(mem(kSelf),0,0x1200u);
 const uint32_t vector=kSelf+kVectorOffset[d];put32(vector+4u,kArray);put32(vector+8u,kArray+oldCount*4u);put32(vector+0xcu,kArray+(oldCount==0u?1u:oldCount)*4u);put32(kArray,0xdeadbeefu);put32(kArray+4u,0xaabbccddu);
 put32(kCountSlot[d],1u);put32(kExtraSlot[d],0u);put32(kManagerSlot[d],kManager);put32(kManager+4u,kOwner);text(kPath,"synthetic/");}
void frameCheck(){
 for(unsigned i=0;i<8u;++i)GA2T_CHECK(get64(kStack-0x60u+0x10u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(kStack-0x10u)==pattern(30u));
 GA2T_CHECK(get64(kStack-0x60u+0x58u)==kReturn);
}
void oneFlyer(bool guest,uint32_t oldCount){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e,oldCount);
 invoke<&C02045>(e,guest,kEntry[d],gptr<void>(kSelf),gptr<const char>(kPath));
 const uint32_t object=get32(kArray);GA2T_CHECK(object!=0u);GA2T_CHECK(get32(kSelf+kVectorOffset[d]+8u)==kArray+4u);GA2T_CHECK(get32(kArray+4u)==0xaabbccddu);
 const uint32_t node=get32(kHead+4u);const uint32_t target=get32(object+0x58u);
 GA2T_CHECK(node!=0u&&node!=kTail&&target!=0u&&get32(object+0x4cu)==0u&&get32(object+0x48u)==0u);
 GA2T_CHECK(get32(object+0x54u)==kSelf&&get32(object+0x58u)==target&&get32(target+0xd0u)==0u&&get32(target+0xdcu)==1u);
 for(uint32_t i=0;i<16u;++i)GA2T_CHECK(get32(object+0x70u+4u*i)==(i%5u==0u?0x3f800000u:0u));
 GA2T_CHECK(get32(object+0xd0u)==0u&&get32(object+0xd4u)==0u&&get32(object+0xd8u)==0u&&get32(object+0xdcu)==0x3f800000u);
 GA2T_CHECK(get32(node)==kHead&&get32(node+4u)==kTail&&get32(node+8u)==target);
 GA2T_CHECK(get32(kTail)==node&&get32(kHead+4u)==node&&get32(kHolder+4u)==kOwner);GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);
 frameCheck();GA2T_CHECK(e.preserved());}
}
int runW614C02045(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})for(uint32_t oldCount:{0u,1u,2u})oneFlyer(guest,oldCount);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW614C02045);
}
GA2_END_DISC_NS
