#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr; using ::ga2::types::CIdxRead;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x1fef60u,kCache=0x2d4820u,kSection=0x2e60e8u,kKey=0x2e60f8u,kManagerSlot=0x2b6688u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry=0x218600u,kCache=0x2f0e70u,kSection=0x303878u,kKey=0x303888u,kManagerSlot=0x2d2b88u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x200a08u,kCache=0x2d6320u,kSection=0x2e7d88u,kKey=0x2e7d98u,kManagerSlot=0x2b8188u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry=0x225200u,kCache=0x2ff000u,kSection=0x3120c0u,kKey=0x3120d0u,kManagerSlot=0x2e0c08u;
#else
constexpr uint32_t kEntry=0x219670u,kCache=0x2f1f30u,kSection=0x304d00u,kKey=0x304d10u,kManagerSlot=0x2d3c08u;
#endif
constexpr uint32_t kSelf=0x00c20000u,kDb=0x00c21000u,kReader=0x00c22000u,kData=0x00c23000u,kSections=0x00c24000u,kKeys=0x00c25000u;
constexpr uint32_t kSectionText=0x00c26000u,kKeyText=0x00c26100u,kIndexKey=0x00c26200u,kPrefix=0x00c26300u,kPath=0x00c26400u;
uint32_t hashText(const char*s){uint32_t h=0;for(;*s;++s)h=h*0x25u+static_cast<uint8_t>(*s);return h;}
void textAt(uint32_t p,const char*s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void seed(bool sectionFound){installArena();std::memset(mem(kSelf),0,0x60u);std::memset(mem(kDb),0,0x180u);std::memset(mem(kReader),0,0x20u);std::memset(mem(kData),0,0x20u);std::memset(mem(kSections),0,0x30u);std::memset(mem(kKeys),0,0x40u);
    textAt(kSection,"FILES_SIMVIEWER");textAt(kKey,"BASEDIR");textAt(kSectionText,"FILES_SIMVIEWER");textAt(kKeyText,"BASEDIR");textAt(kIndexKey,"#0");textAt(kPrefix,"folder/");textAt(kPath,"asset.invalid");
    put32(kCache,kDb);put32(kManagerSlot,1u);put32(kDb+0x150u,kReader);put32(kReader+4u,1u);put32(kReader+0xcu,kData);put32(kData+8u,kSections);put32(kData+0xcu,kKeys);put32(kData+0x10u,sectionFound?1u:0u);put32(kData+0x14u,2u);
    put32(kSections,hashText("FILES_SIMVIEWER"));put32(kSections+4u,kSectionText);put32(kSections+8u,0u);
    put32(kKeys,hashText("BASEDIR"));put32(kKeys+4u,0xffffffffu);put32(kKeys+8u,kKeyText);put32(kKeys+0xcu,kPrefix);
    put32(kKeys+0x14u,hashText("#0"));put32(kKeys+0x18u,0u);put32(kKeys+0x1cu,kIndexKey);put32(kKeys+0x20u,kPath);
    put32(kSelf+0x48u,0u);put32(kSelf+0x4cu,0xdeadbeefu);put32(kSelf+0x50u,0xa5a5a5a5u);
}
void run(bool guest,bool sectionFound){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();seed(sectionFound);textAt(kSection,"FILES_SIMVIEWER");textAt(kKey,"BASEDIR");const uint32_t sp=get(e.ctx,29u);
    (void)invoke<&C04069>(e,guest,kEntry,gptr<void>(kSelf));GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());
    GA2T_CHECK(get32(kSelf+0x50u)==0u);
    GA2T_CHECK(get32(kSelf+0x4cu)==(sectionFound?0u:0xdeadbeefu));
    GA2T_CHECK(get32(kReader+4u)==(sectionFound?3u:1u));GA2T_CHECK(get32(kReader+8u)==(sectionFound?0u:0u));
    GA2T_CHECK(get64(sp-0x20u)==pattern(16u)&&get64(sp-0x18u)==pattern(17u));
    GA2T_CHECK(get64(sp-0x10u)==pattern(18u)&&get64(sp-8u)==kReturn);
}
}
int runW620C04069(){const int before=counters().failures;for(bool guest:{false,true}){run(guest,true);run(guest,false);}return counters().failures-before;}
GA2T_REGISTER(runW620C04069);
}
GA2_END_DISC_NS
#endif
