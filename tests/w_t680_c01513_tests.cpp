#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t115_support.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u,kManager=0x00970000u,kEntry[5]={0x1583d8u,0x15e828u,0x159e70u,0x160888u,0x15f258u};
constexpr uint32_t kKeySlots[5]={0x002bcf94u,0x002d94acu,0x002beab0u,0x002e754cu,0x002da550u};
constexpr uint32_t kFiles[5]={0x002dec60u,0x002fb978u,0x002e0908u,0x00309d28u,0x002fcd90u};
constexpr uint32_t kManagerSlots[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
void text(uint32_t p,const char*s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void run(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t44idx::setupLibc();strtodenv::seedDivisionTables();t181test::seedDefaultHeap();t157test::seedStdio();
 const uint32_t d=GA2_DISC;
 constexpr uint32_t child=0x00a20000u,data=0x00a30000u,path=0x00a40000u,texture=0x00a60000u;
 const char*labels[]={"MAIN","BASE","PARTS","PATHS"};
 for(unsigned i=0;i<4u;++i){put32(kKeySlots[d]+4u*i,0x00ab0000u+16u*i);text(0x00ab0000u+16u*i,labels[i]);}
 for(auto p:kSuffix[d])text(p,".other");
 text(kFiles[d],"index");
 const std::string contents="[MAIN]\nBASE=synthetic/\n[PARTS]\n#7=missing.bad\n[PATHS]\n#0=tile\n#1=tile\n";
 const uint32_t cache=kData_NamedTables;std::memset(mem(cache),0,0x140u);
 put32(cache,child);put32(cache+4u,child+0x100u);put32(cache+8u,child+0x200u);put32(cache+0x0cu,data);put32(cache+0x10u,1u);put32(cache+0x24u,1u);
 put32(child,path);put32(child+0x104u,1u);text(path,"index");text(data+0x400u,"index");
 put32(child+0x200u,data+0x400u);put32(child+0x204u,0u);put32(child+0x208u,static_cast<uint32_t>(contents.size()));put32(child+0x20cu,0u);text(data,contents.c_str());
 put32(kData_Word_TextFd_t205,0xffffffffu);
 put32(kData_NodeList_7fb700,texture+0x1cu);put32(texture+0x1cu,kData_NodeList_7fb700);text(texture+0x34u,"tile");put32(texture+0x18u,4u);
 std::memset(mem(kSelf),0,0x100u);put32(kSelf+0x48u,kManager);put32(kManager,kManager);put32(kManager+4u,kManager);put32(kManagerSlots[d],0x00ae0000u);
 invoke<&Game_ConstructSystemMenu_C01513>(e,guest,kEntry[d],gptr<void>(kSelf),7u,0x55u,kManager,0xaabbccddu);
 GA2T_CHECK(get32(kSelf+0x48u)==kManager&&get32(kSelf+0x4cu)==0xaabbccddu);
 GA2T_CHECK(get32(kSelf+0x6cu)==0u&&get32(kSelf+0x74u)==0u&&get32(kSelf+0x78u)==0u&&get32(kSelf+0x7cu)==0u);
 GA2T_CHECK(get32(kSelf+0x50u)==0u&&get32(kSelf+0x54u)==0u&&get32(kSelf+0x58u)==0u&&get32(kSelf+0x5cu)==0u);
 GA2T_CHECK(get32(kSelf+0x64u)==texture&&get32(kSelf+0x68u)==texture&&get32(texture+0x18u)==6u);
 GA2T_CHECK(get32(kSelf+0x08u)!=0u&&get32(kSelf+0x24u)!=0u&&get32(kSelf+0x2cu)!=0u);
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn&&e.preserved());
 // The tail call to C01508 spills s4 through s7 over the released menu frame.
 GA2T_CHECK(get64(kStack-0x30u)==pattern(20u)&&get64(kStack-0x28u)==pattern(21u)&&get64(kStack-0x20u)==pattern(22u)&&get64(kStack-0x18u)==pattern(23u)&&get64(kStack-0x10u)==kReturn);
}
}
int runW680C01513(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW680C01513);
}
GA2_END_DISC_NS
