#include "ga2gen.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include <cstring>
#include <cstdint>

#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u,kGame=0x00970000u,kManager=0x00980000u,kItems=0x00990000u,kPath=0x00950000u,kTexture=0x009a0000u,kNode=0x009b0000u,kOwner=0x009c0000u,kArray=0x009d0000u;
constexpr uint32_t kManagerSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kPool[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kEntry[5]={0x182918u,0u,0x1843b8u,0u,0u};
constexpr uint32_t kSuffix[5][5]={{0x2da3a8u,0x2da3b0u,0x2da2e0u,0x2da300u,0x2da308u},{0x2f6bb8u,0x2f6bc0u,0x2f6af0u,0x2f6b10u,0x2f6b18u},{0x2dbf28u,0x2dbf30u,0x2dbe60u,0x2dbe80u,0x2dbe88u},{0x304e38u,0x304e40u,0x304d70u,0x304d90u,0x304d98u},{0x2f7cb8u,0x2f7cc0u,0x2f7bf0u,0x2f7c10u,0x2f7c18u}};
void text(uint32_t p,const char*s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void boot(Env&e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();
 text(kPath,"folder/item.cg"); text(kTexture+0x34u,"item");
 put32(kData_NodeList_7fb700,kTexture+0x1cu);put32(kTexture+0x1cu,kData_NodeList_7fb700);put16(kTexture+0x54u,640u);put16(kTexture+0x56u,480u);
 AxlFixedMemPool_Init(gptr<void>(kPool[GA2_DISC]),kNode,0x80u,0x80u);stubs().results[0]={kOwner,kArray};
 for(unsigned i=0;i<5u;++i)text(kSuffix[GA2_DISC][i],".other");text(kSuffix[GA2_DISC][2],".cg");
 put32(kManagerSlot[GA2_DISC],1u);put32(kData_GamePtr_2cca6c,kGame);put32(kGame+0x458u,kManager);put32(kManager,kManager);put32(kManager+4u,kManager);
 std::memset(mem(kSelf),0,0xa00u);const uint32_t list=kSelf+0x818u;
 put32(list+4u,kItems);put32(list+8u,kItems);put32(list+0xcu,kItems+8u);put32(list+0x10u,0u);put32(list+0x1cu,1u);put32(kItems+4u,kNode);
}
void caseRun(bool guest,bool supported){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;boot(e);if(!supported)text(kPath,"folder/item.bad");
 invoke<&Game_OpenCgSetRectPair_C06904>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),gptr<const char>(kPath),5u);
 if(supported){
  GA2T_CHECK(get32(kNode+0x0cu)==15u);
  GA2T_CHECK(get32(kSelf+0x818u+8u)==kItems+4u && get32(kItems)==kNode);
  GA2T_CHECK(get32(kSelf+0x82cu)==0x43a00000u && get32(kSelf+0x830u)==0x43700000u);
#if GA2_DISC_IS(ZETTAI)
  GA2T_CHECK(get32(kNode+0x78u)==0x1830b0u);
#else
  GA2T_CHECK(get32(kNode+0x78u)==0x184b50u);
#endif
  GA2T_CHECK(get32(kNode+0x7cu)==kSelf);
 }else{GA2T_CHECK(get32(kItems)==0u && get32(kSelf+0x82cu)==0u && get32(kSelf+0x830u)==0u);}
 GA2T_CHECK((get32(kSelf+0x818u+0x1cu)&1u)==0u);
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);
     GA2T_CHECK(get64(kStack-0x40u+0x10u)==pattern(16u));
    GA2T_CHECK(get64(kStack-0x40u+0x18u)==pattern(17u));
    GA2T_CHECK(get64(kStack-0x40u+0x20u)==pattern(18u));
    GA2T_CHECK(get64(kStack-0x40u+0x28u)==pattern(19u));
    GA2T_CHECK(get64(kStack-0x40u+0x30u)==pattern(20u));
    GA2T_CHECK(get64(kStack-0x40u+0x38u)==kReturn);
 GA2T_CHECK(e.preserved());
}
}
int runW606C06904(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){caseRun(guest,true);caseRun(guest,false);}return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW606C06904);
}
GA2_END_DISC_NS
#endif
