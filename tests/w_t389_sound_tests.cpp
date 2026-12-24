// Synthetic configuration-copy fixture, using the sound driver's test world.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t194_support.h"
#include "w_t185_support.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests {
#if !GA2_FAMILY_IS(A)
namespace {
using namespace t194test;
using ::ga2::gptr;
void sound389(bool guest,uint8_t enabled)
{
    World world;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedPrinter(world.runtime); t185test::seedStdout();
    constexpr uint32_t object=0x900000,scene=0x910000,data=0x920000,
        soundSwitch=0xc10000,stereo=0xc30000,send=0xc50000,records=0xc52000,heap=0xe00000;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sceneSlot=0x2f01e8,switchWord=0x2d2de0,movie=0x2f0384,offset=0x9d85;
    constexpr uint32_t switchTable=0x2d94f0,commandTable=0x2d94e8,volumeTable=0x2d94c8;
    constexpr uint32_t stereoTable=0x2d94d0,channelTable=0x2d94d8,movieTable=0x2d94e0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t sceneSlot=0x2fe2e8,switchWord=0x2e0e60,movie=0x2fe484,offset=0xae98;
    constexpr uint32_t switchTable=0x2e7590,commandTable=0x2e7588,volumeTable=0x2e7568;
    constexpr uint32_t stereoTable=0x2e7570,channelTable=0x2e7578,movieTable=0x2e7580;
#else
    constexpr uint32_t sceneSlot=0x2f12a8,switchWord=0x2d3e60,movie=0x2f1444,offset=0x9d89;
    constexpr uint32_t switchTable=0x2da598,commandTable=0x2da590,volumeTable=0x2da570;
    constexpr uint32_t stereoTable=0x2da578,channelTable=0x2da580,movieTable=0x2da588;
#endif
    ::t36test::seedHeap(kData_Heap_t181,heap,0x10000);
    put32(sceneSlot,scene); put32(scene+0x1c,data);
    put32(switchWord,soundSwitch); put32(switchWord+0x10,stereo);
    put32(stereo+(GA2_DISC_IS(EIGOU_1)?0xd840:0xab40)+0x40,0xffffffffu);
    put32(movie,0); put32(movie-4,0);
    put32(kData_Word_ScreamIndex_t200,0); put32(kData_Ptr_ScreamSend_t200,send);
    put32(kData_Ptr_ScreamRecords_t200,records); put32(kData_Word_ScreamFree_t200,0x800);
    put32(kData_Word_ScreamHold_t200,1); put32(kData_Word_ScreamPending_t200,0);
    put32(kData_Word_ScreamLoadPending_t190,0); put32(kData_Word_ScreamQuiet_t200,1);
    std::memset(mem(send),0,0x1200); std::memset(mem(records),0,0x400);
    std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
    std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
    *mem(switchTable)=17; *mem(commandTable)=33;
    for(uint32_t tab:{volumeTable,stereoTable,channelTable,movieTable}) *mem(tab)=100;
#if GA2_DISC_IS(EIGOU_1)
    put32(0x2e759c,0); put32(0x309dcc,1024); put32(0x309dd0,512);
#endif
    *mem(object+0xb0)=3; *mem(object+0xb4)=enabled; *mem(object+0xb8)=4;
    *mem(object+0xbc)=5; *mem(object+0xc0)=2; put32(object+0xac,1);
    onThread(world,[&](R5900Context &c,PS2Runtime &) {
        ::ga2::g_env.ctx=&c;
        if(guest) (void)enter<&C01029>(kAddr_C01029,c,world.runtime,{object});
        else { c.pc=0x400100; C01029(gptr<void>(object)); }
    });
    GA2T_CHECK(*mem(data+offset)==3 && *mem(data+offset+1)==enabled);
    GA2T_CHECK(*mem(data+offset+9)==4 && *mem(data+offset+10)==5 && *mem(data+offset+8)==2);
    const uint32_t pad=get32(movie-4);
    GA2T_CHECK(pad!=0);
    if(pad!=0) {
        GA2T_CHECK(get32(pad+0xc)==(enabled?0xa0u:0u));
        GA2T_CHECK(get32(pad+0x10)==(enabled?0x3f000000u:0u));
    }
}
}
#endif
int runW389Sound()
{
    const int before=::ga2test::counters().failures;
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) for(uint8_t enabled:{uint8_t(0),uint8_t(1)}) sound389(guest,enabled);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW389Sound);
}
GA2_END_DISC_NS
