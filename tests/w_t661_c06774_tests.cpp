#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t kObject=0x00960000u,kManager=0x00961000u,kIds=0x00962000u,kVariants=0x00962100u;
constexpr uint32_t kNodeBase=0x00970000u,kNamedChild=0x00978000u,kNamedPath=0x00979000u,kNamedData=0x0097a000u;
#if GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry=0x00158110u;
constexpr uint32_t kIndexPath=0x002e08c0u,kSectionBase=0x002bea9cu,kFormat=0x002e08b0u;
constexpr uint32_t kPrefix=0x002bea98u,kAltKey=0x002beaacu,kGroupHeart=0x002beaa8u,kGroupPlain=0x002beaa4u;
#else
constexpr uint32_t kEntry=0x00156678u;
constexpr uint32_t kIndexPath=0x002dec18u,kSectionBase=0x002bcf80u,kFormat=0x002dec08u;
constexpr uint32_t kPrefix=0x002bcf7cu,kAltKey=0x002bcf90u,kGroupHeart=0x002bcf8cu,kGroupPlain=0x002bcf88u;
#endif
constexpr uint32_t kNamedTables=kData_NamedTables;
constexpr uint32_t kC00546Manager[5]={0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
std::string textAt(uint32_t p){std::string s;for(uint32_t i=0;i<128u;++i){const char c=static_cast<char>(load<uint8_t>(p+i));if(!c)break;s.push_back(c);}return s;}
void addSection(std::string &out,const std::string &name,const std::vector<std::string> &values,
                const std::string &extraKey={},const std::string &extraValue={}){
 out+="["+name+"]\n";for(uint32_t i=0;i<values.size();++i)out+="#"+std::to_string(i)+"="+values[i]+"\n";
 if(!extraKey.empty())out+=extraKey+"="+extraValue+"\n";
}
void seedNamedIdx(bool cached){
 strtodenv::seedDivisionTables();
 std::strcpy(reinterpret_cast<char*>(mem(kIndexPath)),"groups.idx");
 std::strcpy(reinterpret_cast<char*>(mem(kFormat)),"G%d_%d");
 const char *names[]={"dir/","COMMON","HEART","PLAIN","BONUS","ALT"};
 for(uint32_t i=0;i<6;++i){
   const uint32_t str=0x9d0000u+i*0x20u;
   std::strcpy(reinterpret_cast<char*>(mem(str)),names[i]);put32(kPrefix+4u*i,str);
 }
 const std::string file=textAt(kIndexPath),common=textAt(load<uint32_t>(kSectionBase));
 const std::string heart=textAt(load<uint32_t>(kSectionBase+4u));
 const std::string groupH=textAt(load<uint32_t>(kGroupHeart)),groupP=textAt(load<uint32_t>(kGroupPlain));
 const std::string alt=textAt(load<uint32_t>(kAltKey));
 const std::string format=textAt(kFormat);
 std::string contents;
 addSection(contents,common,{"/synthetic/base0.agi","/synthetic/base1.agi"});
 addSection(contents,heart,{"/synthetic/heart0.agi","/synthetic/heart1.agi","/synthetic/heart2.agi","/synthetic/heart3.agi","/synthetic/heart4.agi"});
 // A cached texture creates a non-null group with no matching child keys.
 if(cached){
  addSection(contents,groupP,{"unused","unused","base0.bin"});
  addSection(contents,groupH,{"unused","unused","base0.bin"});
 } else {
 addSection(contents,groupP,{"/synthetic/plain0.unsupported","/synthetic/plain1.unsupported"});
 addSection(contents,groupH,{"/synthetic/heartGroup0.unsupported","/synthetic/heartGroup1.unsupported"});
 }
 for(int32_t id:{7,9})for(int32_t variant=0;variant<4;++variant){
  char section[96];std::snprintf(section,sizeof(section),format.c_str(),id,variant);
  addSection(contents,section,{"/synthetic/tex0.agi","/synthetic/tex1.agi","/synthetic/tex2.agi","/synthetic/tex3.agi"},alt,"/synthetic/tex4.agi");
 }
 std::memset(mem(kNamedTables),0,0x140u);
 put32(kNamedTables,kNamedChild);put32(kNamedTables+4u,kNamedChild+0x100u);put32(kNamedTables+8u,kNamedChild+0x200u);
 put32(kNamedTables+0x0cu,kNamedData);put32(kNamedTables+0x10u,1u);put32(kNamedTables+0x24u,1u);
 put32(kNamedChild,kNamedPath);put32(kNamedChild+0x104u,1u);
 std::memcpy(mem(kNamedPath),file.c_str(),file.size()+1u);
 std::memcpy(mem(kNamedData),contents.c_str(),contents.size()+1u);
 std::memcpy(mem(kNamedData+0x2000u),file.c_str(),file.size()+1u);
 put32(kNamedChild+0x200u,kNamedData+0x2000u);put32(kNamedChild+0x204u,0u);
 put32(kNamedChild+0x208u,static_cast<uint32_t>(contents.size()));put32(kNamedChild+0x20cu,0u);
}
void seedAxlNodes(){
 constexpr const char *names[]={"base0","base1","heart0","heart1","heart2","heart3","heart4","tex0","tex1","tex2","tex3","tex4"};
 constexpr uint32_t n=sizeof(names)/sizeof(names[0]);
 put32(kData_NodeList_7fb700,kNodeBase+0x1cu);put32(kData_NodeList_7fb700+4u,kNodeBase+(n-1u)*0x80u+0x1cu);
 for(uint32_t i=0;i<n;++i){const uint32_t node=kNodeBase+i*0x80u;std::memset(mem(node),0,0x80u);
  put32(node+0x18u,1u);put32(node+0x1cu,i+1u==n?kData_NodeList_7fb700:kNodeBase+(i+1u)*0x80u+0x1cu);
  put32(node+0x20u,i==0?kData_NodeList_7fb700:kNodeBase+(i-1u)*0x80u+0x1cu);
  std::memcpy(mem(node+0x34u),names[i],std::strlen(names[i])+1u);
 }
}
void runCase(bool guest,bool heart,bool cached){
 Env env;GA2T_CHECK(env.ok);if(!env.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 env.prepare();t44idx::setupLibc();t181test::seedDefaultHeap();t157test::seedStdio();
 seedNamedIdx(cached);seedAxlNodes();
 constexpr uint32_t node=0x00964000u;
 if(cached){
  std::strcpy(reinterpret_cast<char*>(mem(GA2_DISC==0?0x2da2e0u:0x2dbe60u)),".bin");
  AxlFixedMemPool_Init(gptr<void>(kC00546Manager[GA2_DISC]+8u),node,0x80u,0x80u);
  put32(kManager,kManager);put32(kManager+4u,kManager);
 }
 std::memset(mem(kObject),0,0x400u);
 std::memset(mem(kObject+0x13cu),0xcd,0x400u-0x13cu);
 if(cached)std::memset(mem(kObject+0xbcu),0xcd,0x50u);
 put32(kIds,7u);put32(kIds+4u,9u);
 put32(kVariants,2u);put32(kVariants+4u,3u);put32(kC00546Manager[GA2_DISC],kManager);
 const auto oldSp=get(env.ctx,29u);const auto oldRa=get(env.ctx,31u);
 invoke<&Game_LoadGroupReferences_C06774>(env,guest,kEntry,gptr<void>(kObject),gptr<void>(kManager),0x1234u,
     gptr<const int32_t>(kIds),gptr<const int32_t>(kVariants),int32_t{2},heart?1u:0u);
 GA2T_CHECK(load<uint32_t>(kObject+0xa8u)==6u&&load<uint32_t>(kObject+0x48u)==kManager);
 GA2T_CHECK(load<uint32_t>(kObject+0x4cu)==0x1234u&&load<uint32_t>(kObject+0x50u)==2u);
 GA2T_CHECK(load<uint32_t>(kObject+0x54u)==7u&&load<uint32_t>(kObject+0x58u)==9u);
 GA2T_CHECK(load<uint32_t>(kObject+0xa4u)==0u&&load<uint32_t>(kObject+0xacu)==3u);
 GA2T_CHECK(load<uint32_t>(kObject+0x134u)!=0u&&load<uint32_t>(kObject+0x138u)!=0u);
 GA2T_CHECK(load<uint32_t>(kObject+0xb8u)==(cached?node:0u));
 if(cached)for(uint32_t off=0xbcu;off<0x10cu;off+=4u)
  GA2T_CHECK(load<uint32_t>(kObject+off)==0u);
 for(uint32_t i=0;i<5u;++i){
  const auto resource=load<uint32_t>(kObject+0x13cu+4u*i);
  GA2T_CHECK(heart ? (resource!=0u && resource!=0xcdcdcdcdu) : resource==0u);
 }
 for(uint32_t off=0x150u;off<0x400u;off+=4u)
  GA2T_CHECK(load<uint32_t>(kObject+off)==0xcdcdcdcdu);
 for(uint32_t i=0;i<2u;++i){const uint32_t table0=load<uint32_t>(kObject+0x10cu+8u*i);GA2T_CHECK(table0!=0u);
  if(table0)for(uint32_t j=0;j<5u;++j)GA2T_CHECK(load<uint32_t>(table0+4u*j)!=0u);
  const uint32_t table1=load<uint32_t>(kObject+0x110u+8u*i);
  if(heart){GA2T_CHECK(table1!=0u);if(table1)for(uint32_t j=0;j<5u;++j)GA2T_CHECK(load<uint32_t>(table1+4u*j)!=0u);}
  else GA2T_CHECK(table1==0u);
 }
 GA2T_CHECK(get(env.ctx,29u)==oldSp&&get(env.ctx,31u)==oldRa&&env.preserved());
 const uint32_t frame=static_cast<uint32_t>(oldSp)-0x160u;
 for(uint32_t i=0;i<9u;++i)GA2T_CHECK(get64(frame+0x110u+8u*i)==pattern(i==8u?30u:16u+i));
 GA2T_CHECK(get64(frame+0x158u)==kReturn);
}
}}
namespace tests {int runW661C06774(){const int before=::ga2test::counters().failures;for(bool guest:{false,true})for(bool cached:{false,true}){runCase(guest,false,cached);runCase(guest,true,cached);}return ::ga2test::counters().failures-before;}GA2T_REGISTER(runW661C06774);}
#endif
GA2_END_DISC_NS
