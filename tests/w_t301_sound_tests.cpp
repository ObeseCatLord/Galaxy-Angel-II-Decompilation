// Synthetic scene sound settings: inspect the driver packets, group levels and lazy managers.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t194_support.h"
#include "w_t185_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t194test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t settings301=0x00c00000, switch301=0x00c10000, stereo301=0x00c30000,
                           send301=0x00c50000, records301=0x00c52000, heapBlock301=0x00e00000;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t switchWord301=GA2_DISC_IS(ZETTAI)?0x2b68e0:0x2b83e0;
        constexpr uint32_t stereoWord301=switchWord301+0x10;
        constexpr uint32_t movieWord301=GA2_DISC_IS(ZETTAI)?0x2d3d84:0x2d5884;
#else
        constexpr uint32_t switchWord301=GA2_DISC_IS(MUGEN_1)?0x2d2de0:GA2_DISC_IS(EIGOU_1)?0x2e0e60:0x2d3e60;
        constexpr uint32_t stereoWord301=switchWord301+0x10;
        constexpr uint32_t movieWord301=GA2_DISC_IS(MUGEN_1)?0x2f0384:GA2_DISC_IS(EIGOU_1)?0x2fe484:0x2f1444;
        constexpr uint32_t switchTab301[]={0,0x2d94f0,0,0x2e7590,0x2da598};
        constexpr uint32_t commandTab301[]={0,0x2d94e8,0,0x2e7588,0x2da590};
        constexpr uint32_t levelTab301[]={0,0x2d94c8,0,0x2e7568,0x2da570};
        constexpr uint32_t stereoTab301[]={0,0x2d94d0,0,0x2e7570,0x2da578};
        constexpr uint32_t channelTab301[]={0,0x2d94d8,0,0x2e7578,0x2da580};
        constexpr uint32_t movieTab301[]={0,0x2d94e0,0,0x2e7580,0x2da588};
#endif
        void seedSound301(World &world, uint32_t mode)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedPrinter(world.runtime);
            ::t36test::seedHeap(kData_Heap_t181,heapBlock301,0x10000);
            std::memset(mem(settings301),0,0x60000);
            t185test::seedStdout();
            put32(switchWord301,switch301); put32(stereoWord301,stereo301);
            put32(stereo301+
#if GA2_DISC_IS(ZETTAI)
                  0x7800
#elif GA2_DISC_IS(MUGEN_2)
                  0x8340
#elif GA2_DISC_IS(EIGOU_1)
                  0xd840
#else
                  0xab40
#endif
                  +0x40,0xffffffffu);
            put32(movieWord301,0); put32(movieWord301-4,0);
            put32(kData_Word_ScreamIndex_t200,0);
            put32(kData_Ptr_ScreamSend_t200,send301);
            put32(kData_Ptr_ScreamRecords_t200,records301);
            put32(kData_Word_ScreamFree_t200,0x800);
            put32(kData_Word_ScreamHold_t200,1);
            put32(kData_Word_ScreamPending_t200,0);
            put32(kData_Word_ScreamLoadPending_t190,0);
            put32(kData_Word_ScreamQuiet_t200,1);
            std::memset(mem(send301),0,0x1200);
            std::memset(mem(records301),0,0x400);
            std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
            std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
            *mem(settings301+1)=1;
            *mem(settings301+2)=static_cast<uint8_t>(mode);
            *mem(settings301+4)=mode?5:0;
            *mem(settings301+5)=5;
            *mem(settings301+6)=mode?20:5;
            *mem(settings301+7)=5;
#if !GA2_FAMILY_IS(A)
            for (uint32_t m=0;m<2;++m) {
                *mem(switchTab301[GA2_DISC]+m)=static_cast<uint8_t>(17+m);
                *mem(commandTab301[GA2_DISC]+m)=static_cast<uint8_t>(33+m);
                for (uint32_t tab : {levelTab301[GA2_DISC],stereoTab301[GA2_DISC],
                                     channelTab301[GA2_DISC],movieTab301[GA2_DISC]})
                    *mem(tab+m)=m?50:200;
            }
#if GA2_DISC_IS(EIGOU_1)
            put32(0x2e759c,mode); put32(0x309dcc,1024); put32(0x309dd0,512);
#endif
#endif
        }
        void sound301(bool guest, uint32_t mode)
        {
            World world;
            seedSound301(world,mode);
            onThread(world,[&](R5900Context &c, PS2Runtime &) {
                ::ga2::g_env.ctx=&c;
#if GA2_FAMILY_IS(A)
                if (guest) (void)enter<&Game_ApplyDirectSoundSettings_C06783>(kAddr_Game_ApplyDirectSoundSettings_C06783,c,world.runtime,{settings301});
                else { c.pc=0x400100; Game_ApplyDirectSoundSettings_C06783(gptr<const uint8_t>(settings301)); }
#else
                if (guest) (void)enter<&Game_ApplySoundSettings_C01559>(kAddr_Game_ApplySoundSettings_C01559,c,world.runtime,{settings301});
                else { c.pc=0x400100; Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings301)); }
#endif
            });
            uint32_t at=send301+0x800;
            GA2T_CHECK(half(at)==8 && half(at+2)==4);
#if GA2_FAMILY_IS(A)
            GA2T_CHECK(get32(at+4)==(mode?0u:1u));
            const uint32_t first=mode?4096:0x999, second=0xccc;
            const uint32_t channel=mode?2048:1024;
            const uint32_t movie=0x3fff;
#else
            GA2T_CHECK(get32(at+4)==17+mode);
            at+=8;
            GA2T_CHECK(half(at)==0x37 && half(at+2)==4 && get32(at+4)==33+mode);
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t second=mode?614:1228;
            const uint32_t channel=mode?512:1024;
#else
            const uint32_t second=mode?2048:4096;
            const uint32_t channel=1024;
#endif
            const uint32_t first=mode?2048:2457;
            const uint32_t movie=mode?8191:16383;
#endif
            at+=8;
            for (uint32_t i=0;i<15;++i,at+=12) {
                GA2T_CHECK(half(at)==6 && half(at+2)==8 && get32(at+4)==i && get32(at+8)==channel);
            }
            GA2T_CHECK(half(kData_Tab_GroupVolumeLeft_t198)==second);
            GA2T_CHECK(half(kData_Tab_GroupVolumeRight_t198)==second);
            GA2T_CHECK(half(kData_Tab_GroupVolumeLeft_t198+2)==first);
            GA2T_CHECK(half(kData_Tab_GroupVolumeRight_t198+2)==first);
            const uint32_t m=get32(movieWord301), pad=get32(movieWord301-4);
            GA2T_CHECK(m!=0 && pad!=0);
            GA2T_CHECK(get32(m+8)==movie && get32(pad+8)==1);
        }
    }
    int runW301Sound()
    {
        const int before=counters().failures;
        for (bool guest : {false,true})
            for (uint32_t mode : {0u,1u}) sound301(guest,mode);
        return counters().failures-before;
    }
    GA2T_REGISTER(runW301Sound);
}
GA2_END_DISC_NS
