// Eigou-1 C01005: title initialization with a pre-existing galaxy scene.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t194_support.h"
#include "w_t185_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_DISC_IS(EIGOU_1)
namespace {
using namespace t194test;
using ::ga2::gptr;
constexpr uint32_t title=0xb00000, galaxy=0xb10000, scene=0xb20000;
constexpr uint32_t sound=0xa00000, stereo=0xa10000, pad=0xa20000, movie=0xa30000;
constexpr uint32_t send=0xa40000, records=0xa42000;
void title381(bool guest)
{
    World world;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedPrinter(world.runtime);
    t185test::seedStdout();
    std::memset(mem(title),0xa5,0x1c);
    std::memset(mem(galaxy),0,0x20);
    std::memset(mem(scene),0,0xaf00);
    std::memset(mem(sound),0,0x1000);
    std::memset(mem(stereo),0,0xe000);
    std::memset(mem(pad),0,0x20);
    std::memset(mem(movie),0,0x10);
    std::memset(mem(send),0,0x1200);
    std::memset(mem(records),0,0x400);
    put32(0x2fe2e8,galaxy); put32(galaxy+0x1c,scene);
    put32(0x2e759c,1); // C01005 clears this before applying the sound settings.
    put32(0x2e0e60,sound); put32(0x2e0e70,stereo);
    put32(stereo+0xd880,0xffffffffu);
    put32(0x2fe480,pad); put32(0x2fe484,movie);
    put32(kData_Word_ScreamIndex_t200,0);
    put32(kData_Ptr_ScreamSend_t200,send); put32(kData_Ptr_ScreamRecords_t200,records);
    put32(kData_Word_ScreamFree_t200,0x800); put32(kData_Word_ScreamHold_t200,1);
    put32(kData_Word_ScreamPending_t200,0); put32(kData_Word_ScreamLoadPending_t190,0);
    put32(kData_Word_ScreamQuiet_t200,1);
    std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
    std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
    const uint32_t settings=scene+0xae98;
    *mem(settings+1)=1; *mem(settings+2)=1;
    *mem(settings+4)=5; *mem(settings+5)=5;
    *mem(settings+6)=5; *mem(settings+7)=5;
    *mem(0x2e7591)=18; *mem(0x2e7589)=34;
    for(uint32_t table : {0x2e7568u,0x2e7570u,0x2e7578u,0x2e7580u}) *mem(table+1)=50;
    put32(0x309dcc,1024); put32(0x309dd0,512);
    onThread(world,[&](R5900Context &ctx,PS2Runtime &runtime) {
        ::ga2::g_env.ctx=&ctx;
        if(guest) (void)::t169test::enter<&C01005>(kAddr_C01005,ctx,runtime,{title});
        else { ctx.pc=0x400100; C01005(gptr<void>(title)); }
    });
    GA2T_CHECK(get32(title)==0xa5a5a5a5u && get32(title+0x18)==0xa5a5a5a5u);
    GA2T_CHECK(get32(title+4)==0x2fea98 && get32(title+8)==1);
    GA2T_CHECK(get32(title+0xc)==0 && get32(title+0x10)==0 && get32(title+0x14)==0);
    GA2T_CHECK(get32(0x2e759c)==0 && get32(0x2fe2e8)==galaxy && get32(galaxy+0x1c)==scene);
    uint32_t at=send+0x800;
    GA2T_CHECK(half(at)==8 && half(at+2)==4 && get32(at+4)==18); at+=8;
    GA2T_CHECK(half(at)==0x37 && half(at+2)==4 && get32(at+4)==34); at+=8;
    for(uint32_t i=0;i<15;++i,at+=12)
        GA2T_CHECK(half(at)==6 && half(at+2)==8 && get32(at+4)==i && get32(at+8)==512);
    GA2T_CHECK(get32(sound)==1 && get32(stereo)==1);
    GA2T_CHECK(half(kData_Tab_GroupVolumeLeft_t198)==614 && half(kData_Tab_GroupVolumeRight_t198)==614);
    GA2T_CHECK(half(kData_Tab_GroupVolumeLeft_t198+2)==2048 && half(kData_Tab_GroupVolumeRight_t198+2)==2048);
    GA2T_CHECK(get32(movie+8)==8191 && get32(pad+8)==1);
}
}
#endif
int runW381Title()
{
    const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
    title381(false); title381(true);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW381Title);
}
GA2_END_DISC_NS
