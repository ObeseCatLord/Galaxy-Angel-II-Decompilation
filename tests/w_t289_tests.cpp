// t289: run the startup sequence with the runtime's EE kernel and synthetic SDK state.
#include "ga2gen.h"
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
        constexpr uint32_t kSp289 = 0x01f00000u, kReturn289 = 0x00401230u;
        constexpr uint32_t kKernelBase289 = 0x10000u;

        void startup289(bool timerReady)
        {
            PS2Runtime runtime;
            const bool initialized = runtime.memory().initialize();
            GA2T_CHECK(initialized);
            if (!initialized) return;
            uint8_t *const ram = runtime.memory().getRDRAM();
            GA2T_CHECK(ram != nullptr);
            if (!ram) return;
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
            put32(kKernelBase289 + 0x20cu, kAddr_FindAddress - 0x40u);
            put32(kKernelBase289 + 0x168u, kAddr_FindAddress - 0x78u);
            const uint32_t table = kData_Word_SyscallTable_t243;
            put32(table + 8u, 0x33u); put32(table + 0xcu, 0x00180000u);
            put32(table + 0x10u, 0x34u); put32(table + 0x14u, 0x00180040u);
            // Keep patch syscall numbers distinct from the kernel services used below.
            const auto pairs = [](uint32_t base, uint32_t count, uint32_t first) {
                for (uint32_t i = 0; i < count; ++i) {
                    put32(base + 8u * i, first + i);
                    put32(base + 8u * i + 4u, 0x00181000u + 4u * i);
                }
            };
            pairs(kData_Tbl_AlarmPatch_t161, 8u, 0x90u);
            pairs(kData_ExecPatchTable_t167, 3u, 0xa0u);
            pairs(kData_Obj_TlbSyscallTable_t179, 8u, 0xb0u);
            put32(kData_TimerState_t177 + 8u, timerReady ? 7u : 0xffffffffu);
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
            scheduler.bindMainContextForSyscall(initial, ram);
            R5900Context *const ctx = scheduler.currentContext();
            GA2T_CHECK(ctx != nullptr);
            if (ctx) {
                ::ga2::abi::setScalarReg(ctx->r[29], kSp289);
                ::ga2::abi::setScalarReg(ctx->r[31], kReturn289);
                ctx->pc = kAddr__InitSys;
                ::ga2::g_env.ctx = ctx;
                ::ga2::abi::callin<&_InitSys, 0u>(ram, ctx, &runtime);
                GA2T_CHECK(ctx->pc == kReturn289 && get(*ctx, 29u) == kSp289);
                GA2T_CHECK(get32(kSp289 - 0x10u) == kReturn289);
                GA2T_CHECK(get32(table) == 0x80010000u);
                uint32_t handler = 0u;
                GA2T_CHECK(runtime.findEeSyscallOverride(0x33u, handler) && handler == 0x00180000u);
                GA2T_CHECK(get32(kData_Word_2d3590_t88) == 0u && get32(kData_Word_2d3594_t88) == 0u);
                bool cleared = true;
                for (uint32_t i = 0; i < 0x200u; ++i)
                    cleared = cleared && ram[kData_Buf_836508_t88 + i] == 0u;
                GA2T_CHECK(cleared && ram[kData_Buf_836508_t88 + 0x200u] == 0x6bu);
                if (timerReady) GA2T_CHECK(get32(kData_TimerState_t177 + 8u) == 7u);
                else GA2T_CHECK(static_cast<int32_t>(get32(kData_TimerState_t177 + 8u)) >= 0);
            }
            ::ga2::g_env = oldEnv;
            ::ga2::g_arena = oldArena;
        }
    }
    int runW289InitSys()
    {
        const int before = ::ga2test::counters().failures;
        startup289(false);
        startup289(true);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW289InitSys);
}
GA2_END_DISC_NS
