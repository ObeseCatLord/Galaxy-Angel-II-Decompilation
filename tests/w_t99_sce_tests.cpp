// Art-free test of _DelayThreadHandler (C05828, wave t99) on a runtime scheduler: the semaphore named by the fourth argument register
// is signalled (the whole register is the id), SYNC and EI run and the result is 0 whatever the first three arguments hold. Expected
// values come from the listing (jal iSignalSema with a0 = a3, sync, ei, v0 = 0).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        struct Scope99
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;

            Scope99()
            {
                ready = runtime.memory().initialize();
                if (!ready)
                    return;
                uint8_t *ram = runtime.memory().getRDRAM();
                auto &scheduler = runtime.eeScheduler();
                scheduler.reset(ram, initial);
                scheduler.bindMainContextForSyscall(initial, ram);
                ctx = scheduler.currentContext();
                if (!ctx)
                    return;
                ::ga2::g_env.runtime = &runtime;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_arena = ram;
            }
            ~Scope99()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };
        constexpr uint32_t kEie99 = 0x00010000u;
    } // namespace

    int runWT99DelayThreadHandler()
    {
        const int before = counters().failures;
        Scope99 scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        auto &scheduler = scope.runtime.eeScheduler();
        const int first = scheduler.createSemaphore(0, 4, 0u, 0u);
        const int second = scheduler.createSemaphore(0, 4, 0u, 0u);
        GA2T_CHECK(first > 0 && second > 0 && first != second);
        if (first <= 0 || second <= 0)
            return counters().failures - before;
        const uint64_t junk = 0x1122334455667788ull;
        // the fourth argument names the semaphore; the first three are not looked at; EI is executed on every call
        scope.ctx->cop0_status &= ~kEie99;
        GA2T_CHECK(_DelayThreadHandler(junk, junk + 1u, junk + 2u, static_cast<uint64_t>(first)) == 0);
        GA2T_CHECK(scheduler.semaphore(first)->count == 1 && scheduler.semaphore(second)->count == 0);
        GA2T_CHECK((scope.ctx->cop0_status & kEie99) != 0u);
        scope.ctx->cop0_status &= ~kEie99;
        GA2T_CHECK(_DelayThreadHandler(static_cast<uint64_t>(second), 0u, 0u, static_cast<uint64_t>(second)) == 0);
        GA2T_CHECK(scheduler.semaphore(first)->count == 1 && scheduler.semaphore(second)->count == 1);
        GA2T_CHECK((scope.ctx->cop0_status & kEie99) != 0u);
        // a second signal of the same semaphore counts again (maximum 4)
        GA2T_CHECK(_DelayThreadHandler(0u, 0u, 0u, static_cast<uint64_t>(first)) == 0);
        GA2T_CHECK(scheduler.semaphore(first)->count == 2);
        // an id that names no semaphore: nothing changes, the result is still 0 and EI still runs
        scope.ctx->cop0_status &= ~kEie99;
        GA2T_CHECK(_DelayThreadHandler(junk, junk, junk, 0x7ffffff0ull) == 0);
        GA2T_CHECK(scheduler.semaphore(first)->count == 2 && scheduler.semaphore(second)->count == 1);
        GA2T_CHECK((scope.ctx->cop0_status & kEie99) != 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT99DelayThreadHandler);
} // namespace tests
GA2_END_DISC_NS
