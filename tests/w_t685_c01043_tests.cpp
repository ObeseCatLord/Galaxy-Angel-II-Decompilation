#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t162_support.h"
#include "w_t197_support.h"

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
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t slots[]={0x2bceac,0x2d93ac,0x2be9ac,0x2e742c,0x2da454};
constexpr uint32_t entry[]={0x13d8c0,0x13f898,0x13e470,0x13f4a8,0x1406c8};
constexpr uint32_t sections[]={0x2dd618,0x2fa078,0x2df218,0x3082e8,0x2fb3a8};
constexpr uint32_t altSections[]={0x2dd5e0,0x2f9d90,0x2df190,0x308000,0x2fb0c0};
constexpr uint32_t keys[]={0x2dd590,0x2fa050,0x2df1f0,0x3082c0,0x2fb380};
constexpr uint32_t loaderKeys[]={0x2dd590,0x2f9d90,0x2df190,0x308000,0x2fb0c0};
constexpr uint32_t c33a[]={0,0x2f9ef8,0,0x308168,0x2fb228}, c33b[]={0,0x2f9f00,0,0x308170,0x2fb230}, c33c[]={0,0x2f9da0,0,0x308010,0x2fb0d0};
constexpr uint32_t c38a[]={0,0x2fa030,0,0x3082a0,0x2fb360}, c38b[]={0,0x2fa038,0,0x3082a8,0x2fb368}, c38c[]={0,0x2f9da0,0,0x308010,0x2fb0d0};
void existingState(bool guest)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena(); env.prepare();
    constexpr uint32_t state=0x00970000u, object=0x00971000u;
    put32(slots[GA2_DISC],state);
    put32(state,object); put32(state+4u,0x12345678u); put32(state+8u,0xabcdef01u);
    invoke<&C01043>(env,guest,entry[GA2_DISC],gptr<void>(0u));
    GA2T_CHECK(get32(slots[GA2_DISC])==state);
    GA2T_CHECK(get32(state)==object&&get32(state+4u)==0x12345678u&&get32(state+8u)==0xabcdef01u);
    GA2T_CHECK(env.preserved());
}
void initialize(bool guest,uint32_t mode)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); t44idx::setupLibc(); t181test::seedDefaultHeap();
    strtodenv::seedDivisionTables();t157test::seedStdio();
    const uint32_t d=GA2_DISC,lk=loaderKeys[d];
    constexpr uint32_t dlAllocator=0xae0000u,dlBuffer=0xaf0000u;
    auto text=[](uint32_t a,const char *v){std::memcpy(mem(a),v,std::strlen(v)+1u);};
    constexpr uint32_t cacheChild=0xc20000u,cachePath=0xc40000u,cacheData=0xc30000u;
    const auto putText=[](uint32_t a,const std::string &v){std::memcpy(mem(a),v.c_str(),v.size()+1u);};
    text(sections[d]-0x20u,"index");text(sections[d]-0x18u,"index");text(sections[d],"MAIN");
    text(keys[d],"BASE");text(lk,"BASE");text(lk-8u,"A");text(lk+8u,"B");text(lk+16u,"C");
    if(GA2_FAMILY_IS(A))text(altSections[d],"ALT");
    else {text(c33a[d],"D");text(c33b[d],"E");text(c38a[d],"F");text(c38b[d],"G");}
    std::string contents;
    for(const char *sec:{"MAIN","A","B","C","D","E","F","G","ALT"}){
        contents+="["+std::string(sec)+"]\nBASE=item.zzz\n";
        for(unsigned j=0;j<8;j++) contents+="#"+std::to_string(j)+"=atlas.zzz\n";
    }
    put32(kData_NodeList_7fb700,0xbc001cu);put32(0xbc001cu,kData_NodeList_7fb700);text(0xbc0034u,"atlas");
 const uint32_t cache=kData_NamedTables;
 std::memset(mem(cache),0,0x140u);
 put32(cache,cacheChild);put32(cache+4u,cacheChild+0x100u);put32(cache+8u,cacheChild+0x200u);
 put32(cache+0x0cu,cacheData);put32(cache+0x10u,1u);put32(cache+0x24u,1u);
 put32(cacheChild,cachePath);put32(cacheChild+0x104u,1u);
 putText(cachePath,"index");putText(cacheData,contents);putText(cacheData+0x3000u,"index");
 put32(cacheChild+0x200u,cacheData+0x3000u);put32(cacheChild+0x204u,0u);
 put32(cacheChild+0x208u,static_cast<uint32_t>(contents.size()));put32(cacheChild+0x20cu,0u);
 constexpr uint32_t kPool=0xc00000u,kSlots=0xc02000u,kTags=0xc02100u,kFree=0xc02200u;
            std::memset(mem(kPool), 0, 0x4000u);
            put32(kPool + 4u, kSlots);
            put32(kPool + 8u, kSlots + 0x10u);
            put32(kPool + 0x14u, kTags);
            put32(kPool + 0x18u, kTags + 0x10u);
            put32(kPool + 0x20u, kFree);
            put32(kPool + 0x24u, kFree);
            put32(kPool + 0x28u, kFree + 0x10u);
            put32(kPool + 0x2cu, kFree + 0x20u);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kFree + 4u * i, i);
            put32(kData_Ptr_HandleTables_t105, kPool);
            put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);

