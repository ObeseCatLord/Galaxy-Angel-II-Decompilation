#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace tests
{
    int runC05556FrameRegistration()
    {
        using ::ga2::at;
        using namespace ::ga2test;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t sema = 0x2d25fcu, head = 0x82fc98u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t sema = 0x2eebfcu, head = 0x54d7d8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t sema = 0x2d40fcu, head = 0x831918u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t sema = 0x2fccfcu, head = 0x55c058u;
#else
        constexpr uint32_t sema = 0x2efcbcu, head = 0x54ec58u;
#endif
        constexpr uint32_t stack = 0x1f000u;
        constexpr uint32_t frameInfo = 0x10000u;
        constexpr uint32_t returnPc = 0x100200u;
        constexpr uint64_t savedRa = 0x7654321000000000ull | returnPc;
        constexpr uint64_t savedS0 = 0x1111222233334444ull;
        constexpr uint64_t savedS1 = 0x5555666677778888ull;

        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        auto *ram = runtime.memory().getRDRAM();
        auto &scheduler = runtime.eeScheduler();
        R5900Context initial{};
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        auto *active = scheduler.currentContext();
        const int32_t semaId = scheduler.createSemaphore(1, 1, 0, 0);
        GA2T_CHECK(active != nullptr && semaId > 0);
        if (!active || semaId <= 0)
            return counters().failures - before;
        auto *oldArena = ::ga2::g_arena;
        ::ga2::g_arena = ram;
        at<uint32_t>(head) = 0;

        struct Case
        {
            uint32_t node;
            uint32_t previous;
            int32_t semaphore;
        };
        constexpr uint32_t first = 0x14000u, second = 0x14100u, invalidSema = 0x14200u;
        const std::array cases{Case{first, 0, semaId}, Case{second, first, semaId},
                               Case{invalidSema, second, -1}};
        for (const auto &test : cases)
        {
            for (uint32_t offset = 0; offset <= 0x18u; offset += 4u)
                at<uint32_t>(test.node + offset) = 0xcafebabeu;
            at<int32_t>(sema) = test.semaphore;
            const auto set = [&](unsigned index, uint64_t bits)
            {
                ::ga2::abi::setScalarReg(active->r[index], bits);
            };
            const auto read = [&](unsigned index)
            {
                return static_cast<uint64_t>(_mm_cvtsi128_si64(active->r[index]));
            };
            active->pc = kAddr_Libgcc_RegisterFrameInfo;
            set(4, frameInfo);
            set(5, test.node);
            set(16, savedS0);
            set(17, savedS1);
            set(29, stack);
            set(31, savedRa);
            const uint64_t cycles = scheduler.eeCycleCount();
            ::ga2::abi::callin<&Libgcc_RegisterFrameInfo, 0u>(ram, active, &runtime);

            GA2T_CHECK(at<uint32_t>(head) == test.node);
            GA2T_CHECK(at<uint32_t>(test.node + 8u) == frameInfo);
            GA2T_CHECK(at<uint32_t>(test.node + 0x14u) == test.previous);
            GA2T_CHECK(at<uint32_t>(test.node + 0x18u) == 0xcafebabeu);
            for (const uint32_t offset : {0u, 4u, 0xcu, 0x10u})
                GA2T_CHECK(at<uint32_t>(test.node + offset) == 0);
            GA2T_CHECK(scheduler.semaphore(semaId)->count == 1);
            GA2T_CHECK(scheduler.eeCycleCount() - cycles == 16u);
            GA2T_CHECK(read(4) == static_cast<uint64_t>(static_cast<int64_t>(test.semaphore)));
            GA2T_CHECK(read(16) == savedS0 && read(17) == savedS1);
            GA2T_CHECK(read(29) == stack && read(31) == savedRa);
            GA2T_CHECK(at<uint64_t>(stack - 0x20u) == savedS0);
            GA2T_CHECK(at<uint64_t>(stack - 0x18u) == savedS1);
            GA2T_CHECK(at<uint64_t>(stack - 0x10u) == savedRa);
            GA2T_CHECK(active->pc == returnPc && !active->in_delay_slot);
            GA2T_CHECK(active->branch_pc == kAddr_Libgcc_RegisterFrameInfo + 0x60u);
        }
        ::ga2::g_arena = oldArena;
        return counters().failures - before;
    }
    GA2T_REGISTER(runC05556FrameRegistration);
}
GA2_END_DISC_NS
