#include "w_t157_support.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2gen.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "w_t181_support.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00960000u,scene=0x00970000u,sub=0x00980000u,entry=GA2_DISC_IS(MUGEN_1)?0x0015b490u:GA2_DISC_IS(EIGOU_1)?0x0015d488u:0x0015bec0u;
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t pre=0x002fb868u,section=0x002fb890u,baseKey=0x002fb898u,partSection=0x002fb8a0u,key0=0x002fb8a8u,key1=0x002fb8b0u,sceneSlot=0x002f01e8u,lookup=0x9d94u,fadeSlot=0x002d2df4u,bgmSlot=0x002d2df0u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t pre=0x00309c18u,section=0x00309c40u,baseKey=0x00309c48u,partSection=0x00309c50u,key0=0x00309c58u,key1=0x00309c60u,sceneSlot=0x002fe2e8u,lookup=0xaea8u,fadeSlot=0x002e0e74u,bgmSlot=0x002e0e70u;
#else
constexpr uint32_t pre=0x002fcc80u,section=0x002fcca8u,baseKey=0x002fccb0u,partSection=0x002fccb8u,key0=0x002fccc0u,key1=0x002fccc8u,sceneSlot=0x002f12a8u,lookup=0x9d98u,fadeSlot=0x002d3e74u,bgmSlot=0x002d3e70u;
#endif
void run(bool guest,uint32_t packed){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();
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
 t44idx::setupLibc();strtodenv::seedDivisionTables();t181test::seedDefaultHeap();
    t157test::seedStdio();
    constexpr uint32_t child=0xa20000,data=0xa30000,path=0xa40000;
    const auto text=[](uint32_t at,const char *s){std::memcpy(mem(at),s,std::strlen(s)+1);};
    const uint32_t cache=kData_NamedTables;
    std::memset(mem(cache),0,0x140);
    put32(cache,child); put32(child,path); put32(cache+0x10,1);
    put32(cache+4,child+0x100); put32(cache+8,child+0x200);
    put32(cache+0xc,data); put32(cache+0x24,1); put32(child+0x104,1);
    const std::string contents="[IMG]\nBASE=synthetic/\n#0=missing0.bad\n#1=missing1.bad\n#2=missing2.bad\n[BGM]\nTRACK=37\nVOL=200\n";
    text(pre,"index"); text(pre+0x10u,"index"); text(section,"IMG"); text(baseKey,"BASE"); text(partSection,"BGM");text(key0,"TRACK");text(key1,"VOL");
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
 put32(fadeSlot,0x00990000u);put32(bgmSlot,0x00991000u);
 put32(sceneSlot,scene);put32(scene+0x1cu,sub);put32(sub+lookup,packed);
 for(uint32_t i=0;i<0x20u;++i)put32(self+i*4u,0u);
 put32(self+0x44u,0u);put32(self+0x64u,0u);
 invoke<&C01453>(e,guest,entry,gptr<void>(self));
 GA2T_CHECK(get32(self+8u)!=0u&&get32(self+0x0cu)==0u);
 GA2T_CHECK(get32(self+0x84u)==37u&&get32(self+0x88u)==200u);
 for(uint32_t i=0;i<0x1au;++i)GA2T_CHECK(get32(self+0x14u+4u*i)==0u);
 GA2T_CHECK(get32(self+0x7cu)==((packed>>16)==1u?((packed&0xffffu)-1u):0u)&&get32(self+0x80u)==0u);
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn&&e.preserved());
 for(unsigned i=0;i<4u;++i)GA2T_CHECK(get64(kStack-0x60u+0x30u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(kStack-0x10u)==kReturn);
}
}
int runW652C01453(){const int before=::ga2test::counters().failures;run(false,0x00010004u);run(true,0x00010004u);run(false,0x00020003u);run(true,0x00020003u);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW652C01453);
}

#endif
GA2_END_DISC_NS
