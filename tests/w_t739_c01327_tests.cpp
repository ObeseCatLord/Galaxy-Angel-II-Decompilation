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
uint64_t C01327Delete(::ga2::gptr<void> self, uint64_t flags);
namespace tests { namespace {
using namespace ::t115test;using ::ga2::gptr;using ::ga2::load;
constexpr uint32_t kEntry[5]={0x14f800u,0x153148u,0x150068u,0x154ca0u,0x153d60u};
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
void check(bool guest,bool matching,bool modeTwo,bool preseedScene=true,bool stateEnabled=true,bool nextRow=false){
 if(!preseedScene){
    ::t169test::World world;
    constexpr uint32_t owner=0x990000u;
    resources702(matching,modeTwo,stateEnabled,nextRow);
    // The synthetic IOP answers the bind and version requests made by the real MC library.
    constexpr uint32_t packets=0x610000u, cmd=0x30000u, server=0x20000u;
    const uint32_t client=kData_Sif_McClient_t191;
    std::memset(mem(packets),0,0x400);
    put32(kData_Obj_SifRpcPackets_t175,7);
    put32(kData_Obj_SifRpcPackets_t175+4,packets);
    put32(kData_Obj_SifRpcPackets_t175+8,4);
    put32(kData_Word_SifCmdData_t157,cmd);
    put32(kData_Word_SifRpcInitialized_t187,1);
    put32(kData_Word_McSemaphore_t191,0xffffffffu);
    put32(kData_Word_ResultPending_t159,0);
    constexpr uint32_t thread[]{0x0025a468u,0x00274068u,0x0025bf18u,0x00280de8u,0x002750d8u};
    world.runtime.registerFunction(thread[GA2_DISC],[](uint8_t*,R5900Context *ctx,PS2Runtime*) { ctx->pc=0; });
    // Sound commands remain queued; no real IOP or playback is used.
    constexpr uint32_t send0=0x9c0000u,send1=0x9c2000u,rec0=0x9c4000u,rec1=0x9c6000u;
    std::memset(mem(send0),0,0x8000);
    put32(kData_Word_ScreamIndex_t200,0);
    put32(kData_Ptr_ScreamSend_t200,send0); put32(kData_Ptr_ScreamSend_t200+4,send1);
    put32(kData_Ptr_QueueSend_t186,send0); put32(kData_Ptr_QueueSend_t186+4,send1);
    put32(kData_Ptr_ScreamRecords_t200,rec0); put32(kData_Ptr_ScreamRecords_t200+4,rec1);
    put32(kData_Word_ScreamFree_t200,0x1000); put32(kData_Word_ScreamFree_t200+4,0x1000);
    put32(kData_Word_ScreamHold_t200,1); put32(kData_Word_ScreamPending_t200,0);
    put32(kData_Word_ScreamLoadPending_t190,0); put32(kData_Word_RpcPending_t159,0);
    seedHeap(kData_Heap_t181,0xb00000u,0x100000u);
    const uint32_t state=Axl_GetStateMember().addr;
    put32(state+8,640); put32(state+0xc,480);
    put32(state+0x18,640); put32(state+0x1c,480); put32(state+0x30,floatBitsOf(480.f));
    constexpr uint32_t fw[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t ca[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
    constexpr uint32_t cb[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
    constexpr uint32_t pathAddr[]{0x2dd178,0x2f9998,0x2ded18,0x307c18,0x2facc8};
    constexpr uint32_t fields[]{0x2d3bf0,0x2f01f0,0x2d56f0,0x2fe2f0,0x2f12b0};
    constexpr uint32_t framework=0x9b0000u, records=0x9b1000u, cacheA=0x9b3000u, cacheB=0x9b5000u;
    put32(fw[GA2_DISC],framework); put32(framework+0x30,stubAddress(0));
    put32(framework+0x24,records); put32(framework+0x28,records+0x1000);
    put32(cacheA,0); put32(cacheB+4,0); put32(cacheB+8,0);
    put32(ca[GA2_DISC],cacheA); put32(cb[GA2_DISC],cacheB);
    std::memcpy(mem(pathAddr[GA2_DISC]),"dir/",5);
    // Directories drive the real file lookup's missing-resource path without a device.
    constexpr uint32_t bankName[]{0x2dd218,0x2f9a50,0x2dedb8,0x307cd0,0x2fad80};
    std::memcpy(mem(bankName[GA2_DISC]-0x10),"idx/",5);
    std::memcpy(mem(bankName[GA2_DISC]),"sfx/",5);
    put32(fields[GA2_DISC]+0x10,0); put32(fields[GA2_DISC]+0x14,stubAddress(0));
    constexpr uint32_t handles[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    constexpr uint32_t objects[]{0x2d3d80u,0x2f0380u,0x2d5880u,0x2fe480u,0x2f1440u};
    put32(handles[GA2_DISC],owner); put32(objects[GA2_DISC],owner); put32(objects[GA2_DISC]+4,owner);
    put32(kData_Ptr_BgmMgr_t216,owner); put32(kData_Ptr_VoiceMgr_t216,owner);
    put32(kData_Vtbl_2d4038_t120+0x10,0); put32(kData_Vtbl_2d4038_t120+0x14,stubAddress(1));
    world.runtime.registerFunction(stubAddress(0),&stubHandler<0>);
    world.runtime.registerFunction(stubAddress(1),&stubHandler<1>);
    stubs().reset();
    constexpr uint32_t plugins[]{0x2cf840,0x2ebe40,0x2d1340,0x2f9f40,0x2ecf00};
    for(unsigned i=0;i<2;++i) {
        const uint32_t plugin=plugins[GA2_DISC]+0x80*i;
        put32(plugin,i+1);
        put32(plugin+0x14,stubAddress(1));
        put32(plugin+0x18,stubAddress(1));
    }
    unsigned binds=0,calls=0;
    static std::function<void(PS2Runtime&)> reply;
    reply=[&](PS2Runtime &rt) {
        const int id=static_cast<int32_t>(get32(client+8));
        if(id<=0) return;
        const auto *sema=rt.eeScheduler().semaphore(id);
        if(!sema || sema->waiters.size()!=1) return;
        if(!get32(client+0x24)) {
            std::memset(mem(packets),0,0x400);
            put32(client+0x24,server); ++binds;
        } else {
            put32(kData_Buf_McReceive_t191,0);
            put32(kData_Buf_McReceive_t191+4,0x20a);
            put32(kData_Buf_McReceive_t191+8,0x20e); ++calls;
        }
        put32(client+8,0); rt.eeScheduler().signalSemaphore(id,false);
    };
    world.runtime.registerFunction(::t169test::kWriterPc,[](uint8_t*,R5900Context *ctx,PS2Runtime *rt) {
        reply(*rt); ctx->pc=::t169test::kWriterPc;
    });

    put32(kSceneSlot[GA2_DISC],0u);
    world.run([&](R5900Context &ctx,PS2Runtime &rt) {
        if(guest) (void)::t169test::enter<&C01327>(kEntry[GA2_DISC],ctx,rt,{kSelf});
        else {::ga2::g_env.ctx=&ctx;C01327(gptr<void>(kSelf));}
    },[](R5900Context&,PS2Runtime&){},2);
    reply=nullptr;
    GA2T_CHECK(binds==1 && calls==1);
    GA2T_CHECK(get32(kSceneSlot[GA2_DISC])!=0u && get32(kSelf)==1u);
    GA2T_CHECK(get32(kSelf+4u)!=0u && get32(kSelf+0x10u)==0u);
    GA2T_CHECK(get32(kSelf+0xd4u+kTailOffset[GA2_DISC])==0xffffffffu && get32(kSelf+0xbcu+kTailOffset[GA2_DISC])==0x3f800000u);
    GA2T_CHECK(get32(kSelf+kSelectOffset[GA2_DISC])==1u);
    return;
 }
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;e.prepare();
 resources702(matching,modeTwo,stateEnabled,nextRow);
 uint32_t sceneObject=0u;
 {const uint32_t scene=0x980000u;sceneObject=0xc00000u;put32(scene+0x1cu,sceneObject);put32(kSceneSlot[GA2_DISC],scene);
  constexpr uint32_t score[5]={0x8b50u,0x9dacu,0x8b58u,0xaec0u,0x9db0u};
  put32(sceneObject+score[GA2_DISC],matching?1000000001u:27u);
  put32(sceneObject+kPackedOffset[GA2_DISC],0x00010001u);put32(sceneObject+kModeOffset[GA2_DISC],modeTwo?2u:1u);put32(sceneObject+(GA2_DISC==4u?0x10u:0x0cu),stateEnabled?(GA2_DISC==3u?0x4000u:1u):0u);if(kGate[GA2_DISC])put32(kGate[GA2_DISC],stateEnabled?0x40u:0u);
 }
 const uint32_t sp=get(e.ctx,29u);const float f20=e.ctx.f[20];
 invoke<&C01327>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf));
 GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());GA2T_CHECK(e.ctx.f[20]==f20);
 const uint32_t frame=sp-kFrameSize[GA2_DISC];for(uint32_t i=0;i<8u;i++)GA2T_CHECK(get64(frame+kSaveBase[GA2_DISC]+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(frame+kFpSave[GA2_DISC])==pattern(30u)&&get64(frame+kRaSave[GA2_DISC])==kReturn);
 GA2T_CHECK(load<uint32_t>(kSelf+4u)!=0u&&load<uint32_t>(kSelf+0x10u)==0u);
 GA2T_CHECK(load<uint32_t>(kSelf)==1u&&load<int32_t>(kSelf+0xd4u+kTailOffset[GA2_DISC])==-1);GA2T_CHECK(load<uint32_t>(kSceneSlot[GA2_DISC])!=0u);
 GA2T_CHECK(load<uint32_t>(kSelf+kSelectOffset[GA2_DISC])==1u);
 if(modeTwo&&matching&&stateEnabled){GA2T_CHECK(load<uint32_t>(kSelf+kPairOffset[GA2_DISC])==0x00010001u);GA2T_CHECK(load<uint32_t>(kSelf+kThirdOffset[GA2_DISC])==7u);if(kFourthOffset[GA2_DISC])GA2T_CHECK(load<uint32_t>(kSelf+kFourthOffset[GA2_DISC])==9u);}else if(nextRow&&!kGate[GA2_DISC]){GA2T_CHECK(load<uint32_t>(kSelf+kPairOffset[GA2_DISC])==0x00040005u);GA2T_CHECK(load<uint32_t>(kSelf+kThirdOffset[GA2_DISC])==6u);if(kFourthOffset[GA2_DISC])GA2T_CHECK(load<uint32_t>(kSelf+kFourthOffset[GA2_DISC])==8u);}else if(modeTwo)GA2T_CHECK(load<uint32_t>(kSelf+kPairOffset[GA2_DISC])==0xffffffffu);
 GA2T_CHECK(load<uint32_t>(kSelf+0xbcu+kTailOffset[GA2_DISC])==0x3f800000u);
 if(preseedScene)GA2T_CHECK(load<uint32_t>(kSelf+0x90u+kTimingOffset[GA2_DISC])==(matching?999999999u:27u));
 for(uint32_t i=0;i<5u;i++){const auto word=load<uint32_t>(kSelf+0x90u+kTimingOffset[GA2_DISC]+4u*i);GA2T_CHECK((GA2_DISC==0u||GA2_DISC==2u)?static_cast<int32_t>(word)<=999999999:word<=999999999u);}
}
void deleteEntry(bool guest, bool release)
{
    t181test::Fixture fixture;
    GA2T_CHECK(fixture.env.ok);
    if (!fixture.env.ok) return;
    const uint32_t before=t181test::heapUsed();
    const uint32_t self=t181test::heapTake(0x200u);
    const uint32_t allocated=t181test::heapUsed();
    GA2T_CHECK(allocated>before);
    put32(self+4u,0u); // C01317's real owner-zero early return.
    const uint32_t sp=get(fixture.env.ctx,29u);
    (void)invoke<&C01327Delete>(fixture.env,guest,kEntry[GA2_DISC]+0x18u,
                                gptr<void>(self),uint64_t{release?1u:0u});
    GA2T_CHECK(get32(self+4u)==0u);
    GA2T_CHECK(t181test::heapUsed()==(release?before:allocated));
    GA2T_CHECK(get(fixture.env.ctx,29u)==sp);
    GA2T_CHECK(!guest||fixture.env.preserved());
}

}}
namespace tests {int runW739C01327(){const int before=::ga2test::counters().failures;check(false,false,false);check(true,false,false);check(false,true,false);check(true,true,false);check(false,false,true);check(true,false,true);check(false,true,true);check(true,true,true);check(false,false,false,false);check(true,false,false,false);check(false,true,true,true,false);check(true,true,true,true,false);check(false,true,true,true,false,true);check(true,true,true,true,false,true);deleteEntry(false,false);deleteEntry(true,false);deleteEntry(false,true);deleteEntry(true,true);return ::ga2test::counters().failures-before;}GA2T_REGISTER(runW739C01327);}
GA2_END_DISC_NS
