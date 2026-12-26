// C00481 termination-path coverage with real EE scheduler SleepThread / ExitThread calls.
// The second wake-up scenario dispatches mode zero and exits with state 4.
#include "ga2gen.h"

#include "w_t169_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS


namespace tests
{
    namespace
    {
        constexpr uint32_t kEntry764[5] = {0x0011a4e0u, 0x0011a638u, 0x0011a560u, 0x0011a638u, 0x0011a638u};
        constexpr uint32_t kStop764[5] = {0x002b6684u, 0x002d2b84u, 0x002b8184u, 0x002e0c04u, 0x002d3c04u};

        void runStop764(bool guest, bool stop)
        {
            using namespace t169test;
            World world;
            GA2T_CHECK(world.ram != nullptr);
            if (!world.ram)
                return;

            constexpr uint32_t mode[] = {0x2cfa28u, 0x2ec028u, 0x2d1528u, 0x2fa128u, 0x2ed0e8u};
            const uint32_t flag = kStop764[GA2_DISC];
            const uint32_t state = flag - 8u;
            put32(flag, 0u);
            put32(state, 2u);
            put32(flag - 0x14u, 0u);
            put32(flag - 0xcu, 37u);
            put32(mode[GA2_DISC], 0u);
            put32(mode[GA2_DISC] - 0xcu, 0xaceu);
            put32(mode[GA2_DISC] + (GA2_DISC_IS(EIGOU_1) ? 0x64u : 0x60u), 0u);
            int waiter = -1;
            bool writerRan = false;
            world.run(
                [&](R5900Context &ctx, PS2Runtime &rt) {
                    waiter = rt.eeScheduler().currentThreadId();
                    ::ga2::g_env.ctx = &ctx;
                    if (guest)
                        (void)enter<&C00481>(kEntry764[GA2_DISC], ctx, rt, {});
                    else
                        C00481();
                },
                [&](R5900Context &writer, PS2Runtime &rt) {
                    writerRan = true;
                    put32(flag, stop ? 1u : 0u);
                    if (waiter > 0)
                        rt.eeScheduler().wakeupThread(waiter, false);
                    // ExitThread bypasses the waiter wrapper, so resume the writer to end the run.
                    rt.eeScheduler().rotateReadyQueue(1, false);
                    (void)rt.eeScheduler().fiberParkCheckpoint(&writer);
                    GA2T_CHECK(waiter > 0 && rt.eeScheduler().thread(waiter)->status == EeThreadStatus::Dormant);
                    rt.eeScheduler().requestStop();
                });

            GA2T_CHECK(writerRan);
            GA2T_CHECK(get32(flag) == (stop ? 1u : 0u));
            GA2T_CHECK(get32(state) == (stop ? 2u : 4u));
            GA2T_CHECK(get32(mode[GA2_DISC] - 0xcu) == (stop ? 0xaceu : 0u));
            GA2T_CHECK(get32(flag - 0x14u) == 0u && get32(flag - 0xcu) == 37u);
        }
    }

    int runW764C00481()
    {
        const int before = ::ga2test::counters().failures;
        for (bool guest : {false, true}) {
            runStop764(guest, true);
            runStop764(guest, false);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW764C00481);
}
GA2_END_DISC_NS
