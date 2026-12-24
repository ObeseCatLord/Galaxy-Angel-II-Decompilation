// Wave 74: synthetic path reader, cache index and scream bank state cases.
#include "ga2gen.h"
#include "../src/common/w_t300_framework_math.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include "w_t194_support.h"
#include "ga2/data_addr_wave_t10.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t107.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace ::t115test;
    using ::ga2::gptr;
    constexpr uint32_t obj=0x00900000u, name=0x00910000u, dst=0x00920000u;
    constexpr uint32_t hook[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};

    void reader300(bool guest)
    {
        Env env;
        if (!env.ok) return;
        env.prepare();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        std::memcpy(mem(name),"ABC",4);
        put32(kData_Word_TextFd_t205,0xffffffffu);
        put32(hook[GA2_DISC],stubAddress(0));
        put32(hook[GA2_DISC]+4u,0x1234u);
        stubs().results[0]={42u};
        const auto n=invoke<&Common_ReadPath_C00151>(env,guest,kAddr_Common_ReadPath_C00151,
            gptr<const char>(name),gptr<void>(dst),64ll);
        GA2T_CHECK(n==42u && stubs().seen.size()==1u);
        if (!stubs().seen.empty()) {
            const auto &s=stubs().seen[0];
            GA2T_CHECK(s.a1==dst && s.a2==64u && s.a3==0x1234u);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(static_cast<uint32_t>(s.a0))),"abc")==0);
        }
        std::memcpy(mem(name),"dir/",5);
        GA2T_CHECK(invoke<&Common_ReadPath_C00151>(env,guest,kAddr_Common_ReadPath_C00151,
            gptr<const char>(name),gptr<void>(dst),64ll)==~0ull);
        GA2T_CHECK(stubs().seen.size()==1u);
        GA2T_CHECK(!guest || env.preserved());
    }
    void index300(bool guest)
    {
        Env env;
        if (!env.ok) return;
        env.prepare();
        std::memset(mem(kData_NamedTables),0,0x140u);
        put32(kData_SortedNames_2b6518,0u);
        std::memcpy(mem(name),"missing",8);
        put32(obj,0xffffffffu);
        GA2T_CHECK(invoke<&Common_SetCachedPath_C00227>(env,guest,kAddr_Common_SetCachedPath_C00227,
            gptr<uint32_t>(obj),gptr<const char>(name),gptr<void>(0u),0ull,0ull)==0u);
        GA2T_CHECK(get32(obj)==0xffffffffu);
        constexpr uint32_t descriptor=0x00930000u;
        put32(descriptor,name);
        put32(kData_NamedTables,descriptor);
        put32(kData_NamedTables+0x10,2u);
        GA2T_CHECK(invoke<&Common_SetCachedPath_C00227>(env,guest,kAddr_Common_SetCachedPath_C00227,
            gptr<uint32_t>(obj),gptr<const char>(name),gptr<void>(0u),0ull,0ull)==1u);
        GA2T_CHECK(get32(obj)==0u && get32(kData_NamedTables+0x10)==3u);
        GA2T_CHECK(!guest || env.preserved());
    }
    void bank300(bool guest)
    {
        Env env;
        if (!env.ok) return;
        env.prepare();
        std::memset(mem(obj),0,0x120);
        std::memcpy(mem(name),"bank",5);
        std::memcpy(mem(obj+0x1c),"bank",5);
        put32(obj,3u);
        const auto run=[&](uint64_t force) {
            return invoke<&C00785>(env,guest,kAddr_C00785,gptr<void>(obj),gptr<const char>(name),1ull,force);
        };
        GA2T_CHECK(run(0ull)==1u && get32(obj)==3u);
        put32(obj,1u);
        GA2T_CHECK(run(0x100000000ull)==0u && get32(obj)==1u);
        std::memset(mem(name),'x',0x80u); *mem(name+0x80)=0;
        GA2T_CHECK(run(0ull)==0u && get32(obj)==1u);
        GA2T_CHECK(!guest || env.preserved());
    }
}
// Observe the constructor while the CD client is waiting for its first IOP bind.
// This covers the pre-display state. The complete boot requires the gameplay runtime.
int runW300FrameworkBind()
{
    namespace io = t194test;
    const int before=::ga2test::counters().failures;
    constexpr uint32_t address=0x00988000u;
    constexpr uint32_t tables[]={0x2d3d68u,0x2f0368u,0x2d5868u,0x2fe468u,0x2f1428u};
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
    const uint32_t cd=kData_Obj_CdInitClient_t194;
    std::memset(io::mem(cd),0,0x30u);
    std::memset(io::mem(address),0xa5,0x200u);
    bool observed=false;
    world.run([&](R5900Context &c,PS2Runtime &) {
        io::set(c,29u,io::kSp);
        io::set(c,31u,io::kReturnTo);
        ::ga2::g_env.ctx=&c;
        (void)sceSifSetReg(0xffffffff80000000ull,io::kServer);
        c.pc=io::kReturnTo;
        CFramework_Init_C00296(::ga2::gptr<void>(address));
    },[&](R5900Context &,PS2Runtime &rt) {
        const int sem=static_cast<int>(io::get32(cd+8u));
        const uint32_t packet=io::get32(cd);
        GA2T_CHECK(sem>0 && rt.eeScheduler().semaphore(sem) && world.waiters(sem)==1u);
        GA2T_CHECK(packet && io::get32(packet+0x20u)==0x80000592u);
        GA2T_CHECK(io::get32(address)==tables[GA2_DISC]);
        GA2T_CHECK(io::get32(address+0x18u)==0u);
        GA2T_CHECK(io::get32(address+0x1cu)==(GA2_FAMILY_IS(A)?4u:6u));
        GA2T_CHECK(io::get32(address+0x20u)==1u && io::get32(kData_Word_2cf774)==1u);
        GA2T_CHECK(io::get32(address+0x24u)==0xa5a5a5a5u);
        observed=true;
        rt.eeScheduler().requestStop();
    },2);
    GA2T_CHECK(observed);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW300FrameworkBind);

int runW300Functions()
{
    const int before=::ga2test::counters().failures;
    GA2T_CHECK(t300framework::clockSeed(0x24u,0x12u,0x31u)==4375u);
    GA2T_CHECK(t300framework::clockSeed(0x00u,0x01u,0x01u)==3661u);
    for (bool guest : {false,true}) {
        reader300(guest); index300(guest); bank300(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW300Functions);
}
GA2_END_DISC_NS
