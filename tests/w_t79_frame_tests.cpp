// Art-free tests of C04839 (Axl_FrameCountSignal_C04839) on a runtime scheduler: the counter step, the flag and threshold
// tests (64 bit unsigned compare, zero extended threshold word), the signalled semaphore, SYNC/EI and the result. The
// data addresses are the ones the listings of each disc compute (lui/addiu pairs) and are checked against the generated
// header by w_t79_tests.cpp.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t79.h"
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
        struct Scope
        {
            PS2Runtime runtime;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            bool ready = false;

            Scope()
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
            ~Scope()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
        };

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }

        constexpr uint32_t kEie = 0x00010000u;

        struct Case
        {
            int32_t semaWord;   // 0 = use the created semaphore
            bool useSema;       // semaphore word is the created id
            uint32_t flag;
            uint64_t counter, snapshot;
            uint32_t threshold;
            bool expectSignal;
        };

        void testFrame()
        {
            Scope scope;
            GA2T_CHECK(scope.ready && scope.ctx != nullptr);
            if (!scope.ready || !scope.ctx)
                return;
            auto &scheduler = scope.runtime.eeScheduler();
            const Case cases[] = {
                // flag clear: only the counter moves
                {0, true, 0u, 10u, 0u, 0u, false},
                // flag 2 is not 1
                {0, true, 2u, 10u, 0u, 0u, false},
                // below the threshold: the counter + 1 (11) < snapshot + threshold (0 + 12)
                {0, true, 1u, 10u, 0u, 12u, false},
                // at the threshold: 11 >= 11 signals
                {0, true, 1u, 10u, 0u, 11u, true},
                // snapshot and threshold added in 64 bits: 5 + 0x100000000 > 11
                {0, true, 1u, 10u, 5u, 0xffffffffu, false},
                // the threshold word is zero extended (0x80000000 is not negative): 1 < 0x80000000
                {0, true, 1u, 0u, 0u, 0x80000000u, false},
                // 64 bit counter above 32 bits
                {0, true, 1u, 0x1ffffffffull, 0xffffffffull, 0u, true},
                // the unsigned sum wraps: 0xfffffffffffffff0 + 0x20 = 0x10 and 6 < 0x10
                {0, true, 1u, 5u, 0xfffffffffffffff0ull, 0x20u, false},
                // the counter itself wraps to 0 and then is below the snapshot
                {0, true, 1u, 0xffffffffffffffffull, 7u, 0u, false},
                // a negative semaphore word skips everything but the counter
                {-1, false, 1u, 10u, 0u, 0u, false},
                {static_cast<int32_t>(0x80000000u), false, 1u, 10u, 0u, 0u, false},
            };
            for (const Case &c : cases)
            {
                const int sema = scheduler.createSemaphore(0, 4, 0u, 0u);
                GA2T_CHECK(sema > 0);
                if (sema <= 0)
                    return;
                const int32_t word = c.useSema ? sema : c.semaWord;
                W32(kData_Word_2cf77c, static_cast<uint32_t>(word));
                W32(kData_Word_2cf770, c.flag);
                W32(kData_Word_2cf774, c.threshold);
                W64(kData_Counter_7fe0b8, c.counter);
                W64(kData_Word_7fe0c0, c.snapshot);
                scope.ctx->cop0_status &= ~kEie;
                const int32_t r = Axl_FrameCountSignal_C04839();
                GA2T_CHECK(r == 0);
                GA2T_CHECK(R64(kData_Counter_7fe0b8) == c.counter + 1u);
                GA2T_CHECK((scope.ctx->cop0_status & kEie) != 0u);
                GA2T_CHECK(R32(kData_Word_2cf77c) == static_cast<uint32_t>(word) && R32(kData_Word_2cf774) == c.threshold);
                const auto *sm = scheduler.semaphore(sema);
                GA2T_CHECK(sm != nullptr);
                if (c.expectSignal)
                {
                    GA2T_CHECK(R32(kData_Word_2cf770) == 0u);
                    GA2T_CHECK(R64(kData_Word_7fe0c0) == c.counter + 1u);
                    GA2T_CHECK(sm && sm->count == 1);
                    // the kernel call saw the listing's argument registers (50% L1 batch finding)
                    const auto reg = [&](unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(scope.ctx->r[r])); };
                    GA2T_CHECK(reg(5) == kData_Counter_7fe0b8 && reg(7) == kData_Word_7fe0c0 && reg(8) == kData_Word_2cf770);
                    GA2T_CHECK(reg(6) == static_cast<uint64_t>(static_cast<int64_t>(word)));
                }
                else
                {
                    GA2T_CHECK(R32(kData_Word_2cf770) == c.flag);
                    GA2T_CHECK(R64(kData_Word_7fe0c0) == c.snapshot);
                    GA2T_CHECK(sm && sm->count == 0);
                }
            }
            // a second call after the signal: the flag is now 0, so the semaphore stays at 1
            const int sema = scheduler.createSemaphore(0, 4, 0u, 0u);
            W32(kData_Word_2cf77c, static_cast<uint32_t>(sema));
            W32(kData_Word_2cf770, 1u);
            W32(kData_Word_2cf774, 0u);
            W64(kData_Counter_7fe0b8, 100u);
            W64(kData_Word_7fe0c0, 50u);
            (void)Axl_FrameCountSignal_C04839();
            (void)Axl_FrameCountSignal_C04839();
            GA2T_CHECK(scheduler.semaphore(sema)->count == 1 && R64(kData_Counter_7fe0b8) == 102u && R64(kData_Word_7fe0c0) == 101u);
        }
    } // namespace

    int runW79Frame()
    {
        const int before = counters().failures;
        testFrame();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW79Frame);
} // namespace tests
GA2_END_DISC_NS
