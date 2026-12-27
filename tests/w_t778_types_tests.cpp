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
struct Stop778
{
};
void terminate778(unsigned n, R5900Context *)
{
    if (n == 3u)
        throw Stop778{};
}
constexpr uint32_t entries778[] = {0x2641c0u, 0x27fdc8u, 0x265c70u, 0x28cb48u, 0x280e38u};
template <unsigned Which> void exercise778(bool guest)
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
    constexpr uint32_t ex = 0xa30000u, top = 0xa40000u;
    constexpr uint32_t types[] = {0x839860u, 0x557420u, 0x83b4f0u, 0x565cc0u, 0x5588a0u};
    constexpr uint32_t vtables[] = {0x2d6730u, 0x2f2f48u, 0x2d8278u, 0x301188u, 0x2f4008u};
    constexpr uint32_t destructors[] = {0x298440u, 0x2b48f8u, 0x299f50u, 0x2c2968u, 0x2b5978u};
    const auto type = types[GA2_DISC] - (Which ? 16u : 0u);
    put32(type, 1u);
    d1::seedNewlibHeap(top, 0x4000u);
    auto &scheduler = env.scope.runtime.eeScheduler();
    const int lock = scheduler.createSemaphore(1, 1, 0u, 0u), sema = scheduler.createSemaphore(1, 1, 0u, 0u);
    put32(kData_HeapLockOwner, 0xffffffffu);
    put32(kData_HeapLockDepth, 0u);
    put32(kData_HeapLockSema, static_cast<uint32_t>(lock));
    put32(kData_Word_FrameObjectSema_t215, static_cast<uint32_t>(sema));
    put32(kData_Ptr_FrameObjects_t215, 0u);
    put32(kData_Word_EhInfoFn_t111, stubAddress(0));
    put32(kData_Ptr_TerminateHandler_t184, stubAddress(3));
    stubs().results[0] = {ex, ex};
    stubs().effect = &terminate778;
    bool stopped = false;
    try
    {
        if constexpr (Which == 0)
            invoke<&Libc_RaiseType_C05598>(env, guest, entries778[GA2_DISC]);
        if constexpr (Which == 1)
            invoke<&Libc_RaiseType_C05599>(env, guest, entries778[GA2_DISC] + 0x68u);
        if constexpr (Which == 2)
            invoke<&Libc_TypeWord_C05601>(env, guest, entries778[GA2_DISC] + 0x108u, uint64_t{0});
    }
    catch (const Stop778 &)
    {
        stopped = true;
    }
    stubs().effect = nullptr;
    GA2T_CHECK(stopped);
    const auto record = get32(ex + 8u);
    GA2T_CHECK(record > top && record < top + 0x4000u);
    if (record > top && record < top + 0x4000u)
    {
        GA2T_CHECK(get32(record + 12u) == type);
        GA2T_CHECK(get32(record + 16u) == destructors[GA2_DISC] + (Which ? 0x98u : 0u));
        GA2T_CHECK(get32(record + 8u) == top + 8u);
        GA2T_CHECK(get32(top + 8u) == vtables[GA2_DISC] - (Which ? 0x20u : 0u));
    }
}
} // namespace
int runW778C05598()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        exercise778<0>(guest);
    return ::ga2test::counters().failures - before;
}
int runW779C05599()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        exercise778<1>(guest);
    return ::ga2test::counters().failures - before;
}
int runW780C05601()
{
    const auto before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        exercise778<2>(guest);
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            continue;
        clearArena();
        env.prepare();
        constexpr uint64_t arg = 0x100900000ull;
        put32(0x900000u, 0x900100u);
        put32(0x900104u, stubAddress(1));
        put32(0x900200u, 0x12345678u);
        stubs().results[1] = {0x900200u};
        const auto result = invoke<&Libc_TypeWord_C05601>(env, guest, entries778[GA2_DISC] + 0x108u, arg);
        GA2T_CHECK(result == 0x12345678u);
        GA2T_CHECK(stubs().seen.size() == 1u && stubs().seen[0].a0 == arg);
        GA2T_CHECK(env.preserved());
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW778C05598);
GA2T_REGISTER(runW779C05599);
GA2T_REGISTER(runW780C05601);
} // namespace tests
GA2_END_DISC_NS
