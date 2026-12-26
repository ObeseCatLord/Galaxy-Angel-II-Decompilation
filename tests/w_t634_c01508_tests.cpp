#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include <cstring>
#include <string>

#include "ga2/data_addr_wave_t197.h"
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u,kManager=0x00970000u,kEntry=GA2_DISC_IS(ZETTAI)?0x00157ea0u:GA2_DISC_IS(MUGEN_1)?0x0015e2f0u:GA2_DISC_IS(MUGEN_2)?0x00159938u:GA2_DISC_IS(EIGOU_1)?0x00160350u:0x0015ed20u;
void run(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t181test::seedDefaultHeap();
 constexpr uint32_t keySlots[]{0x002bcf94u,0x002d94acu,0x002beab0u,0x002e754cu,0x002da550u};
 const uint32_t d=GA2_DISC;
    t157test::seedStdio();
    constexpr uint32_t child=0xa20000,data=0xa30000,path=0xa40000;
    const auto text=[](uint32_t at,const char *s){std::memcpy(mem(at),s,std::strlen(s)+1);};
    const uint32_t cache=kData_NamedTables;
    std::memset(mem(cache),0,0x140);
    put32(cache,child); put32(child,path); put32(cache+0x10,1);
    put32(cache+4,child+0x100); put32(cache+8,child+0x200);
    put32(cache+0xc,data); put32(cache+0x24,1); put32(child+0x104,1);
    constexpr uint32_t files[]={0x2dec60,0x2fb978,0x2e0908,0x309d28,0x2fcd90};
    const char *labels[]={"MAIN","BASE","PARTS","PATHS"};
    for(unsigned i=0;i<4;++i){
        put32(keySlots[d]+4*i,0xab0000+16*i);
        text(0xab0000+16*i,labels[i]);
    }
    text(files[d],"index");
    const std::string contents="[MAIN]\nBASE=synthetic/\n[PARTS]\n#7=missing.bad\n[PATHS]\n#0=tile\n#1=tile\n";
    text(data,contents.c_str());
    text(path,"index"); text(data+0x400,"index");
    put32(child+0x200,data+0x400); put32(child+0x204,0);
    put32(child+0x208,static_cast<uint32_t>(contents.size())); put32(child+0x20c,0);
constexpr uint32_t kSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
    for(auto addr:kSuffix[GA2_DISC]) text(addr,".other");
    put32(kData_Word_TextFd_t205,0xffffffffu);
    constexpr uint32_t texture=0xa60000;
    put32(kData_NodeList_7fb700,texture+0x1c); put32(texture+0x1c,kData_NodeList_7fb700);
    t44idx::putText(texture+0x34,"tile"); put32(texture+0x18,4);
 std::memset(mem(kSelf),0,0x78u);put32(kSelf+0x48u,kManager);put32(kManager,kManager);put32(kManager+4u,kManager);
    constexpr uint32_t managers[]={0x2b6688,0x2d2b88,0x2b8188,0x2e0c08,0x2d3c08};
    put32(managers[GA2_DISC],0xae0000);

 invoke<&C01508>(e,guest,kEntry,gptr<void>(kSelf),int64_t(7));
 GA2T_CHECK(get32(kSelf+0x50u)==0u&&get32(kSelf+0x70u)==0u);
 for(uint32_t i=0;i<4u;++i)GA2T_CHECK(get32(kSelf+0x54u+4u*i)==0u);
 GA2T_CHECK(get32(kSelf+0x64u)==texture&&get32(kSelf+0x68u)==texture&&get32(texture+0x18)==6u);
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);
 for(unsigned i=0;i<8u;++i)GA2T_CHECK(get64(kStack-0x70u+0x20u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(kStack-0x10u)==kReturn&&e.preserved());
}
}
int runW634C01508(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW634C01508);
}
GA2_END_DISC_NS
