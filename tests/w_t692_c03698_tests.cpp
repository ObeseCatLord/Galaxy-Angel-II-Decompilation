#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t216.h"
#include "w_strtod_env.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t157_support.h"
#include <string>
#include <vector>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace t115test;
using ::ga2::load;
constexpr uint32_t kEntry[5]={0x1e5f48u,0x1fe628u,0x1e79f0u,0x208e60u,0x1ff208u};
constexpr uint32_t kFramework[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kGlobalValueTask[5]={0x7eb958u,0x509478u,0x7ed5e8u,0x517d08u,0x50a8f8u};
constexpr uint32_t kFields[10]={0x08u,0x14u,0x0cu,0x04u,0x10u,0x18u,0x20u,0x24u,0x1cu,GA2_DISC_IS(EIGOU_1)?0x34u:0x30u};
constexpr uint32_t kSelf=0x00960000u;
// C03293 forwards this value to C03285 as the object/list at self + 0x48.
constexpr uint32_t kGroup=0x00970000u;
constexpr uint32_t kFrameworkObject=0x009b0000u,kFrameworkElements=0x009b1000u;
constexpr uint32_t kDbSlot[5]={0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t kSection[5]={0x2e4650u,0x301d20u,0x2e62f0u,0x310390u,0x303150u};
constexpr uint32_t kKey[5]={0x2e4668u,0x301d38u,0x2e6308u,0x3103a8u,0x303168u};
constexpr uint32_t kListSection[5]={0x2e4670u,0x301d40u,0x2e6310u,0x3103b0u,0x303170u};
constexpr uint32_t kTextureNode=0x009a0000u;
constexpr uint32_t kTextureCount[5]={26u,26u,26u,30u,26u};
constexpr uint32_t kPools[5]={0x2b6690u,0x2d2b90u,0x2b8190u,0x2e0c10u,0x2d3c10u};
constexpr uint32_t kManagerSlots[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kSceneKeySlots[5]={0x002bcf94u,0x002d94acu,0x002beab0u,0x002e754cu,0x002da550u};
constexpr uint32_t kSceneFiles[5]={0x002dec60u,0x002fb978u,0x002e0908u,0x00309d28u,0x002fcd90u};
constexpr uint32_t kSceneSuffix[5][5]={
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr uint32_t kSceneTextureNode=0x009a0100u;
void putText(uint32_t p,const char *s){std::memcpy(mem(p),s,std::strlen(s)+1u);}
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<96u;i++){char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s.push_back(c);}return s;}
void seedAdvTextureFixture(){
    // C00191 splits every supplied path before looking up the real Axl list.
    // Keep separate nodes for the main particle table, scene/menu and event
    // textures so nested loads cannot change the main count assertions.
    constexpr uint32_t eventTexture=0x009a0200u;
    const uint32_t head=kData_NodeList_7fb700;
    const uint32_t nodes[]={kTextureNode,kSceneTextureNode,eventTexture};
    const char *names[]={"particle","tile","eventtex"};
    for(unsigned i=0;i<3u;++i){
      std::memset(mem(nodes[i]),0,0x60u);
      putText(nodes[i]+0x34u,names[i]);
      put16(nodes[i]+0x54u,32u);put16(nodes[i]+0x56u,16u);
      put32(nodes[i]+0x1cu,i==2u?head:nodes[i+1u]+0x1cu);
      put32(nodes[i]+0x20u,i==0u?head:nodes[i-1u]+0x1cu);
    }
    put32(head,kTextureNode+0x1cu);put32(head+4u,eventTexture+0x1cu);
    put32(kTextureNode+0x18u,0u);put32(kSceneTextureNode+0x18u,4u);
    t44idx::setupLibc();strtodenv::seedDivisionTables();
    // C01508, reached through C01513, opens this named index and resolves its BASE/PARTS/PATHS keys.
    // Keep that real CIdxRead input separate from C03285's in-memory texture IDX table.
    t157test::seedStdio();
    constexpr uint32_t child=0x00a20000u,data=0x00a30000u,path=0x00a40000u;
    const char *labels[]={"BASE","BASEDIR","PARTS","PATHS"};
    for(unsigned i=0;i<4u;++i){put32(kSceneKeySlots[GA2_DISC]+4u*i,0x00ab0000u+16u*i);putText(0x00ab0000u+16u*i,labels[i]);}
    constexpr uint32_t partsPath[5]={0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
    constexpr uint32_t partsKeys[5]={0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
    const uint32_t pk=partsKeys[GA2_DISC];
    put32(pk,0xab0040u);put32(pk+4u,0xab0050u);put32(pk+8u,0xab0060u);
    putText(0xab0040u,"BASE");putText(0xab0050u,"BASEDIR");putText(0xab0060u,"PARTS");
    for(uint32_t addr:kSceneSuffix[GA2_DISC])putText(addr,".other");
    putText(kSceneFiles[GA2_DISC],"index");
    putText(partsPath[GA2_DISC],"scene.idx");putText(partsPath[GA2_DISC]+0x18u,"MSG%d");
    const std::string menuContents="[BASE]\nBASEDIR=synthetic/\n[PARTS]\n#0=missing.bad\n#3=missing.bad\n#4=missing.bad\n[PATHS]\n#0=tile\n#1=tile\n";
    const std::string sceneContents="[BASE]\nBASEDIR=synthetic/\n[PARTS]\n#0=tile\n#1=tile\n[MSG0]\n#0=\n";
    const uint32_t cache=kData_NamedTables;std::memset(mem(cache),0,0x140u);
    std::memset(mem(child),0,0x240u);std::memset(mem(data),0,0x1000u);
    put32(cache,child);put32(cache+4u,child+0x100u);put32(cache+8u,child+0x200u);put32(cache+0x0cu,data);put32(cache+0x10u,1u);put32(cache+0x24u,1u);
    put32(kData_Hook_PathLoad_t216,0u);
    put32(child,path);put32(child+0x104u,2u);putText(path,"index");
    putText(data+0x400u,"index");putText(data+0x500u,"scene.idx");
    put32(child+0x200u,data+0x400u);put32(child+0x204u,0u);put32(child+0x208u,static_cast<uint32_t>(menuContents.size()));put32(child+0x20cu,0u);putText(data,menuContents.c_str());
    put32(child+0x210u,data+0x500u);put32(child+0x214u,0x800u);put32(child+0x218u,static_cast<uint32_t>(sceneContents.size()));put32(child+0x21cu,0u);putText(data+0x800u,sceneContents.c_str());
    put32(kData_Word_TextFd_t205,0xffffffffu);

    // Some section/key strings live in writable disc data. Seed them
    // explicitly before constructing the reader; empty names alias sections.
    putText(kSection[GA2_DISC],"PTEX");
    putText(kKey[GA2_DISC],"BASE");
    putText(kListSection[GA2_DISC],"PLIST");
    std::vector<t44idx::Entry> rows{{"BASE",""}};
    for(uint32_t i=0;i<kTextureCount[GA2_DISC];++i) rows.push_back({"#"+std::to_string(i),"particle"});
    std::vector<t44idx::Entry> list{{"BASE",""}};
    for(uint32_t i=0;i<(GA2_DISC==3u?6u:4u);++i)list.push_back({"#"+std::to_string(i),"missing.bad"});
    std::vector<t44idx::Section> sections;
    sections.push_back({"PTEX",rows});
    sections.push_back({"PLIST",list});
    constexpr uint32_t sec[][5]={
      {0x2e4af8u,0x3021c8u,0x2e6798u,0x310940u,0x3035f8u},
      {0x2e4ac0u,0x302190u,0x2e6760u,0x310908u,0x3035c0u},
      {0x2e5098u,0x302760u,0x2e6d38u,0x310ed8u,0x303b90u},
      {0x2e5120u,0x3027f0u,0x2e6dc0u,0x310f70u,0x303c20u},
      {0x2e5140u,0x302810u,0x2e6de0u,0x310f90u,0x303c40u},
      {0x2e51a0u,0x302870u,0x2e6e40u,0x310ff0u,0x303ca0u}};
    const char *sectionNames[]={"ADV0","GUIDE","FACE","EVENT","ETEX","BURST"};
    for(unsigned n=0;n<6u;++n){
      const uint32_t a=sec[n][GA2_DISC];
      putText(a,sectionNames[n]);
      if(n!=4u) putText(a+((n==0u||n==3u)?0x18u:0x10u),"BASE");
      std::vector<t44idx::Entry> e{{"BASE",""}};
      const uint32_t count=n==5u?17u:(n==3u?3u:(n==4u||n==2u?1u:(n==0u?2u:3u)));
      for(uint32_t i=0;i<count;++i)
        e.push_back({"#"+std::to_string(i),(n==4u||(n==5u&&i>=3u))?"eventtex":"missing.bad"});
      sections.push_back({sectionNames[n],e});
    }
    constexpr uint32_t direct[][5]={
      {0x2e5228u,0x3028f8u,0x2e6ec8u,0x311078u,0x303d28u},
      {0x2e6498u,0x303c28u,0x2e8138u,0x312488u,0x3050b8u},
      {0x2e64b8u,0x303c48u,0x2e8158u,0x3124a8u,0x3050d8u}};
    const char *dn[]={"MODEL","THUMB","TMODEL"};
    putText(direct[1][GA2_DISC]+0x18u,"BASE");
    for(unsigned n=0;n<3u;++n){
      putText(direct[n][GA2_DISC],dn[n]);
      std::vector<t44idx::Entry> e{{"BASE",""}};
      for(uint32_t i=0;i<(n==1u?10u:2u);++i)
        e.push_back({"#"+std::to_string(i),n==1u?"eventtex":"missing.bad"});
      sections.push_back({dn[n],e});
    }
    t44idx::buildTable(sections);
    constexpr uint32_t db=0x00982000u, arr0=0xac0000u, arr1=0xac2000u;
    std::memset(mem(db),0,0x200u);
    std::memset(mem(arr0),0,0x1400u);std::memset(mem(arr1),0,0x1400u);
    const uint32_t count=(GA2_DISC==0u||GA2_DISC==2u)?100u:128u;
    put32(db+0x78u,arr0);put32(db+0x7cu,arr0+count*0x28u);
    put32(db+0xb0u,arr1);put32(db+0xb4u,arr1+count*0x28u);
    put32(kDbSlot[GA2_DISC],db);put32(db+0x150u,t44idx::kReader);
    put32(kManagerSlots[GA2_DISC],kGroup);
    AxlFixedMemPool_Init(::ga2::gptr<void>(kPools[GA2_DISC]),0x00983000u,0x400u,0x80u);
    // C03285 uses Common_AllocSortedNode and C00581 with this list object.
    put32(kGroup,kGroup);put32(kGroup+4u,kGroup);
}

void runOne(bool guest, uint32_t mode)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t181test::seedDefaultHeap();
    // C03698 copies this global into the scene companion slot.
    put32(kGlobalValueTask[GA2_DISC],0x009b2000u);
    put32(kData_Word_FontRefs_t173,1u);
    put32(kData_Ptr_HandleTables_t105,0u);
    std::memset(mem(kSelf),0,0x40u);
    std::memset(mem(kFrameworkObject),0,0x100u);
    std::memset(mem(kFrameworkElements),0,0x100u);
    put32(kFrameworkObject+0x24u,kFrameworkElements);
    put32(kFramework[GA2_DISC],kFrameworkObject);
    seedAdvTextureFixture();
    const uint32_t sp=get(env.ctx,29u);
    invoke<&C03698>(env,guest,kEntry[GA2_DISC],::ga2::gptr<void>(kSelf),kGroup,mode);
    for(uint32_t off:kFields) GA2T_CHECK(load<uint32_t>(kSelf+off)!=0u);
    GA2T_CHECK(load<uint32_t>(kFramework[GA2_DISC])!=0u);
    const uint32_t tables=load<uint32_t>(kData_Ptr_HandleTables_t105);
    const uint32_t handle=load<uint32_t>(kSelf+0x28u);
    const uint32_t menu=tables?HandleTable_GetValue(::ga2::gptr<void>(tables),handle):0u;
    GA2T_CHECK(menu!=0u);
    if(menu){
      GA2T_CHECK(load<uint32_t>(menu+0x30u)==handle);
      GA2T_CHECK(load<uint32_t>(menu+0x48u)==kGroup);
      GA2T_CHECK(load<uint32_t>(menu+0x4cu)==kFrameworkElements);
    }
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(load<uint32_t>(kSelf+0x38u)==load<uint32_t>(kGlobalValueTask[GA2_DISC]));
    GA2T_CHECK(load<uint32_t>(kSelf+0x30u)!=0u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x30u)!=load<uint32_t>(kSelf+0x2cu));
#else
    GA2T_CHECK(load<uint32_t>(kSelf+0x34u)==load<uint32_t>(kGlobalValueTask[GA2_DISC]));
#endif
    // C03677 is the tenth task, adjacent to the scene handle (Eigou 1 PC 208fc8).
    const uint32_t taskHandle=load<uint32_t>(kSelf+kFields[9]);
    const uint32_t task=tables?HandleTable_GetValue(::ga2::gptr<void>(tables),taskHandle):0u;
    GA2T_CHECK(task!=0u);
    if(task) {
        GA2T_CHECK(load<uint32_t>(task+0x30u)==taskHandle);
        GA2T_CHECK(load<uint32_t>(task+0x48u)==kGroup);
    }
    GA2T_CHECK(load<uint32_t>(kTextureNode+0x18u)==kTextureCount[GA2_DISC]);
    GA2T_CHECK(load<uint32_t>(kSceneTextureNode+0x18u)==(GA2_DISC==3u?10u:8u));
    const uint32_t sceneHandle=load<uint32_t>(kSelf+(GA2_DISC==3u?0x30u:0x2cu));
    const uint32_t scene=tables?HandleTable_GetValue(::ga2::gptr<void>(tables),sceneHandle):0u;
    GA2T_CHECK(scene!=0u);
    if(scene){
      const uint32_t off=(GA2_DISC==0u||GA2_DISC==2u)?0x5cu:0x60u;
      GA2T_CHECK(load<uint32_t>(scene+off)==kSceneTextureNode);
      GA2T_CHECK(load<uint32_t>(scene+off+4u)==kSceneTextureNode);
    }
    GA2T_CHECK(get(env.ctx,29u)==sp&&get(env.ctx,31u)==kReturn&&env.preserved());
}
}}
namespace tests {
int runW692C03698()
{
    const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_2)
    for(uint32_t mode:{0u,1u,5u}) { runOne(false,mode); runOne(true,mode); }
#else
    runOne(false,0u); runOne(true,0u);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW692C03698);
}
GA2_END_DISC_NS
