// t236: the two SIF request handlers and the two RPC server threads. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/data_addr_wave_t27.h"
#include "w_t236_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w236c
    {
        using ::ga2::gptr;
        using namespace t236test;

        constexpr uint32_t kRequest = 0x00630000u, kPool = 0x00631000u, kRing = 0x00632000u, kIndexed = 0x00633000u,
                           kSource = 0x00634000u, kQueueNode = 0x00635000u, kServerA = 0x00636000u,
                           kServerB = 0x00636100u, kRecord = 0x00637000u, kRecordNext = 0x00637010u,
                           kCounter = 0x00638000u, kRefusePc = 0x002bfc00u;

        void refuseDma(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            set(*ctx, 2u, 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        // Pool: ring of 4 packets (next index 6, so slot 2), two numbered packets; the alarm record and counter pools.
        uint32_t seedHandler(World &world, bool refused)
        {
            const uint32_t iop = world.runtime.allocateIopMemory(0x200u, 64u);
            std::memset(mem(kPool), 0, 0x40u);
            put32(kPool + 0x14u, kRing);
            put32(kPool + 0x18u, 4u);
            put32(kPool + 0x1cu, kIndexed);
            put32(kPool + 0x20u, 2u);
            put32(kPool + 0x24u, 6u);
            std::memset(mem(kRing), 0x5a, 0x100u);
            std::memset(mem(kIndexed), 0x5a, 0x100u);
            put32(kData_Word_SifCmdData_t157, iop);
            put32(kData_Word_836500_t118, kRecord);
            put32(kRecord, kRecordNext);
            put32(kRecord + 8u, 0u);
            put32(kRecord + 0xcu, 0u);
            std::memset(mem(kCounter), 0, 0x80u);
            const uint32_t state = kData_Data_D01288_t27;
            put32(state + 0xcu, 0x1feu);
            put32(state + 0x10u, 0x7fffffffu);
            put32(state + 0x14u, kCounter);
            put32(kData_Word_2d358c_t106, 5u);
            put32(kData_Word_2d3588_t106, 0u);
            if (refused)
            {
                world.runtime.registerFunction(kRefusePc, &refuseDma);
                world.runtime.setEeSyscallOverride(world.ram, static_cast<uint32_t>(-119), kRefusePc);
            }
            return iop;
        }
        // a refused send sets a timer alarm: compare 0x800, the retry routine and the packet
        void checkAlarm(bool refused, uint32_t routine, uint32_t packet)
        {
            GA2T_CHECK(get32(kRecord + 8u) == (refused ? routine : 0u));
            GA2T_CHECK(get32(kRecord + 0xcu) == (refused ? packet : 0u));
            GA2T_CHECK(get64(kCounter + 0x20u) == (refused ? 0x800u : 0u));
            GA2T_CHECK(get32(kData_Word_836500_t118) == (refused ? kRecordNext : kRecord));
        }

        // ------------------------------------------------------------------------------------------------- C05869
        void requestDataCases()
        {
            const uint32_t retry = perDisc(0x272e78u, 0x28ea78u, 0x274938u, 0x29b7f8u, 0x28faf8u);
            struct Case
            {
                uint32_t flags, slot;
                bool indexed, refused;
            };
            const Case cases[] = {{0x00010004u, 1u, true, false},  {0x00000004u, 0u, true, true},
                                  {0x00090004u, 2u, false, false}, {0x00010000u, 2u, false, false},
                                  {0xfffffffbu, 2u, false, true}};
            for (const Case &k : cases)
            {
                World world;
                const uint32_t iop = seedHandler(world, k.refused);
                std::memset(mem(kRequest), 0, 0x40u);
                put32(kRequest + 0x10u, k.flags);
                put32(kRequest + 0x14u, 0x11111114u);
                put32(kRequest + 0x1cu, 0x1111111cu);
                put32(kRequest + 0x20u, kSource);
                put32(kRequest + 0x24u, iop + 0x100u);
                put32(kRequest + 0x28u, 0x30u);
                const uint32_t packet = (k.indexed ? kIndexed : kRing) + 0x40u * k.slot;
                int32_t result = 1234;
                clearStack();
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    marks(c);
                    result = static_cast<int32_t>(
                        ::t169test::enter<&_request_rdata>(kAddr__request_rdata, c, rt, {kRequest, kPool}));
                });
                GA2T_CHECK(result != 0);
                GA2T_CHECK(get32(kPool + 0x24u) == (k.indexed ? 6u : 3u));
                GA2T_CHECK(get32(packet + 0x14u) == 0x11111114u && get32(packet + 0x1cu) == 0x1111111cu);
                GA2T_CHECK(get32(packet + 0x20u) == 0x8000000cu && get32(packet + 0x24u) == kSource);
                GA2T_CHECK(get32(packet + 0x28u) == iop + 0x100u && get32(packet + 0x2cu) == 0x30u);
                // the command header: packet size 0x40, data length and destination
                GA2T_CHECK(get32(packet) == ((0x30u << 8u) | 0x40u) && get32(packet + 4u) == iop + 0x100u);
                GA2T_CHECK(get32(packet + 8u) == 0x80000008u);
                checkAlarm(k.refused, retry, packet);
            }
        }

        // ------------------------------------------------------------------------------------------------- C05873
        void requestBindCases()
        {
            const uint32_t retry = perDisc(0x273140u, 0x28ed40u, 0x274c00u, 0x29bac0u, 0x28fdc0u);
            for (const bool refused : {false, true})
                for (const uint32_t key : {0x80000400u, 0x80000704u, 0x80000999u})
                {
                    World world;
                    (void)seedHandler(world, refused);
                    std::memset(mem(kRequest), 0, 0x40u);
                    put32(kRequest + 0x14u, 0x11111114u);
                    put32(kRequest + 0x1cu, 0x1111111cu);
                    put32(kRequest + 0x20u, key);
                    put32(kPool + 0x28u, kQueueNode);
                    std::memset(mem(kQueueNode), 0, 0x40u);
                    put32(kQueueNode + 8u, kServerA);
                    std::memset(mem(kServerA), 0, 0x200u);
                    put32(kServerA, 0x80000400u);
                    put32(kServerA + 8u, 0x00aaaa00u);
                    put32(kServerA + 0x38u, kServerB);
                    put32(kServerB, 0x80000704u);
                    put32(kServerB + 8u, 0x00bbbb00u);
                    const uint32_t server = key == 0x80000400u ? kServerA : key == 0x80000704u ? kServerB : 0u;
                    const uint32_t buffer = key == 0x80000400u ? 0x00aaaa00u : key == 0x80000704u ? 0x00bbbb00u : 0u;
                    const uint32_t packet = kRing + 0x80u;
                    int32_t result = 1234;
                    clearStack();
                    onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                        marks(c);
                        result = static_cast<int32_t>(
                            ::t169test::enter<&_request_bind>(kAddr__request_bind, c, rt, {kRequest, kPool}));
                    });
                    GA2T_CHECK(result != 0);
                    GA2T_CHECK(get32(kPool + 0x24u) == 3u);
                    GA2T_CHECK(get32(packet + 0x14u) == 0x11111114u && get32(packet + 0x1cu) == 0x1111111cu);
                    GA2T_CHECK(get32(packet + 0x20u) == 0x80000009u);
                    GA2T_CHECK(get32(packet + 0x24u) == server && get32(packet + 0x28u) == buffer);
                    GA2T_CHECK(get32(packet) == 0x40u && get32(packet + 8u) == 0x80000008u);
                    checkAlarm(refused, retry, packet);
                }
        }

        // ------------------------------------------------------------------------------------------ C05237 C05365
        void serverThreadCases()
        {
            for (const bool mc : {false, true})
            {
                World world;
                const uint32_t queue = mc ? kData_Sif_McQueue_t225 : kData_Obj_SdCallbackQueue_t226;
                const uint32_t record = mc ? kData_Sif_McServer_t225 : kData_Obj_SdCallbackServer_t226;
                world.runtime.registerFunction(kAddr_sceSifRpcLoop, &::ga2::abi::callin<&sceSifRpcLoop, 0u>);
                put32(kData_Word_SifRpcInitialized_t187, 1u);
                put32(kData_Obj_832400 + 0x28u, 0u);
                std::memset(mem(queue), 0x5a, 0x18u);
                std::memset(mem(record), 0x5a, 0x44u);
                int waiter = 0, sleeps = 0;
                clearStack();
                world.run(
                    [&](R5900Context &c, PS2Runtime &rt) {
                        waiter = rt.eeScheduler().currentThreadId();
                        if (mc)
                            (void)::t169test::enter<&regMain>(kAddr_regMain, c, rt, {});
                        else
                            (void)::t169test::enter<&_sdrCBThread>(kAddr__sdrCBThread, c, rt, {});
                    },
                    [&](R5900Context &, PS2Runtime &rt) {
                        // the loop sleeps: no request is queued
                        ++sleeps;
                        rt.eeScheduler().requestStop();
                    },
                    2);
                GA2T_CHECK(sleeps == 1);
                const uint32_t function = mc ? perDisc(0x25a8a8u, 0x2744a8u, 0x25c358u, 0x281228u, 0x275518u)
                                             : perDisc(0x24df18u, 0x267b18u, 0x24f9c8u, 0x274890u, 0x268b88u);
                const uint32_t buffer = mc ? perDisc(0x828700u, 0x546240u, 0x82a380u, 0x554ac0u, 0x5476c0u)
                                           : perDisc(0x826dc0u, 0x544900u, 0x828a40u, 0x553180u, 0x545d80u);
                GA2T_CHECK(get32(queue) == static_cast<uint32_t>(waiter) && get32(queue + 8u) == record);
                GA2T_CHECK(get32(queue + 0xcu) == 0u && get32(queue + 0x14u) == 0u);
                GA2T_CHECK(get32(kData_Obj_832400 + 0x28u) == queue);
                GA2T_CHECK(get32(record) == (mc ? 0x80000400u : 0x80000704u));
                GA2T_CHECK(get32(record + 4u) == function && get32(record + 8u) == buffer);
                GA2T_CHECK(get32(record + 0x10u) == 0u && get32(record + 0x14u) == 0u && get32(record + 0x40u) == queue);
            }
        }
    }

    int runW236C()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env kept = ::ga2::g_env;
        w236c::requestDataCases();
        w236c::requestBindCases();
        w236c::serverThreadCases();
        ::ga2::g_env = kept;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW236C);
}
GA2_END_DISC_NS