constexpr uint32_t kSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
    for(auto addr:kSuffix[GA2_DISC]) text(addr,".other");
    put32(kData_Word_TextFd_t205,0xffffffffu);
    AxlFixedMemPool_Init(::ga2::gptr<void>(kData_Obj_DisplayListPool_t197),0xac0000,0x400,0x80);
    stubs().reset();
    using namespace t197test;
    constexpr uint32_t kRenderer=0xb40000u,kChunk=0xdc0000u;
    GA2T_CHECK(env.scope.runtime.registerFunction(kRoom,&roomHandler));
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kModes = 0x2da3c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kModes = 0x2f6bd8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kModes = 0x2dbf48u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModes = 0x304e58u;
#else
        constexpr uint32_t kModes = 0x2f7cd8u;
#endif
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t chunks = kData_Obj_Chunks_C04762;
            put32(chunks + 4u, kChunk);
            put32(chunks + 8u, 100u);
            put32(kChunk + 8u, kChunk + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer + o, stubAddress(1));
            put32(kRenderer + 0x20u, kRoom);
            put32(kRenderer + 0x3cu, stubAddress(2));
            put32(kRenderer + 0x40u, stubAddress(3));
            put32(kData_Word_7fd7f8_t118, 3u);
            for (uint32_t i = 0; i < 8u; ++i)
            {
                put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
                put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
                put32(kModes + 4u * i, i == 2u ? 0x12u : 2u + i);
            }

    stubs().results[2]={0x21u,0x13u,0x7u,0x5u};stubs().results[3]={0x11u};
    put32(kData_Ptr_DisplayListAlloc_t197,dlAllocator);
    put32(dlAllocator,0x1234abcdu); put32(dlAllocator+4u,stubAddress(0));
    stubs().results[0]={dlBuffer};
 constexpr uint32_t idxParts[]{0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
 constexpr uint32_t stringsParts[]{0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
 constexpr uint32_t partsPath=0x9e0000u;
 const std::string partFile="[BASE]\nBASEDIR=base\n[PARTS]\n#0=atlas.zzz\n#1=atlas.zzz\n";
 putText(idxParts[GA2_DISC],"parts");putText(cacheData+0x1800u,partFile);
 constexpr uint32_t slot=cacheChild+0x210u;
 put32(cacheChild+0x104u,2u);
 put32(slot,idxParts[GA2_DISC]);put32(slot+4u,0x1800u);
 put32(slot+8u,static_cast<uint32_t>(partFile.size()));put32(slot+12u,0u);
 put32(stringsParts[GA2_DISC],partsPath);put32(stringsParts[GA2_DISC]+4u,partsPath+0x10u);
 put32(stringsParts[GA2_DISC]+8u,partsPath+0x20u);
 putText(partsPath,"BASE");putText(partsPath+0x10u,"BASEDIR");putText(partsPath+0x20u,"PARTS");
 put32(kData_Word_FontRefs_t173,1u);
    constexpr uint32_t frameworkSlots[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    put32(frameworkSlots[GA2_DISC],0x9c0000u);put32(0x9c0024u,0x9c1000u);
    invoke<&C01043>(env,guest,entry[GA2_DISC],gptr<void>(mode));
    const uint32_t state=get32(slots[GA2_DISC]);
    GA2T_CHECK(state!=0u);
    if(state) {
        GA2T_CHECK(get32(state)!=0u);
        GA2T_CHECK(mode ? get32(state+4u)==0u : get32(state+4u)!=0u);
        GA2T_CHECK(get32(state+8u)!=0u);
        // Battle settings and normal settings use distinct primary panels on family B.
        constexpr uint32_t primary[]{0x2d44d8u,0x2f0b28u,0x2d5fd8u,0x2fec28u,0x2f1be8u};
        constexpr uint32_t battle[]{0u,0x2f0a38u,0u,0x2feb38u,0x2f1af8u};
        const uint32_t window=get32(state+8u);
        GA2T_CHECK(window && get32(window+0x18u)==((mode || GA2_FAMILY_IS(A))?primary[d]:battle[d]));
        GA2T_CHECK(window && get32(window+0x10u)==mode);
        if(mode==0u) GA2T_CHECK(get32(state+0xcu)==0u);
        else GA2T_CHECK(get32(state+0xcu)!=0u);
        GA2T_CHECK(get32(state+0x10u)!=0u);
    }
    GA2T_CHECK(env.preserved());
}
}}
namespace tests { int runW685C01043(){int before=::ga2test::counters().failures;
existingState(false);existingState(true);initialize(false,0u);initialize(true,0u);initialize(false,1u);initialize(true,1u);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW685C01043); }
GA2_END_DISC_NS
