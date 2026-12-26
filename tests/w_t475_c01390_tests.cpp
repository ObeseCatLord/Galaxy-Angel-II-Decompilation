// Cold movie startup. The framework must wait for the CD service before
// publishing its singleton or opening the stream.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t44_idx_env.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t207.h"
#include "w_t36_support.h"
#include "w_t194_support.h"
#include <cstring>
#include <cstdio>

GA2_BEGIN_DISC_NS
namespace tests
{
int runW475C01390()
{
    namespace io = t194test;
    const int before = ::ga2test::counters().failures;
    constexpr uint32_t movie = 0x00988000u, rec = movie + 0x100u;
    constexpr uint32_t heaps[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    constexpr uint32_t entry[]{0x154008u,0x157f20u,0x154900u,0x159ee8u,0x158d90u};
    constexpr uint32_t paths[]{0x2de8b8u,0x2fb418u,0x2e0468u,0x309808u,0x2fc838u};
    constexpr uint32_t sections[]{0x2de8c8u,0x2fb428u,0x2e0478u,0x309818u,0x2fc848u};
    constexpr uint32_t keys[]{0x2de8d0u,0x2fb430u,0x2e0480u,0x309820u,0x2fc850u};
    constexpr uint32_t formats[]{0x2de8d8u,0x2fb438u,0x2e0488u,0x309828u,0x2fc858u};
    constexpr uint32_t movieSlots[]{0x2d3d84u,0x2f0384u,0x2d5884u,0x2fe484u,0x2f1444u};
    for(bool guest:{false,true}) {
    io::World world;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    io::seedPrinter(world.runtime);
    constexpr uint32_t header=0xb00000u,record=header+0x100u,bytes=header+0x200u;
    const auto text=[](uint32_t at,const char *x){std::memcpy(io::mem(at),x,std::strlen(x)+1u);};
    const char idx[]="[MOVIE]\nBASE=test/\n#0=other.pss\n#2=clip.pss\n";
    text(paths[GA2_DISC],"movie.idx");text(sections[GA2_DISC],"MOVIE");
    text(keys[GA2_DISC],"BASE");text(formats[GA2_DISC],"%s%s");text(bytes,idx);
    std::memset(io::mem(kData_NamedTables),0,0x140u);
    io::put32(kData_NamedTables+4u,header);io::put32(kData_NamedTables+8u,record);
    io::put32(kData_NamedTables+0xcu,bytes);io::put32(kData_NamedTables+0x24u,1u);
    io::put32(header+4u,1u);io::put32(record,paths[GA2_DISC]);io::put32(record+4u,0u);
    io::put32(record+8u,sizeof(idx)-1u);io::put32(record+12u,0u);
    io::put32(movieSlots[GA2_DISC],movie);
    io::seedPackets(16u);
    io::put32(kData_Word_SifRpcInitialized_t187,1u);
    io::put32(kData_Word_CdNcmdSema_t107,0xffffffffu);
    io::put32(kData_Word_CdScmdSema_t107,0xffffffffu);
    io::put32(kData_Word_CdRcmdSema_t107,0xffffffffu);
    const uint32_t cd = kData_Obj_CdInitClient_t194;
    std::memset(io::mem(cd),0,0x30u);
    ::t36test::seedHeap(heaps[GA2_DISC],0xc00000u,0x40000u);
    io::put32(singleton[GA2_DISC],0u);
    io::put32(kData_Obj_AxlMs_t207+0x1ccu,0xffffffffu);
    io::put32(kData_Obj_AxlMs_t207+0x1d0u,0xffffffffu);
    io::put32(kData_Obj_AxlMs_t207+0x1d4u,2u);
    io::put32(kData_Word_IpuFeedSema_t161,0xffffffffu);
    std::memset(io::mem(movie),0,0x300u);
    io::put32(movie+4u,rec);
    io::put32(rec+0x2cu,0x12345678u);

    uint32_t savedLink=io::kReturnTo;
#ifdef runNative
    // Typed original calls return through the ABI's callout trampoline.
    if(!guest && ::origcheck::find(reinterpret_cast<void *>(&C01390)))
        savedLink=::ga2::abi::kCalloutReturnPc;
#endif
    bool observed = false;
    world.run([&](R5900Context &c, PS2Runtime &rt) {
        io::set(c,29u,io::kSp);
        io::set(c,31u,io::kReturnTo);
        ::ga2::g_env.ctx = &c;
        (void)sceSifSetReg(0xffffffff80000000ull,io::kServer);
        c.pc = io::kReturnTo;
        if(guest) (void)::t169test::enter<&C01390>(entry[GA2_DISC],c,rt,{0x990000u,2u});
        else C01390(::ga2::gptr<void>(0x990000u),2u);
    },[&](R5900Context &, PS2Runtime &rt) {
        const int sem = static_cast<int>(io::get32(cd+8u));
        const uint32_t packet = io::get32(cd);
        GA2T_CHECK(sem>0 && rt.eeScheduler().semaphore(sem) && world.waiters(sem)==1u);
        GA2T_CHECK(packet && io::get32(packet+0x20u)==0x80000592u);
        GA2T_CHECK(io::get32(rec+0x24u)==640u && io::get32(rec+0x28u)==480u);
        GA2T_CHECK(io::get32(kData_Obj_IpuFeed_t161+0x1a4u)==0x3fffu);
        GA2T_CHECK(io::get32(singleton[GA2_DISC])==0u);
        GA2T_CHECK(io::get32(rec)==0u && io::get32(rec+0x2cu)==0x12345678u);
        GA2T_CHECK(io::get32(movieSlots[GA2_DISC])==movie);
        if(std::memcmp(io::mem(io::kSp-0xc0u),"test/clip.pss",14u)) std::fprintf(stderr,"movie handoff path [%.64s]\n",reinterpret_cast<const char*>(io::mem(io::kSp-0xc0u)));
        GA2T_CHECK(std::memcmp(io::mem(io::kSp-0xc0u),"test/clip.pss",14u)==0);
        GA2T_CHECK(io::get32(io::kSp-8u)==savedLink);
        observed = true;
        rt.eeScheduler().requestStop();
    },2);
    GA2T_CHECK(observed);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW475C01390);
}
GA2_END_DISC_NS
