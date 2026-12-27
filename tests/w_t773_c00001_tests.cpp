// Process entry on a synthetic EE kernel, stopping at the first registered constructor.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t114.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/ee.h"
#include "ga2/data_addr_wave_t88.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t167.h"
#include "ga2/data_addr_wave_t177.h"
#include "ga2/data_addr_wave_t179.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/data_addr_wave_t243.h"
#include "w_t36_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
constexpr uint32_t kEntry773 = 0x100008u;
constexpr uint32_t kKernelBase773 = 0x10000u;

struct Constructor773
{
};
thread_local uint64_t constructorGp773;
void ctor773(uint8_t *, R5900Context *ctx, PS2Runtime *)
{
    constructorGp773 = ::t36test::get(*ctx, 28u);
    throw Constructor773{};
}
void startup773(bool guest)
{
    PS2Runtime runtime;
    const bool initialized = runtime.memory().initialize();
    GA2T_CHECK(initialized);
    if (!initialized)
        return;
    uint8_t *const ram = runtime.memory().getRDRAM();
    GA2T_CHECK(ram != nullptr);
    if (!ram)
        return;
    const auto oldEnv = ::ga2::g_env;
    uint8_t *const oldArena = ::ga2::g_arena;
    ::ga2::g_arena = ram;
    ::ga2::g_env.rdram = ram;
    ::ga2::g_env.runtime = &runtime;
    using namespace ::t36test;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    // FindAddress searches KSEG0 for these two kernel references.
    put32(kKernelBase773 + 0x20cu, kAddr_FindAddress - 0x40u);
    put32(kKernelBase773 + 0x168u, kAddr_FindAddress - 0x78u);
    const uint32_t table = kData_Word_SyscallTable_t243;
    put32(table + 8u, 0x33u);
    put32(table + 0xcu, 0x00180000u);
    put32(table + 0x10u, 0x34u);
    put32(table + 0x14u, 0x00180040u);
    // Keep patch syscall numbers distinct from the kernel services used below.
    const auto pairs = [](uint32_t base, uint32_t count, uint32_t first) {
        for (uint32_t i = 0; i < count; ++i)
        {
            put32(base + 8u * i, first + i);
            put32(base + 8u * i + 4u, 0x00181000u + 4u * i);
        }
    };
    pairs(kData_Tbl_AlarmPatch_t161, 8u, 0x90u);
    pairs(kData_ExecPatchTable_t167, 3u, 0xa0u);
    pairs(kData_Obj_TlbSyscallTable_t179, 8u, 0xb0u);
    put32(kData_TimerState_t177 + 8u, 7u);
    // The thread service is already initialized; avoid starting a guest entry
    // for which this art-free runtime has no game code.
    put32(kData_Word_InitThreadId_t183, 1u);
    put32(kData_Word_2d3590_t88, 0x12345678u);
    put32(kData_Word_2d3594_t88, 0x87654321u);
    std::memset(ram + kData_Buf_836508_t88, 0x5a, 0x200u);
    ram[kData_Buf_836508_t88 + 0x200u] = 0x6bu;

    R5900Context initial{};
    auto &scheduler = runtime.eeScheduler();
    scheduler.reset(ram, initial);
    // Keep the single boot thread running through the BSS clear.
    scheduler.holdCheckpoints(true);
    scheduler.bindMainContextForSyscall(initial, ram);
    R5900Context *const ctx = scheduler.currentContext();
    GA2T_CHECK(ctx != nullptr);
    if (ctx)
    {
        constexpr uint32_t begin[] = {0x4e6480u, 0x504000u, 0x4e8100u, 0x512880u, 0x505480u};
        constexpr uint32_t end[] = {0x83991cu, 0x5574dcu, 0x83b5acu, 0x565d7cu, 0x55895cu};
        constexpr uint32_t global[] = {0x4ee3f0u, 0x50bf70u, 0x4f0070u, 0x51a7f0u, 0x50d3f0u};
        constexpr uint32_t start = begin[GA2_DISC], limit = end[GA2_DISC], hook = 0x001810f0u;
        put32(start - 4u, 0xaceb00cu);
        put32(start, 0xbadu);
        put32(limit - 4u, 0xbadu);
        put32(limit, 0xc0deu);
        put32(kData_Flag_82fb18_t120, 0xabu);
        put32(kData_Table_2b6070_t114, 1u);
        put32(kData_Table_2b6070_t114 + 4u, hook);
        const auto old = runtime.hasFunction(hook) ? runtime.lookupFunction(hook) : PS2Runtime::RecompiledFunction{};
        GA2T_CHECK(runtime.registerFunction(hook, &ctor773));
        ctx->pc = kEntry773;
        ctx->f[28] = 42.f;
        ctx->f_acc = 3.f;
        ctx->sa = 17;
        ::ga2::g_env.ctx = ctx;
        constructorGp773 = 0;
        bool called = false;
        try
        {
            if (guest)
                ::ga2::abi::callin<&Common_ProcessEntry_C00001, 0u>(ram, ctx, &runtime);
            else
                Common_ProcessEntry_C00001();
        }
        catch (const Constructor773 &)
        {
            called = true;
        }
        runtime.registerFunction(hook, old);
        GA2T_CHECK(called);
        GA2T_CHECK(get32(start - 4u) == 0xaceb00cu && get32(limit) == 0xc0deu);
        GA2T_CHECK(get32(start) == 0u && get32(limit - 4u) == 0u);
        GA2T_CHECK(get32(kData_Flag_82fb18_t120) == 1u);
        GA2T_CHECK(get32(table) == 0x80010000u);
        GA2T_CHECK(constructorGp773 == global[GA2_DISC]);
        GA2T_CHECK(ctx->f[28] == 0.f && ctx->f_acc == 0.f && ctx->sa == 0u);
        GA2T_CHECK((ctx->cop0_status & 0x10000u) != 0u);
    }
    ::ga2::g_arena = oldArena;
    ::ga2::g_env = oldEnv;
}
} // namespace
int runW773C00001()
{
    const auto before = ::ga2test::counters().failures;
    startup773(false);
    startup773(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW773C00001);
} // namespace tests
GA2_END_DISC_NS
