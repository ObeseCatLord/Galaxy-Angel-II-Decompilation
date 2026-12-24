// t268: synthetic libpad initialization and port lifetime cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t81.h"
#include "w_t169_support.h"

#include <array>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t169test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t ready268 = std::array<uint32_t, 5>{0x2cfd10u, 0x2ec310u, 0x2d1810u, 0x2fa410u, 0x2ed3d0u}[GA2_DISC];
        constexpr uint32_t dma268 = 0x00650000u, packets268 = 0x00610000u, cmd268 = 0x00030000u, server268 = 0x00020000u;
        constexpr uint32_t client268 = kData_PadClient_t188, buffer268 = kData_PadBuffer_t188;
        constexpr uint32_t port268 = kData_PadPorts_t188 + 0x70u + 0x1cu;

        void seed268(uint32_t slots)
        {
            std::memset(mem(packets268), 0, 0x100u);
            std::memset(mem(client268), 0, 0x28u);
            put32(kData_Obj_SifRpcPackets_t175, 7u);
            put32(kData_Obj_SifRpcPackets_t175 + 4u, packets268);
            put32(kData_Obj_SifRpcPackets_t175 + 8u, slots);
            put32(kData_Word_SifCmdData_t157, cmd268);
            put32(client268 + 0x14u, server268);
            put32(client268 + 0x24u, 0x11223344u);
            put32(ready268 + 4u, 0u);
            std::memset(mem(port268), 0, 0x1cu);
            std::memset(mem(buffer268), 0xee, 0x80u);
            std::memset(mem(dma268), 0xee, 0x100u);
        }

        void testInit268()
        {
            // Entry with a nonzero version still calls Init2, then normalizes the word to 1,
            // including when the RPC packet allocation fails.
            constexpr uint32_t handlers = 0x00640000u;
            for (uint32_t slots : {0u, 1u})
            {
                World world;
                seed268(slots);
                put32(ready268, 0x87654321u);
                put32(kData_Word_PadVersion_t188, 0x00040002u);
                put32(kData_SifCmdTableSys_t81, handlers);
                std::memset(mem(handlers), 0, 0x200u);
                int32_t result = 123;
                world.run([&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&scePadInit>(kAddr_scePadInit, c, rt, {0x1234u}));
                }, [&](R5900Context &, PS2Runtime &rt) {
                    if (slots)
                    {
                        put32(buffer268 + 0xcu, 3u);
                        rt.eeScheduler().signalSemaphore(static_cast<int32_t>(get32(client268 + 8u)), false);
                    }
                }, 2);
                GA2T_CHECK(result == (slots ? 3 : 0));
                GA2T_CHECK(get32(ready268) == 1u);
                GA2T_CHECK(get32(buffer268) == 0x10u && get32(buffer268 + 0x10u) == 0u);
                GA2T_CHECK(get32(buffer268 + 0x14u) == 0x00040002u);
                GA2T_CHECK(get32(handlers + 0x19u * 12u) == (slots ? kAddr_scePadInit2 - 0x48u : 0u));
            }
        }

        void testOpen268()
        {
            // Misaligned DMA and an already open port must leave both buffers untouched.
            for (bool misaligned : {false, true})
            {
                World world;
                seed268(1u);
                if (!misaligned) put32(port268 + 0x10u, 1u);
                int32_t result = 123;
                world.run([&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&scePadPortOpen>(kAddr_scePadPortOpen, c, rt,
                        {1u, 1u, dma268 + (misaligned ? 1u : 0u)}));
                }, [](R5900Context &, PS2Runtime &) {});
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(dma268) == 0xeeeeeeeeu && get32(buffer268) == 0xeeeeeeeeu);
                GA2T_CHECK(get32(port268 + 0x10u) == (misaligned ? 0u : 1u));
            }
            for (uint32_t slots : {0u, 1u})
            {
                World world;
                seed268(slots);
                int32_t result = 123;
                world.run([&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&scePadPortOpen>(kAddr_scePadPortOpen, c, rt, {1u, 1u, dma268}));
                }, [&](R5900Context &, PS2Runtime &rt) {
                    if (slots != 0u)
                    {
                        put32(buffer268 + 0xcu, 7u);
                        put32(buffer268 + 0x14u, 0x12345678u);
                        rt.eeScheduler().signalSemaphore(static_cast<int32_t>(get32(client268 + 8u)), false);
                    }
                }, 2);
                GA2T_CHECK(result == (slots ? 7 : 0));
                for (uint32_t half : {0u, 0x80u})
                {
                    for (uint32_t i = 0; i < 0x20u; ++i) GA2T_CHECK(*mem(dma268 + half + i) == 0xffu);
                    GA2T_CHECK(get32(dma268 + half + 0x58u) == 0u);
                    GA2T_CHECK(get32(dma268 + half + 0x60u) == 0u);
                    GA2T_CHECK(*mem(dma268 + half + 0x67u) == 0u);
                    GA2T_CHECK(*mem(dma268 + half + 0x70u) == 5u && *mem(dma268 + half + 0x71u) == 2u);
                }
                GA2T_CHECK(get32(buffer268) == 1u && get32(buffer268 + 4u) == 1u && get32(buffer268 + 8u) == 1u);
                GA2T_CHECK(get32(buffer268 + 0x10u) == dma268);
                GA2T_CHECK(get32(buffer268 + 0x60u) == 0xeeeeeeeeu);
                GA2T_CHECK(get32(port268 + 0x10u) == (slots ? 1u : 0u));
                if (slots)
                    GA2T_CHECK(get32(port268) == dma268 && get32(port268 + 4u) == kData_PadPorts_t188 + 0x190u &&
                               get32(port268 + 8u) == 0x12345678u);
            }
        }

        void testClose268()
        {
            for (uint32_t scenario : {0u, 1u, 2u})
            {
                World world;
                seed268(scenario == 1u ? 0u : 1u);
                put32(port268 + 0x10u, scenario ? 1u : 0u);
                int32_t result = 123;
                world.run([&](R5900Context &c, PS2Runtime &rt) {
                    result = static_cast<int32_t>(enter<&scePadPortClose>(kAddr_scePadPortClose, c, rt, {1u, 1u}));
                }, [&](R5900Context &, PS2Runtime &rt) {
                    if (scenario == 2u)
                    {
                        put32(buffer268 + 0xcu, 9u);
                        rt.eeScheduler().signalSemaphore(static_cast<int32_t>(get32(client268 + 8u)), false);
                    }
                }, 2);
                GA2T_CHECK(result == (scenario == 2u ? 9 : 0));
                GA2T_CHECK(get32(port268 + 0x10u) == (scenario == 1u ? 1u : 0u));
                if (scenario)
                    GA2T_CHECK(get32(buffer268) == 14u && get32(buffer268 + 4u) == 1u &&
                               get32(buffer268 + 8u) == 1u && get32(buffer268 + 0x10u) == 1u);
                else
                    GA2T_CHECK(get32(buffer268) == 0xeeeeeeeeu);
            }
        }
    }

    int runW268Pad()
    {
        const int before = counters().failures;
        testInit268();
        testOpen268();
        testClose268();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW268Pad);
}
GA2_END_DISC_NS
