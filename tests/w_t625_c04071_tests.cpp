#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include <cstring>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x1ff058u,kCache=0x2d4820u,kSection=0x2e60e8u,kKey=0x2e60f8u,kManagerSlot=0x2b6688u,kV8=0x2d6390u,kV24=0x2d63d0u,kV2c=0x2d63b8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x2186f8u,kCache=0x2f0e70u,kSection=0x303878u,kKey=0x303888u,kManagerSlot=0x2d2b88u,kV8=0x2f2ba8u,kV24=0x2f2be8u,kV2c=0x2f2bd0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x200b00u,kCache=0x2d6320u,kSection=0x2e7d88u,kKey=0x2e7d98u,kManagerSlot=0x2b8188u,kV8=0x2d7ed8u,kV24=0x2d7f18u,kV2c=0x2d7f00u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x2252f8u,kCache=0x2ff000u,kSection=0x3120c0u,kKey=0x3120d0u,kManagerSlot=0x2e0c08u,kV8=0x300de8u,kV24=0x300e28u,kV2c=0x300e10u;
#else
constexpr uint32_t kEntry=0x219768u,kCache=0x2f1f30u,kSection=0x304d00u,kKey=0x304d10u,kManagerSlot=0x2d3c08u,kV8=0x2f3c68u,kV24=0x2f3ca8u,kV2c=0x2f3c90u;
#endif
constexpr uint32_t kSelf=0x00c20000u,kPool=0x00c70000u,kSlots=0x00c74000u,kTags=0x00c74100u,kFree=0x00c74200u,kDb=0x00c21000u,kReader=0x00c22000u,kData=0x00c23000u,kSections=0x00c24000u,kKeys=0x00c25000u,kSectionText=0x00c26000u,kKeyText=0x00c26100u;
uint32_t hashText(const char*s){uint32_t h=0;for(;*s;++s)h=h*0x25u+static_cast<uint8_t>(*s);return h;}
void text(uint32_t p,const char*s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void seed(){
 std::memset(mem(kSelf),0xc3,0x100u);std::memset(mem(kPool),0,0x4000u);std::memset(mem(kSlots),0,0x100u);std::memset(mem(kTags),0,0x100u);std::memset(mem(kFree),0,0x100u);
 put32(kPool+4u,kSlots);put32(kPool+8u,kSlots+0x10u);put32(kPool+0x14u,kTags);put32(kPool+0x18u,kTags+0x10u);put32(kPool+0x20u,kFree);put32(kPool+0x24u,kFree);put32(kPool+0x28u,kFree+0x10u);put32(kPool+0x2cu,kFree+0x20u);for(uint32_t i=0;i<4u;++i)put32(kFree+4u*i,i);
 put32(kData_Ptr_HandleTables_t105,kPool);put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
 std::memset(mem(kDb),0,0x180u);std::memset(mem(kReader),0,0x20u);std::memset(mem(kData),0,0x20u);std::memset(mem(kSections),0,0x30u);std::memset(mem(kKeys),0,0x40u);
 text(kSection,"FILES_SIMVIEWER");text(kKey,"BASEDIR");text(kSectionText,"FILES_SIMVIEWER");text(kKeyText,"BASEDIR");
 put32(kCache,kDb);put32(kManagerSlot,1u);put32(kDb+0x150u,kReader);put32(kReader+4u,1u);put32(kReader+0xcu,kData);put32(kData+8u,kSections);put32(kData+0xcu,kKeys);put32(kData+0x10u,0u);put32(kData+0x14u,1u);put32(kSections,hashText("FILES_SIMVIEWER"));put32(kSections+4u,kSectionText);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();seed();const uint32_t sp=get(e.ctx,29u);
 (void)invoke<&Game_ConstructSimViewer_C04071>(e,guest,kEntry,gptr<void>(kSelf),3u,0x12345678u);
 GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());
 GA2T_CHECK(get32(kSelf+8u)==kV8&&get32(kSelf+0x24u)==kV24&&get32(kSelf+0x2cu)==kV2c);
 GA2T_CHECK(get32(kSelf+0x34u)==3u&&get32(kSelf+0x48u)==0x12345678u);
 GA2T_CHECK(get32(kSelf+0x4cu)==0u&&get32(kSelf+0x50u)==0u);
 GA2T_CHECK(get32(kPool+0x30u+3u*12u)==kSelf+0x1cu&&get32(kPool+0x30u+3u*12u+8u)==1u);
 GA2T_CHECK(get32(kReader+4u)==1u);
 GA2T_CHECK(get64(sp-0x20u)==pattern(16u)&&get64(sp-0x18u)==pattern(17u));
 GA2T_CHECK(get64(sp-0x10u)==pattern(18u)&&get64(sp-8u)==kReturn);
}
}
int runW625C04071(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})run(guest);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW625C04071);
}
GA2_END_DISC_NS
