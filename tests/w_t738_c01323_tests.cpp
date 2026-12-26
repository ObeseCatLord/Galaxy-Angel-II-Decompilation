#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t169_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t8.h"
#include <cstring>
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t36.h"
#include <string>
#include <vector>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;using ::ga2::load;
constexpr uint32_t kEntry[5]={0x14f3f0u,0x152f08u,0x14fc58u,0x1548e8u,0x153b20u};
constexpr uint32_t kPrefix[5]={0x2ddf28u,0x2faa58u,0x2dfad8u,0x308e48u,0x2fbd68u};
constexpr uint32_t kManagerSlot[5]={0x2b6688u,0x2d2b88u,0x2b8188u,0x2e0c08u,0x2d3c08u};
constexpr uint32_t kBgmSlot[5]={0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
constexpr uint32_t kTailOffset[5]={0u,0x50u,0u,0x88u,0x50u};
constexpr uint32_t kTimingOffset[5]={4u,0x4cu,4u,0x80u,0x4cu};
constexpr uint32_t kStateFile[5]={0x2ddf88u,0x2faac0u,0x2dfb38u,0x308eb0u,0x2fbdd0u};
constexpr uint32_t kStateData[5]={0x2ddf90u,0x2faac8u,0x2dfb40u,0x308eb8u,0x2fbdd8u};
constexpr uint32_t kSelectOffset[5]={0xacu,0xfcu,0xacu,0x130u,0xfcu};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kPackedOffset[5]={0x8b48u,0x9d94u,0x8b50u,0xaea8u,0x9d98u};
constexpr uint32_t kModeOffset[5]={0x8b4cu,0x9d9cu,0x8b54u,0xaeb0u,0x9da0u};
constexpr uint32_t kPairOffset[5]={0xb0u,0x100u,0xb0u,0x134u,0x100u};
constexpr uint32_t kThirdOffset[5]={0xb4u,0x104u,0xb4u,0x138u,0x104u};
constexpr uint32_t kFourthOffset[5]={0u,0u,0u,0x13cu,0u};
constexpr uint32_t kGate[5]={0x2bcfb4u,0u,0x2bead0u,0u,0u};
constexpr uint32_t kSelectOnModeTwo[5]={0u,1u,0u,1u,1u};
constexpr uint32_t kFrameSize[5]={0xd0u,0xd0u,0xd0u,0xe0u,0xd0u};
constexpr uint32_t kSaveBase[5]={0x70u,0x70u,0x70u,0x80u,0x70u};
constexpr uint32_t kFpSave[5]={0xb0u,0xb0u,0xb0u,0xc0u,0xb0u};
constexpr uint32_t kRaSave[5]={0xb8u,0xb8u,0xb8u,0xc8u,0xb8u};
constexpr uint32_t kSelf=0x00960000u;
std::string textAt(uint32_t a){std::string s;for(uint32_t i=0;i<128u;i++){char c=static_cast<char>(load<uint8_t>(a+i));if(!c)break;s.push_back(c);}return s;}
void resources702(bool matching,bool modeTwo,bool stateEnabled,bool nextRow=false){
 clearArena();
#ifdef runNative
::origcheck::readOnlyData();
#endif
 put32(kData_Word_SoundLockOwner_t165,0xffffffffu);
 *mem(kData_Byte_SoundLockCount_t165)=0u;
 // Match the empty command-buffer state used by t190: this native queues two real sound commands.
 put32(kData_Word_SndCmd_t185,0xffffffffu);
 put32(kData_Word_SndCmdCount_t185,0u);
 put32(kData_Word_SndCmdOffset_t185,0u);
 put32(kData_Word_SndCmdSerial_t185,0u);
 put32(kData_Word_SndRpcSent_t185,0u);
 *mem(kData_Byte_SndCmdBusy_t185)=0u;
 put16(kData_Half_SndCmdFull_t185,0u);
 std::memset(mem(kData_Buf_SndCmd_t185),0,0x800u);
 std::memset(mem(kData_Buf_SndCmdData_t185),0,0x800u);
 t44idx::setupLibc();strtodenv::seedDivisionTables();t181test::seedDefaultHeap();t157test::seedStdio();
 const uint32_t pre=kPrefix[GA2_DISC];
 // Seed the strings consumed by the two real CIdxRead readers and both named files.
 const auto putText=[](uint32_t at,const std::string &v){std::memcpy(mem(at),v.c_str(),v.size()+1u);};
 const std::string mainName="main.idx",routeName="route.idx";
 putText(pre,mainName);putText(pre+0x10u,mainName);
 putText(pre+0x28u,"PRIMARY");putText(pre+0x30u,"BASE");
 putText(pre+0x38u,"PAIR_A");putText(pre+0x40u,"PAIR_B");
 const bool extra=GA2_DISC==1u||GA2_DISC>=3u;
 if(extra)putText(pre+0x48u,"PAIR_C");
 const uint32_t base=pre+(extra?8u:0u);
 putText(base+0x48u,"DISPLAY");putText(base+0x50u,"SCENE");putText(base+0x58u,"TASKS");
 putText(kStateFile[GA2_DISC],"ROUTE");putText(kStateData[GA2_DISC],"STATES");
 std::string main="[PRIMARY]\nBASE=synthetic/\n";
 const uint32_t primaryCount[5]={10u,12u,10u,13u,12u};
 for(uint32_t i=0;i<primaryCount[GA2_DISC];++i)main+="#"+std::to_string(i)+"="+std::string(132u,'x')+"\n";
 for(const char *sec:{"PAIR_A","PAIR_B","PAIR_C"}){main+="["+std::string(sec)+"]\nBASE=synthetic/\n";for(uint32_t i=0;i<83u;++i)main+="#"+std::to_string(i)+"="+"\n";}
 main+="[DISPLAY]\n#0=unsupported.zzz\n[SCENE]\n#0=0\n[TASKS]\nBASE=synthetic/\n#0=unsupported.zzz\n#1=unsupported.zzz\n[ROUTE]\n#0=route.idx\n";
 const bool five=GA2_DISC==3u;
 const std::string match= five?"1,1,0,0,0":"1,1,0,0", miss=five?"3,3,0,0,0":"3,3,0,0";
 const std::string route="[STATES]\n#0=2,2,0,0"+(five?std::string(",0"):std::string())+"\n#1="+(matching?match:miss)+"\n#2="+(modeTwo&&matching?(five?"1,1,7,1,9":"1,1,7,1"):miss)+"\n"+(nextRow?(five?"#3=4,5,6,0,8\n":"#3=4,5,6,0\n"):"");
 constexpr uint32_t cacheChild=0x00a20000u,cacheData=0x00a30000u,cachePath=0x00a40000u;
 const uint32_t cache=kData_NamedTables;std::memset(mem(cache),0,0x180u);
 put32(cache,cacheChild);put32(cache+4u,cacheChild+0x100u);put32(cache+8u,cacheChild+0x200u);
 put32(cache+0x0cu,cacheData);put32(cache+0x10u,1u);put32(cache+0x24u,1u);
 put32(cacheChild,cachePath);put32(cacheChild+0x104u,2u);
 putText(cachePath,mainName);putText(cachePath+0x20u,routeName);
 putText(cacheData,main+route);putText(cacheData+0x3000u,mainName);putText(cacheData+0x3020u,routeName);
 put32(cacheChild+0x200u,cacheData+0x3000u);put32(cacheChild+0x204u,0u);put32(cacheChild+0x208u,static_cast<uint32_t>(main.size()));put32(cacheChild+0x20cu,0u);
 put32(cacheChild+0x210u,cacheData+0x3020u);put32(cacheChild+0x214u,static_cast<uint32_t>(main.size()));put32(cacheChild+0x218u,static_cast<uint32_t>(route.size()));put32(cacheChild+0x21cu,0u);

 constexpr uint32_t kSuffix[5][5]={{0x2da3a8u,0x2da3b0u,0x2da2e0u,0x2da300u,0x2da308u},{0x2f6bb8u,0x2f6bc0u,0x2f6af0u,0x2f6b10u,0x2f6b18u},{0x2dbf28u,0x2dbf30u,0x2dbe60u,0x2dbe80u,0x2dbe88u},{0x304e38u,0x304e40u,0x304d70u,0x304d90u,0x304d98u},{0x2f7cb8u,0x2f7cc0u,0x2f7bf0u,0x2f7c10u,0x2f7c18u}};
 for(uint32_t a:kSuffix[GA2_DISC])putText(a,".other");put32(kData_Word_TextFd_t205,0xffffffffu);
 std::memset(mem(kSelf),0,0x500u);put32(kManagerSlot[GA2_DISC],1u);put32(kBgmSlot[GA2_DISC],kSelf+0x400u);
}
constexpr uint32_t kFrameworkSlot[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kFadeSlot[5]={0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
constexpr uint32_t kOwner=0x00968000u;
void initEnv(Env &e){
 GA2T_CHECK(e.ok); if(!e.ok)return;
 e.prepare();
 resources702(false,false,true);
 put32(kFadeSlot[GA2_DISC],0x968800u);
 put32(kSceneSlot[GA2_DISC],0x980000u);
 put32(0x98001cu,0xc00000u);
}
void createTask(bool guest,bool occupied,uint64_t transition){
 Env e;initEnv(e);if(!e.ok)return;
 {constexpr uint32_t framework=0x00962000u;std::memset(mem(framework),0,0x40u);put32(framework+0x1cu,occupied?9u:0u);put32(kFrameworkSlot[GA2_DISC],framework);}
 put32(kOwner+0x10u,0x77777777u);
 const uint32_t sp=get(e.ctx,29u);const uint64_t ra=get(e.ctx,31u);
 invoke<&C01323>(e,guest,kEntry[GA2_DISC],gptr<void>(kOwner),transition);
 const uint32_t framework=load<uint32_t>(kFrameworkSlot[GA2_DISC]);const uint32_t task=load<uint32_t>(kOwner+8u);
 GA2T_CHECK(load<uint32_t>(kOwner+0x10u)==(transition?1u:0u)&&task!=0u);
 GA2T_CHECK(framework!=0u&&load<uint32_t>(framework+0x1cu)==1u);
 GA2T_CHECK(load<uint32_t>(kOwner+0x0cu)==(occupied?9u:0u));
 GA2T_CHECK(load<uint32_t>(task+4u)!=0u&&load<uint32_t>(task+0x10u)==0u);
 GA2T_CHECK(load<uint32_t>(kSceneSlot[GA2_DISC])!=0u);
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==ra&&e.preserved());
}
}}
namespace tests {int runW738C01323(){const int before=::ga2test::counters().failures;for(bool guest:{false,true}){for(bool occupied:{false,true}){createTask(guest,occupied,0u);createTask(guest,occupied,7u);}}return ::ga2test::counters().failures-before;}GA2T_REGISTER(runW738C01323);}
GA2_END_DISC_NS
