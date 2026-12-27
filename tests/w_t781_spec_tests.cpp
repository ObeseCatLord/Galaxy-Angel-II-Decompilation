#include "ga2gen.h"
#include "ga2/data_addr_wave_t111.h"
#include "ga2/data_addr_wave_t184.h"
#include "ga2/data_addr_wave_t215.h"
#include "w_t115_support.h"
#include "w_d1_support.h"
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
struct Stop781
{
    unsigned index;
};
void stop781(unsigned n, R5900Context *)
{
    if (n >= 2u)
        throw Stop781{n};
}
void spec781(bool guest, bool wrapper, int64_t count)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t entries[] = {0x263ff8u, 0x27fc00u, 0x265aa8u, 0x28c980u, 0x280c70u};
    constexpr uint32_t ex = 0xa30000u, record = ex + 0x100u, allowed = ex + 0x200u, type = ex + 0x300u;
    auto &scheduler = env.scope.runtime.eeScheduler();
    const int sema = scheduler.createSemaphore(1, 1, 0u, 0u);
    put32(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
    put32(kData_Ptr_FrameObjects_t215, 0u);
    put32(kData_Word_EhInfoFn_t111, stubAddress(0));
    put32(kData_Ptr_TerminateHandler_t184, stubAddress(3));
    put32(kData_Ptr_UnexpectedHandler_t184, stubAddress(2));
    stubs().results[0] = {ex, ex, ex};
    stubs().effect = &stop781;
    put32(ex + 8u, record);
    put32(record + 8u, 0xabcu);
    put32(record + 12u, type);
    put32(record + 0x14u, 1u);
    put32(allowed, type);
    unsigned seen = 0;
    try
    {
        if (wrapper)
            invoke<&Libc_EmptyExceptionSpec_C05597>(env, guest, entries[GA2_DISC] + 0x1a8u);
        else
            invoke<&Libc_CheckExceptionSpec_C05596>(env, guest, entries[GA2_DISC], count,
                                                    ::ga2::gptr<const uint32_t>(allowed));
    }
    catch (const Stop781 &stop)
    {
        seen = stop.index;
    }
    stubs().effect = nullptr;
    GA2T_CHECK(seen == (count > 0 ? 3u : 2u));
    GA2T_CHECK(get32(record + 0x14u) == (count > 0 ? 0u : 1u));
    GA2T_CHECK(get32(ex + 8u) == record);
    GA2T_CHECK(get64(kStack - (wrapper ? 0x10u : 0u) - 8u) == (wrapper ? entries[GA2_DISC] + 0x1bcu : kReturn));
}
} // namespace
int runW781C05596()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (int64_t n : {int64_t{-1}, int64_t{0}, int64_t{1}, int64_t{0x100000000ll}})
            spec781(guest, false, n);
    return ::ga2test::counters().failures - before;
}
int runW782C05597()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        spec781(guest, true, 0);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW781C05596);
GA2T_REGISTER(runW782C05597);
} // namespace tests
GA2_END_DISC_NS
