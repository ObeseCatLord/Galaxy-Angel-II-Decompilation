// Art-free tests of the SDK functions of wave t88 (compiled once per disc) that touch semaphores, interrupts and memset: C06029 (two
// word clears and memset), the libcdvd callback C05198 (iSignalSema) and cdvd_exit C05201 (SignalSema, DeleteSema, DIntr, EIntr,
// Common_C05855). They run on a runtime scheduler (as tests/w_t79_frame_tests.cpp) with real semaphores whose counts and existence the
// checks read; the data addresses are the literals of each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t88.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        // (the state words) base: zettai 0x2cfd94 .. 0x2cfde4; the literals are lui + immediate of each listing
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEnable = 0x2cfd94u, kSema0 = 0x2cfda0u, kSemaA = 0x2cfda8u, kSemaB = 0x2cfdacu, kSemaC = 0x2cfdb0u,
                           kFlag = 0x2cfdb4u, kState = 0x2cfde0u, kCopy = 0x2cfde4u, kEnable2 = 0x825a40u;
        constexpr uint32_t kClear1 = 0x2d3590u, kClear2 = 0x2d3594u, kBuffer = 0x836508u;
        constexpr uint32_t kNegTable = 0x8309e4u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEnable = 0x2ec394u, kSema0 = 0x2ec3a0u, kSemaA = 0x2ec3a8u, kSemaB = 0x2ec3acu, kSemaC = 0x2ec3b0u,
                           kFlag = 0x2ec3b4u, kState = 0x2ec3e0u, kCopy = 0x2ec3e4u, kEnable2 = 0x543580u;
        constexpr uint32_t kClear1 = 0x2efb90u, kClear2 = 0x2efb94u, kBuffer = 0x554048u;
        constexpr uint32_t kNegTable = 0x54e524u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEnable = 0x2d1894u, kSema0 = 0x2d18a0u, kSemaA = 0x2d18a8u, kSemaB = 0x2d18acu, kSemaC = 0x2d18b0u,
                           kFlag = 0x2d18b4u, kState = 0x2d18e0u, kCopy = 0x2d18e4u, kEnable2 = 0x8276c0u;
        constexpr uint32_t kClear1 = 0x2d5090u, kClear2 = 0x2d5094u, kBuffer = 0x838188u;
        constexpr uint32_t kNegTable = 0x832664u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEnable = 0x2fa494u, kSema0 = 0x2fa4a0u, kSemaA = 0x2fa4a8u, kSemaB = 0x2fa4acu, kSemaC = 0x2fa4b0u,
                           kFlag = 0x2fa4b4u, kState = 0x2fa4e0u, kCopy = 0x2fa4e4u, kEnable2 = 0x551e00u;
        constexpr uint32_t kClear1 = 0x2fdc90u, kClear2 = 0x2fdc94u, kBuffer = 0x5628c8u;
        constexpr uint32_t kNegTable = 0x55cda4u;
#else
        constexpr uint32_t kEnable = 0x2ed454u, kSema0 = 0x2ed460u, kSemaA = 0x2ed468u, kSemaB = 0x2ed46cu, kSemaC = 0x2ed470u,
                           kFlag = 0x2ed474u, kState = 0x2ed4a0u, kCopy = 0x2ed4a4u, kEnable2 = 0x544a00u;
        constexpr uint32_t kClear1 = 0x2f0c50u, kClear2 = 0x2f0c54u, kBuffer = 0x5554c8u;
        constexpr uint32_t kNegTable = 0x54f9a4u;
