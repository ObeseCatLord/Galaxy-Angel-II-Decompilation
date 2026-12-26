#include "ga2gen.h"
#include "w_t44_idx_env.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t185.h"
#include <cstring>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test; using ::ga2::gptr;
constexpr uint32_t self=0x980000,resources=0x990000,kDb=0xc21000;
constexpr uint32_t kPool=0xc70000,kSlots=0xc74000,kTags=0xc74100,kFree=0xc74200;
constexpr uint32_t slot[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t roots[]={0x7eb970,0x509490,0x7ed600,0x517d20,0x50a910};
constexpr uint32_t sections[]={0x2e5878,0x302f78,0x2e7518,0x3117b8,0x3043f8};
void run(bool guest){
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t44idx::setupLibc();
    std::memset(mem(self),0xa5,0x100);
    std::memset(mem(kPool),0,0x4000u);std::memset(mem(kSlots),0,0x100u);std::memset(mem(kTags),0,0x100u);std::memset(mem(kFree),0,0x100u);
 put32(kPool+4u,kSlots);put32(kPool+8u,kSlots+0x10u);put32(kPool+0x14u,kTags);put32(kPool+0x18u,kTags+0x10u);put32(kPool+0x20u,kFree);put32(kPool+0x24u,kFree);put32(kPool+0x28u,kFree+0x10u);put32(kPool+0x2cu,kFree+0x20u);for(uint32_t i=0;i<4u;++i)put32(kFree+4u*i,i);
 put32(kData_Ptr_HandleTables_t105,kPool);put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    constexpr uint32_t vtables[]={0x2d61d8,0x2f29f0,0x2d7d20,0x300c30,0x2f3ab0};
    constexpr uint32_t entries[]={0x1ef9f0,0x208e18,0x1f14a8,0x215440,0x209b78};
    constexpr uint32_t entry=entries[GA2_DISC], vt=vtables[GA2_DISC];
    constexpr uint32_t managers[]={0x2b6688,0x2d2b88,0x2b8188,0x2e0c08,0x2d3c08};
    put32(managers[GA2_DISC],0xae0000);
constexpr uint32_t kSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
    for(auto addr:kSuffix[GA2_DISC]) t44idx::putText(addr,".other");
    put32(slot[GA2_DISC],kDb);
    put32(roots[GA2_DISC],0x12349876);
    put32(kDb+0x150,t44idx::kReader);
    t44idx::putText(sections[GA2_DISC],"FILES");
    t44idx::buildTable({{"FILES",{{"#0","object.bad"}}}});
    invoke<&C03853>(e,guest,entry,gptr<void>(self),0xbadcafeu,gptr<void>(resources));
    GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn&&e.preserved());
    GA2T_CHECK(get32(self+8)==vt&&get32(self+0x24)==vt+0x40&&get32(self+0x2c)==vt+0x28);
    GA2T_CHECK(get64(self+0x50)==0&&get32(self+0x58)==0&&get32(self+0x5c)==0x3f800000);
    GA2T_CHECK(get32(self+0x70)==0xbadcafe&&get32(self+0x74)==0x41f00000&&get32(self+0x78)==1&&get32(self+0x7c)==0xffffffff);
    GA2T_CHECK(get32(self+0x80)==resources&&get32(self+0x84)==0&&get32(self+0x60)==0);
    GA2T_CHECK(get32(self+0x88)==0x12349876&&get32(slot[GA2_DISC])==kDb);
}
}
int runW640C03853(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW640C03853);
}
GA2_END_DISC_NS
