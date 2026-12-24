// Cold movie startup. The framework must wait for the CD service before
// publishing its singleton or opening the stream.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t207.h"
#include "w_t36_support.h"
#include "w_t194_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
int runW309MovieStart()
{
    namespace io = t194test;
    const int before = ::ga2test::counters().failures;
    constexpr uint32_t movie = 0x00988000u, rec = movie + 0x100u, path = movie + 0x200u;
    constexpr uint32_t heaps[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    io::World world;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    io::seedPrinter(world.runtime);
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
    std::memcpy(io::mem(path),"clip.pss",9u);
    bool observed = false;
    world.run([&](R5900Context &c, PS2Runtime &) {
        io::set(c,29u,io::kSp);
        io::set(c,31u,io::kReturnTo);
        ::ga2::g_env.ctx = &c;
        (void)sceSifSetReg(0xffffffff80000000ull,io::kServer);
        c.pc = io::kReturnTo;
        C00468(::ga2::gptr<void>(movie),::ga2::gptr<const char>(path),320,224);
    },[&](R5900Context &, PS2Runtime &rt) {
        const int sem = static_cast<int>(io::get32(cd+8u));
        const uint32_t packet = io::get32(cd);
        GA2T_CHECK(sem>0 && rt.eeScheduler().semaphore(sem) && world.waiters(sem)==1u);
        GA2T_CHECK(packet && io::get32(packet+0x20u)==0x80000592u);
        GA2T_CHECK(io::get32(rec+0x24u)==320u && io::get32(rec+0x28u)==224u);
        GA2T_CHECK(io::get32(kData_Obj_IpuFeed_t161+0x1a4u)==0x3fffu);
        GA2T_CHECK(io::get32(singleton[GA2_DISC])==0u);
        GA2T_CHECK(io::get32(rec)==0u && io::get32(rec+0x2cu)==0x12345678u);
        observed = true;
        rt.eeScheduler().requestStop();
    },2);
    GA2T_CHECK(observed);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW309MovieStart);
}
GA2_END_DISC_NS