#endif
        static_assert(kData_Word_2cfd94_t88 == kEnable && kData_Word_2cfda0_t88 == kSema0 && kData_Word_2cfda8_t88 == kSemaA);
        static_assert(kData_Word_2cfdac_t88 == kSemaB && kData_Word_2cfdb0_t88 == kSemaC && kData_Word_2cfdb4_t88 == kFlag);
        static_assert(kData_Word_2cfde0_t88 == kState && kData_Word_2cfde4_t88 == kCopy && kData_Word_825a40_t88 == kEnable2);
        static_assert(kData_Word_2d3590_t88 == kClear1 && kData_Word_2d3594_t88 == kClear2 && kData_Buf_836508_t88 == kBuffer);

        constexpr uint32_t kEie = 0x00010000u;

        // A runtime scheduler whose RDRAM is the arena: the semaphore natives reach it through the call environment.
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
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
    }

    // ------------------------------------------------------------------------------------------------ C06029
    int runW88ClearStateAndBuffer()
    {
        const int before = counters().failures;
        installArena();
        const auto oldCtx = ::ga2::g_env.ctx;
        const auto oldRdram = ::ga2::g_env.rdram;
        installContext();
        for (const bool aligned : {true, false})
        {
            std::memset(mem(kBuffer - 0x40u), 0xA5, 0x300);
            W32(kClear1, 0x11111111u);
            W32(kClear2, 0x22222222u);
            const auto image = std::vector<uint8_t>(mem(kBuffer - 0x40u), mem(kBuffer - 0x40u) + 0x300);
            (void)aligned;
            const gptr<void> result = Sce_ClearStateWordsAndBuffer_C06029();
            GA2T_CHECK(result.addr == kBuffer);
            GA2T_CHECK(R32(kClear1) == 0u && R32(kClear2) == 0u);
            auto expect = image;
            std::memset(&expect[0x40], 0, 0x200);
            GA2T_CHECK(std::memcmp(mem(kBuffer - 0x40u), expect.data(), 0x300) == 0);
        }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88ClearStateAndBuffer);

    // ------------------------------------------------------------------------------------------------ C05198
    int runW88CdvdIntrCallback()
    {
        const int before = counters().failures;
        Scope scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        auto &scheduler = scope.runtime.eeScheduler();
        struct Case
        {
            uint32_t code;
            uint32_t enable, enable2;
            bool signalA, signalB, flagCleared;
        };
        const Case cases[] = {
            {0xBu, 1u, 1u, false, false, true},    // 0xb: only the flag is cleared
            {0u, 1u, 1u, true, true, false},       // both enables: both semaphores, the flag stays
            {1u, 0u, 1u, true, false, true},
            {1u, 1u, 0u, true, false, true},
            {1u, 0u, 0u, true, false, true},
            {0xAu, 7u, 9u, true, true, false},
            {0xCu, 2u, 3u, true, true, false},
            {0x8000000Bu, 1u, 1u, true, true, false}, // only exactly 0xb counts
        };
        constexpr uint32_t kEvent = 0x00900000u;
        for (const Case &c : cases)
        {
            const int semaA = scheduler.createSemaphore(0, 4, 0u, 0u);
            const int semaB = scheduler.createSemaphore(0, 4, 0u, 0u);
            GA2T_CHECK(semaA > 0 && semaB > 0);
            if (semaA <= 0 || semaB <= 0)
                return counters().failures - before;
            W32(kEvent, c.code);
            W32(kState, 0x13572468u);
            W32(kCopy, 0x24681357u);
            W32(kFlag, 0xFEEDF00Du);
            W32(kEnable, c.enable);
            W32(kEnable2, c.enable2);
            W32(kSemaA, static_cast<uint32_t>(semaA));
            W32(kSema0, static_cast<uint32_t>(semaB));
            scope.ctx->cop0_status |= kEie;
            Sce_CdvdIntrCallback_C05198(gptr<const void>(kEvent));
            GA2T_CHECK(scheduler.semaphore(semaA) != nullptr && scheduler.semaphore(semaB) != nullptr);
            if (scheduler.semaphore(semaA) == nullptr || scheduler.semaphore(semaB) == nullptr)
                return counters().failures - before;
            GA2T_CHECK(scheduler.semaphore(semaA)->count == (c.signalA ? 1 : 0));
            GA2T_CHECK(scheduler.semaphore(semaB)->count == (c.signalB ? 1 : 0));
            GA2T_CHECK(R32(kCopy) == c.code);
            GA2T_CHECK(R32(kState) == 0u);
            GA2T_CHECK(R32(kFlag) == (c.flagCleared ? 0u : 0xFEEDF00Du));
            GA2T_CHECK(R32(kEvent) == c.code);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88CdvdIntrCallback);

    // ------------------------------------------------------------------------------------------------ C05201
    int runW88CdvdExit()
    {
        const int before = counters().failures;
        Scope scope;
        GA2T_CHECK(scope.ready && scope.ctx != nullptr);
        if (!scope.ready || !scope.ctx)
            return counters().failures - before;
        auto &scheduler = scope.runtime.eeScheduler();
        constexpr uint32_t kTable = 0x00910000u;
        for (const uint32_t enable : {1u, 0u, 0x80000000u})
            for (const bool interrupts : {true, false})
            {
                int ids[4];
                for (int &id : ids)
                {
                    id = scheduler.createSemaphore(0, 4, 0u, 0u);
                    GA2T_CHECK(id > 0);
                    if (id <= 0)
                        return counters().failures - before;
                }
                const int keep = scheduler.createSemaphore(0, 4, 0u, 0u); // a semaphore the function must not touch
                W32(kEnable, enable);
                W32(kState, 0x13572468u);
                W32(kSema0, static_cast<uint32_t>(ids[0]));
                W32(kSemaA, static_cast<uint32_t>(ids[1]));
                W32(kSemaB, static_cast<uint32_t>(ids[2]));
                W32(kSemaC, static_cast<uint32_t>(ids[3]));
                // Common_C05855(0xffffffff80000012) clears the word 12 * 0x12 bytes into the table the negative-index pointer names
                W32(kNegTable, kTable);
                std::memset(mem(kTable), 0x66, 0x400);
                auto expect = std::vector<uint8_t>(mem(kTable), mem(kTable) + 0x400);
                std::memset(&expect[12 * 0x12], 0, 4);
                if (interrupts)
                    scope.ctx->cop0_status |= kEie;
                else
                    scope.ctx->cop0_status &= ~kEie;
                Sce_cdvd_exit_C05201();
                for (const int id : ids)
                    GA2T_CHECK(scheduler.semaphore(id) == nullptr);
                GA2T_CHECK(scheduler.semaphore(keep) != nullptr);
                GA2T_CHECK(R32(kState) == (enable != 0u ? 0xFFFFFFFFu : 0x13572468u));
                GA2T_CHECK(std::memcmp(mem(kTable), expect.data(), 0x400) == 0);
                // EIntr runs exactly when DIntr found the interrupts enabled
                GA2T_CHECK(((scope.ctx->cop0_status & kEie) != 0u) == interrupts);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88CdvdExit);
}
GA2_END_DISC_NS
