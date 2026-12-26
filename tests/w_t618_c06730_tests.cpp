#include "ga2gen.h"
#include "ga2/data_addr_wave_t239.h"
#include "ga2/types/CIdxRead.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr; using ::ga2::types::CIdxRead;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry=0x13ec70u,kSection=0x2dd5e0u,kKey=0x2dd590u,kManagerSlot=0x2b6688u;
#else
constexpr uint32_t kEntry=0x13f820u,kSection=0x2df1e0u,kKey=0x2df190u,kManagerSlot=0x2b8188u;
#endif
constexpr uint32_t kSelf=0x00c20000u,kReader=0x00c21000u,kData=0x00c22000u,kSections=0x00c23000u,kKeys=0x00c24000u;
constexpr uint32_t kSectionText=0x00c25000u,kKeyText=0x00c25100u,kIndexKey=0x00c25200u,kKeyValue=0x00c25300u,kIndexValue=0x00c25400u;
uint32_t hashText(const char*s){uint32_t h=0;for(;*s;++s)h=h*0x25u+static_cast<uint8_t>(*s);return h;}
void textAt(uint32_t p,const char*s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
void seed(){installArena();std::memset(mem(kSelf),0,0x50u);std::memset(mem(kReader),0,0x20u);std::memset(mem(kData),0,0x20u);std::memset(mem(kSections),0,0x30u);std::memset(mem(kKeys),0,0x40u);
    textAt(kSection,"MAT2");textAt(kKey,"BASEDIR");textAt(kSectionText,"MAT2");textAt(kKeyText,"BASEDIR");textAt(kIndexKey,"#0");textAt(kKeyValue,"folder/");textAt(kIndexValue,"item.unsupported");
    put32(kReader+4u,1u);put32(kReader+0xcu,kData);put32(kData+8u,kSections);put32(kData+0xcu,kKeys);put32(kData+0x10u,1u);put32(kData+0x14u,2u);
    put32(kSections,hashText("MAT2"));put32(kSections+4u,kSectionText);put32(kSections+8u,0u);
    put32(kKeys,hashText("BASEDIR"));put32(kKeys+4u,0xffffffffu);put32(kKeys+8u,kKeyText);put32(kKeys+0xcu,kKeyValue);
    put32(kKeys+0x14u,hashText("#0"));put32(kKeys+0x18u,0u);put32(kKeys+0x1cu,kIndexKey);put32(kKeys+0x20u,kIndexValue);
    put32(kSelf+0x20u,0u);put32(kManagerSlot,1u);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();seed();textAt(kSection,"MAT2");textAt(kKey,"BASEDIR");set(e.ctx,8u,0x76543210u);
    const uint32_t sp=get(e.ctx,29u);(void)invoke<&C06730>(e,guest,kEntry,gptr<void>(kSelf),0u,0x11223344u,gptr<CIdxRead>(kReader));
    GA2T_CHECK(get(e.ctx,29u)==sp&&e.preserved());GA2T_CHECK(get32(kSelf+4u)==0x11223344u && get32(kSelf+0x20u)==0u);
    GA2T_CHECK(get32(kSelf+0x10u)==0x76543210u&&get32(kSelf+0x18u)==kData_Vtbl_ConfigWin2_t239);
    for(uint32_t off:{0u,8u,0xcu,0x14u,0x1cu})GA2T_CHECK(get32(kSelf+off)==0u);
    GA2T_CHECK(get32(kSelf+0x24u)==0u);for(uint32_t i=0;i<5u;++i)GA2T_CHECK(get32(kSelf+0x28u+4u*i)==0u);
    GA2T_CHECK(get32(kReader+4u)==1u&&get32(kReader+8u)==0u);
    GA2T_CHECK(get64(sp-0x30u)==pattern(16u)&&get64(sp-0x28u)==pattern(17u)&&get64(sp-0x20u)==pattern(18u));
    GA2T_CHECK(get64(sp-0x18u)==pattern(19u)&&get64(sp-0x10u)==pattern(20u));
    GA2T_CHECK(get64(sp-8u)==kReturn);
}
}
int runW618C06730(){const int before=counters().failures;run(false);run(true);return counters().failures-before;}
GA2T_REGISTER(runW618C06730);
}
GA2_END_DISC_NS
#endif
