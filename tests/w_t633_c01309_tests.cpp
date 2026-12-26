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
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00960000u,fade=0x00970000u,bgm=0x00971000u,dlAllocator=0x00ae0000u,dlBuffer=0x00af0000u;
    constexpr uint32_t prefixes[]={0x2ddea8,0x2fa9c8,0x2dfa58,0x308db8,0x2fbcd8};
    constexpr uint32_t fades[]={0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
    constexpr uint32_t pre=prefixes[GA2_DISC], file=pre+0x10u, section=pre+0x28u;
    constexpr uint32_t baseKey=pre+0x30u, ints=pre+0x38u, fadeSlot=fades[GA2_DISC], bgmSlot=fadeSlot-4u;
constexpr uint32_t entries[]={0x14daa8,0x150fd0,0x14e310,0x1528e8,0x151be8};
constexpr uint32_t entry=entries[GA2_DISC];
void run(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t181test::seedDefaultHeap();
    t157test::seedStdio();
    constexpr uint32_t child=0xa20000,data=0xa30000,path=0xa40000;
    const auto text=[](uint32_t at,const char *s){std::memcpy(mem(at),s,std::strlen(s)+1);};
    const uint32_t cache=kData_NamedTables;
    std::memset(mem(cache),0,0x140);
    put32(cache,child); put32(child,path); put32(cache+0x10,1);
    put32(cache+4,child+0x100); put32(cache+8,child+0x200);
    put32(cache+0xc,data); put32(cache+0x24,1); put32(child+0x104,1);
    const std::string contents="[IMG]\nBASE=synthetic/\n#0=missing0.bad\n#1=missing1.bad\n#2=missing2.bad\n[BGM]\n#0=37\n#1=91\n";
    text(pre,"index"); text(file,"index"); text(section,"IMG"); text(baseKey,"BASE"); text(ints,"BGM");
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
    AxlFixedMemPool_Init(gptr<void>(kData_Obj_DisplayListPool_t197),0xac0000,0x400,0x80);
    stubs().reset();
    using namespace t197test;
    constexpr uint32_t kRenderer=0xb40000u,kChunk=0xdc0000u;
    GA2T_CHECK(e.scope.runtime.registerFunction(kRoom,&roomHandler));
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
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk);
            put32(state + 8u, 100u);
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
    put32(bgm+8,0);
 put32(fadeSlot,fade);put32(bgmSlot,bgm);put32(self,0);put32(self+0x0c,0);put32(self+0x20,0);put32(self+0x24,123);
 invoke<&C01309>(e,guest,entry,gptr<void>(self));
 GA2T_CHECK(get32(self+8u)==1u&&get32(self+0x20u)==37u&&get32(self+0x24u)==(GA2_FAMILY_IS(A)?123u:91u));
 GA2T_CHECK(get32(self+0x10u)==0u&&get32(self+0x14u)==0u&&get32(self+0x18u)==0u);
 const uint32_t list=get32(self+0x0cu),rect=get32(self+0x1cu);
 GA2T_CHECK(list!=0u&&rect!=0u);
 if(list!=0u&&rect!=0u){GA2T_CHECK(get32(list)==rect&&get32(list+4u)==rect);GA2T_CHECK(get32(rect)==list&&get32(rect+4u)==list);GA2T_CHECK(get32(rect+0x28u)==dlBuffer);GA2T_CHECK(get32(dlBuffer+4u)==5u&&get32(dlBuffer+8u)==4u);}
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn&&e.preserved());
 for(unsigned i=0;i<5u;++i)GA2T_CHECK(get64(kStack-0x70u+0x30u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(kStack-0x18u)==kReturn);
}
}
int runW633C01309(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW633C01309);
}
GA2_END_DISC_NS
