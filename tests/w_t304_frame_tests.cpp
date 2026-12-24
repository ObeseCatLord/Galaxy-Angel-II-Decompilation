// t304: frame service initialization and repeat steps.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t119.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t bg=0xa00000u,timed=0xa10000u,bank=0xa20000u,movie=0xa30000u,
                   send=0xa40000u,sendB=0xa42000u,records=0xa44000u,recordsB=0xa45000u,
                   voices=0xa46000u,head=0xa47000u;
constexpr uint32_t bgWord[]={0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
constexpr uint32_t timedWord[]={0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
constexpr uint32_t movieWord[]={0x2d3d80u,0x2f0380u,0x2d5880u,0x2fe480u,0x2f1440u};
constexpr uint32_t handleWord[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
void frame304(bool guest,bool lazy)
{
    Env env;
    if(!env.ok) return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedDefaultHeap();
    std::memset(mem(bg),0,0xe000u);
    std::memset(mem(timed),0,0x1000u);
    std::memset(mem(bank),0,0x2000u);
    std::memset(mem(movie),0,0x100u);
    std::memset(mem(voices),0,0x200u);
    put32(bgWord[GA2_DISC],bg);
    put32(timedWord[GA2_DISC],timed);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t bgOff=0x7810u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t bgOff=0x8350u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t bgOff=0xd850u;
#else
    constexpr uint32_t bgOff=0xab50u;
#endif
    put32(bg+bgOff+0x30u,0xffffffffu);
    put32(kData_Ptr_2badf0_t119,bank);
    put32(kData_Word_VoiceManager_t227,voices);
    put32(kData_Word_VoiceReportLeft_t227,1u);
    put32(kData_Word_VoiceReportRight_t227,2u);
    put32(kData_Obj_SoundList_t222,head);
    put32(kData_Obj_SoundList_t222+4u,head);
    put32(head,head);
    put32(kData_Word_ScreamIndex_t200,0u);
    put32(kData_Ptr_ScreamSend_t200,send);
    put32(kData_Ptr_ScreamSend_t200+4u,sendB);
    std::memset(mem(send),0,0x100u);
    std::memset(mem(records),0,0x100u);
    put32(kData_Word_ScreamFree_t200,0xff0u);
    put32(kData_Word_ScreamFree_t200+4u,0xff0u);
    put32(kData_Ptr_ScreamRecords_t200,records);
    put32(kData_Ptr_ScreamRecords_t200+4u,recordsB);
    put32(kData_Word_ScreamHold_t200,1u);
    put32(kData_Word_ScreamPending_t200,0u);
    put32(kData_Word_ScreamQuiet_t200,1u);
    put32(kData_Word_ScreamLoadPending_t190,0u);
    put32(movieWord[GA2_DISC],lazy?0u:movie);
    put32(handleWord[GA2_DISC],0u);
    env.prepare();
    const auto result=invoke<&CGameFrame_vfn_2>(env,guest,kAddr_CGameFrame_vfn_2,gptr<void>(bg),0.25f);
    GA2T_CHECK(result==1u);
    GA2T_CHECK(get32(movieWord[GA2_DISC])!=0u);
    if(!lazy) GA2T_CHECK(get32(movieWord[GA2_DISC])==movie);
    GA2T_CHECK(get32(handleWord[GA2_DISC])!=0u);
    GA2T_CHECK(get32(send+0x10u)==0x00040027u);
    GA2T_CHECK(get32(send+0x14u)==0u);
    GA2T_CHECK(get32(send+0x18u)==0x00040027u);
    GA2T_CHECK(get32(send+0x1cu)==1u);
    GA2T_CHECK(env.preserved());
}
}
int runW304Frame()
{
    for(unsigned i=0;i<4u;++i) frame304((i&1u)!=0u,(i&2u)!=0u);
    return 0;
}
GA2T_REGISTER(runW304Frame);
}
GA2_END_DISC_NS
