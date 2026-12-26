#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t44_idx_env.h"
#include <cstring>

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void checkCase(bool guest,int scenario)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    seedHeap(kData_Heap_Default,0xa00000u,0x40000u);
    t44idx::setupLibc();
 strtodenv::seedDivisionTables();t157test::seedStdio();
 constexpr uint32_t cacheChild=0x00c20000u,cachePath=0x00c40000u,cacheData=0x00c30000u;
 auto putText=[](uint32_t a,const std::string &v){std::memcpy(mem(a),v.c_str(),v.size()+1u);};
 putText(0x3083f8u,"index");putText(0x308400u,"index");putText(0x308418u,"MAIN");
 putText(0x3083b8u,"BASE");putText(0x308420u,"P%d");putText(0x308428u,"R%d");
 putText(0x308438u,"A");putText(0x308440u,"B");putText(0x308448u,"TRACK");putText(0x308450u,"RATE");
 putText(0x308458u,"FIRST");putText(0x308468u,"SECOND");putText(0x308478u,"scene");putText(0x308490u,"NAMES");
 const std::string contents="[MAIN]\nBASE=dir/\nP0=item.zzz\nP1=item.zzz\nR0=atlas.any\nR1=atlas.any\nR2=atlas.any\nA=atlas.any\nB=atlas.any\nTRACK=-1\nRATE=200\n[FIRST]\n#0=12\n#1=atlas.any\n[SECOND]\n#0=13\n#1=atlas.any\n";
  const uint32_t cache=kData_NamedTables;
 std::memset(mem(cache),0,0x140u);
 put32(cache,cacheChild);put32(cache+4u,cacheChild+0x100u);put32(cache+8u,cacheChild+0x200u);
 put32(cache+0x0cu,cacheData);put32(cache+0x10u,1u);put32(cache+0x24u,1u);
 put32(cacheChild,cachePath);put32(cacheChild+0x104u,1u);
 putText(cachePath,"index");putText(cacheData,contents);putText(cacheData+0x400u,"index");
 put32(cacheChild+0x200u,cacheData+0x400u);put32(cacheChild+0x204u,0u);
 put32(cacheChild+0x208u,static_cast<uint32_t>(contents.size()));put32(cacheChild+0x20cu,0u);
 const std::string parts="[NAMES]\n#0=first\n#1=entry\n";
 putText(cacheData+0x800u,parts);put32(cacheChild+0x104u,2u);
 put32(cacheChild+0x210u,0x308478u);put32(cacheChild+0x214u,0x800u);
 put32(cacheChild+0x218u,static_cast<uint32_t>(parts.size()));put32(cacheChild+0x21cu,0u);
 put32(kData_NodeList_7fb700,0x009a001cu);put32(0x009a001cu,kData_NodeList_7fb700);
 putText(0x009a0034u,"atlas");put32(0x009a0018u,0u);
 constexpr uint32_t idxParts[]{0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
 constexpr uint32_t stringsParts[]{0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
 constexpr uint32_t partsPath=0x9e0000u;
 const std::string partFile="[BASE]\nBASEDIR=base\n[PARTS]\n#0=atlas.zzz\n#1=atlas.zzz\n";
 putText(idxParts[GA2_DISC],"parts");putText(cacheData+0x1800u,partFile);
 constexpr uint32_t slot=cacheChild+0x220u;
 put32(cacheChild+0x104u,3u);
 put32(slot,idxParts[GA2_DISC]);put32(slot+4u,0x1800u);
 put32(slot+8u,static_cast<uint32_t>(partFile.size()));put32(slot+12u,0u);
 // Common_FindNamedEntry binary-searches the named-file records; reorder names lexically: index, parts, scene.
 put32(cacheChild+0x210u,idxParts[GA2_DISC]);put32(cacheChild+0x214u,0x1800u);
 put32(cacheChild+0x218u,static_cast<uint32_t>(partFile.size()));put32(cacheChild+0x21cu,0u);
 put32(cacheChild+0x220u,0x308478u);put32(cacheChild+0x224u,0x800u);
 put32(cacheChild+0x228u,static_cast<uint32_t>(parts.size()));put32(cacheChild+0x22cu,0u);
 put32(stringsParts[GA2_DISC],partsPath);put32(stringsParts[GA2_DISC]+4u,partsPath+0x10u);
 put32(stringsParts[GA2_DISC]+8u,partsPath+0x20u);
 putText(partsPath,"BASE");putText(partsPath+0x10u,"BASEDIR");putText(partsPath+0x20u,"PARTS");
 put32(kData_Word_FontRefs_t173,1u);
 put32(0x2fe2e4u,0x009c0000u);put32(0x009c0024u,0x009c1000u);
 put32(kData_Word_TextFd_t205,0xffffffffu);put32(kData_Word_FontRefs_t173,1u);
 for(uint32_t a:{0x304e38u,0x304e40u,0x304d70u,0x304d90u,0x304d98u})putText(a,".other");
    constexpr uint32_t s=0x970000u,mgr=0x971000u,bgm=0x980000u;
    put32(s+4u,mgr); put32(0x2e0c08u,mgr);put32(0x2e0e70u,bgm);
    put32(s+12u,scenario==2);
    put32(s+0xd4u,scenario==0?0xffffffffu:1u);
    put32(bgm+0xd8a4u,17u);
    const uint32_t sp=get(e.ctx,29u);
    invoke<&C01108>(e,guest,0x142b60u,gptr<void>(s));
    GA2T_CHECK(get(e.ctx,29u)==sp && e.preserved());
    if(scenario==2){
        GA2T_CHECK(get32(s+0xb78u)==1u && get32(s+0xa0u)==1u);
        GA2T_CHECK(get32(s+0xb60u)!=0u);
    }else{
        GA2T_CHECK(get32(bgm+0xd8a4u)==(scenario?0xffffffffu:17u));
        GA2T_CHECK(get32(s+0x14u)==0u && get32(s+0x18u)==0u);
        GA2T_CHECK(get64(sp-32u)==pattern(16u) && get64(sp-24u)==pattern(17u));
        GA2T_CHECK(get64(sp-16u)==kReturn);
    }
}
}
int runW714C01108(){
    const int before=counters().failures;
    for(bool guest:{false,true})for(int scenario=0;scenario<3;++scenario)checkCase(guest,scenario);
    return counters().failures-before;
}
GA2T_REGISTER(runW714C01108);
}
GA2_END_DISC_NS
#endif
