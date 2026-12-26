#include "ga2/data_addr_n4_a.h"
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"
#include "w_strtod_env.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;using ::ga2::types::CIdxRead;
constexpr uint32_t kEntry[5]={0x146cc0u,0x149af8u,0x147588u,0x14b070u,0x14a6c0u};
constexpr uint32_t kSection[5]={0x2dd870u,0x2fa2e0u,0x2df420u,0x308658u,0x2fb5d0u};
constexpr uint32_t kBaseKey[5]={0x2dd6d8u,0x2fa148u,0x2df2d8u,0x3083b8u,0x2fb478u};
constexpr uint32_t kSecondKey[5]={0x2dd758u,0x2fa1c8u,0x2df308u,0x3083c8u,0x2fb4b8u};
constexpr uint32_t kRecordsSection[5]={0x2dd878u,0x2fa2e8u,0x2df428u,0x308660u,0x2fb5d8u};
constexpr uint32_t kManagerRegistry[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kPool[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kNodeKey[5]={0x286178u,0x2a1fd8u,0x287c38u,0x2aef28u,0x2a3058u};
constexpr uint32_t kSelf=0x009a0000u,kManager=0x009a1000u,kPoolMem=0x00a30000u,kNode=kPoolMem,kAxoNode=0x00bc0000u;
constexpr uint32_t kFrameworkSlot[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kFramework=0x009c0000u,kElements=0x009c1000u,kScene=0x009c2000u,kSceneNode=0x009c3000u;
void seedSingletons(){
 put32(kFrameworkSlot[GA2_DISC],kFramework);put32(kFramework+0x24u,kElements);
 // C06737 follows the already-created scene singleton through +0x1c; a zero slot would enter C00986/CFramework_Init.
 put32(kSceneSlot[GA2_DISC],kScene);put32(kScene+0x1cu,kSceneNode);
}
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<128u;++i){const char c=static_cast<char>(::ga2::load<uint8_t>(p+i));if(c==0)break;s.push_back(c);}return s;}
void setup(Env&e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();seedSingletons();t44idx::setupLibc();strtodenv::seedDivisionTables();t157test::seedStdio();t36test::seedHeap(kData_Heap_Default,0x00c00000u,0x00300000u);
 std::vector<t44idx::Entry> imagePaths{{textAt(kBaseKey[GA2_DISC]),"folder/"},{textAt(kSecondKey[GA2_DISC]),"scene.unsupported"}};
 for(uint32_t i=0;i<(GA2_DISC==3u?26u:22u);++i)imagePaths.push_back({"#"+std::to_string(i),"synthetic/image.bin"});
 t44idx::buildTable({{textAt(kSection[GA2_DISC]),imagePaths},{textAt(kRecordsSection[GA2_DISC]),{}}});
 std::memset(mem(kSelf),0xa5,0x180u);std::memset(mem(kManager),0,0x100u);put32(kSelf+4u,kManager);put32(kManager,kManager);put32(kManager+4u,kManager);put32(kManagerRegistry[GA2_DISC],kManager);
 AxlFixedMemPool_Init(gptr<void>(kPool[GA2_DISC]),kPoolMem,0x80u,0x80u);
 // C00191 looks up the basename in Axl's circular texture list before attempting file I/O.
 std::memset(mem(kAxoNode),0,0x60u);put32(kData_NodeList_7fb700,kAxoNode+0x1cu);put32(kAxoNode+0x1cu,kData_NodeList_7fb700);put32(kAxoNode+0x18u,4u);std::memcpy(mem(kAxoNode+0x34u),"image",6u);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e);const uint32_t sp=get(e.ctx,29u);const uint32_t reader=t44idx::kReader;
 invoke<&C01192>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),0x11223344u,kManager,gptr<CIdxRead>(reader));
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());
 GA2T_CHECK(get32(kSelf)==0x11223344u&&get32(kSelf+4u)==kManager&&get32(kSelf+8u)==0u&&get32(kSelf+0xcu)==0u);
#if GA2_DISC_IS(ZETTAI)
 constexpr uint32_t expectedVtable=0x2d46a8u,cacheOffset=0x110u;
#elif GA2_DISC_IS(MUGEN_1)
 constexpr uint32_t expectedVtable=0x2f0cf8u,cacheOffset=0x110u;
#elif GA2_DISC_IS(MUGEN_2)
 constexpr uint32_t expectedVtable=0x2d61a8u,cacheOffset=0x110u;
#elif GA2_DISC_IS(EIGOU_1)
 constexpr uint32_t expectedVtable=0x2fedf8u,cacheOffset=0x124u;
#else
 constexpr uint32_t expectedVtable=0x2f1db8u,cacheOffset=0x110u;
#endif
 const uint32_t cache=kSelf+cacheOffset;GA2T_CHECK(get32(kSelf+0x10u)==expectedVtable&&get32(cache+0x70u)!=0u&&get32(cache+0x74u)!=0u&&get32(cache+0x78u)==cache+0x78u&&get32(cache+0x7cu)==cache+0x78u&&get32(cache+0x80u)==0u);
 const uint32_t frame=sp-0x50u;for(unsigned i=0;i<8u;++i)GA2T_CHECK(get64(frame+i*8u)==pattern(16u+i));GA2T_CHECK(get64(frame+0x40u)==pattern(30u)&&get64(frame+0x48u)==kReturn);
 GA2T_CHECK(get32(kSelf+0x14u)==0u);for(uint32_t i=0;i<24u;++i)GA2T_CHECK(get32(kSelf+0x18u+i*4u)==0u);
 for(uint32_t i=0;i<(GA2_DISC==3u?26u:22u);++i)GA2T_CHECK(get32(kSelf+0x9cu+i*4u)==kAxoNode);
 GA2T_CHECK(get32(kAxoNode+0x18u)==4u+(GA2_DISC==3u?26u:22u));
 GA2T_CHECK(get32(kSelf+0x98u)==kNode&&get32(kNode+8u)==3u&&get32(kNode+0x10u)==0x60000000u&&get32(kNode+0x78u)==kNodeKey[GA2_DISC]&&get32(kNode+0x7cu)==kSelf&&get32(kNode+0xcu)==0x2710u);
#if GA2_DISC_IS(EIGOU_1)
 const uint32_t small=get32(kSelf+0x11cu),node=get32(kSelf+0x120u);GA2T_CHECK(small!=0u&&node!=0u&&get32(node+0x64u)==kSelf+0x124u);GA2T_CHECK(get32(kSelf+0x104u)==0u&&get32(kSelf+0x108u)==0u&&get32(kSelf+0x10cu)==0u&&get32(kSelf+0x110u)==1u&&get32(kSelf+0x114u)==0u);
#else
 const uint32_t scene=get32(kSelf+0x108u),node=get32(kSelf+0x10cu);GA2T_CHECK(scene!=0u&&node!=0u&&get32(node+0x64u)==kSelf+0x110u);GA2T_CHECK(get32(node)==0u&&get32(node+0x44u)==0u&&get32(node+0x48u)==0u&&get32(node+0x4cu)==0x3e800000u&&get32(node+0x50u)==0x3e800000u);GA2T_CHECK(get32(kSelf+0xf4u)==0u&&get32(kSelf+0xf8u)==0u&&get32(kSelf+0x100u)==0u&&get32(kSelf+0xfcu)==(get32(scene+8u)+5u)/6u);
#endif
}
}
int runW675C01192(){const int before=counters().failures;for(bool guest:{false,true})run(guest);return counters().failures-before;}
GA2T_REGISTER(runW675C01192);
}
GA2_END_DISC_NS
