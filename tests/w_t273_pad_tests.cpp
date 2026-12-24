// t273: synthetic controller slot callers, including typed SDK requests.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t81.h"
#include "w_t194_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace t194test;
        constexpr uint32_t dma273 = 0x00650000u, src273 = 0x00651000u;
        constexpr uint32_t flag273 = kData_SlotFlags_7fea00 + 6u * 4u;
        constexpr uint32_t bytes273 = kData_SlotBytes_7fea75 - 5u + 6u * 6u;
        constexpr uint32_t align273 = kData_SlotBytes_7fea75 - 0x35u + 6u * 6u;
        constexpr uint32_t record273 = kData_PadPorts_t188 + 0x70u + 2u * 0x1cu;

        void seed273()
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            std::memset(mem(kData_SlotFlags_7fea00), 0, 0x20u);
            std::memset(mem(kData_SlotValues_2cf9d0), 0, 0x20u);
            std::memset(mem(bytes273), 0xcc, 6u);
            std::memset(mem(record273), 0, 0x1cu);
            std::memset(mem(dma273), 0, 0x100u);
            put32(flag273, 1u);
            put32(kData_SlotValues_2cf9d0 + 24u, 3u);
            put32(record273, dma273);
            put32(record273 + 4u, dma273);
            put32(record273 + 0x10u, 1u);
            for (uint32_t n = 0; n < 6u; ++n) putByte(src273 + n, 0x41u + n);
            seedPackets(0u);
            seedClient(kData_Sif_ClientPad_t186);
        }

        void cases273()
        {
            {
                World world;
                seed273();
                put32(dma273 + 0x60u, 4u);
                for (uint32_t n = 0; n < 4u; ++n) putByte(dma273 + n, 0x51u + n);
                const uint32_t dest = kData_SlotFlags_7fea00 + 0xa0u + 6u * 0x20u;
                std::memset(mem(dest), 0xcc, 8u);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(enter<&Axl_PadReadSlot_C05001>(kAddr_Axl_PadReadSlot_C05001, c, rt, {1u, 2u}) == 1u);
                });
                GA2T_CHECK(get32(dest) == 0x54535251u && *mem(dest + 4u) == 0xccu);
            }
            {
                World world;
                seed273();
                putByte(dma273 + 0x72u, 0u); // SDK direct setter rejects the DMA header
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(enter<&Axl_PadSetByte_C05004>(kAddr_Axl_PadSetByte_C05004, c, rt,
                               {1u, 2u, 4u, 0x123u}) == 0u);
                    GA2T_CHECK(*mem(bytes273 + 4u) == 0x23u);
                    GA2T_CHECK(enter<&Axl_PadSetBytes_C05005>(kAddr_Axl_PadSetBytes_C05005, c, rt,
                               {1u, 2u, src273}) == 0u);
                });
                GA2T_CHECK(std::memcmp(mem(bytes273), mem(src273), 6u) == 0);
            }
            {
                World world;
                seed273();
                // Give port 0 slot 1 a different count from port 1 slot 2.
                put32(kData_SlotValues_2cf9d0 + 4u, 1u);
                std::memset(mem(align273), 0xcc, 6u);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(enter<&Axl_PadAlignSlot_C05003>(kAddr_Axl_PadAlignSlot_C05003, c, rt, {1u, 2u}) == 0u);
                    GA2T_CHECK(enter<&Axl_PadAlignSlot_C05003>(kAddr_Axl_PadAlignSlot_C05003, c, rt, {2u, 0u}) == 0u);
                });
                GA2T_CHECK(*mem(align273) == 0u && *mem(align273 + 1u) == 1u && *mem(align273 + 2u) == 2u);
                GA2T_CHECK(*mem(align273 + 3u) == 0xffu && *mem(align273 + 5u) == 0xffu);
                GA2T_CHECK(*mem(bytes273) == 0xccu);
            }
            {
                World world;
                seed273();
                put32(flag273, 0u);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(enter<&Axl_PadReadSlot_C05001>(kAddr_Axl_PadReadSlot_C05001, c, rt, {1u, 2u}) == 0u);
                    GA2T_CHECK(enter<&Axl_PadSetByte_C05004>(kAddr_Axl_PadSetByte_C05004, c, rt, {1u, 2u, 0u, 9u}) == 24u);
                    GA2T_CHECK(enter<&Axl_PadSetBytes_C05005>(kAddr_Axl_PadSetBytes_C05005, c, rt, {1u, 2u, src273}) == 24u);
                    GA2T_CHECK(enter<&Axl_PadSetBytes_C05005>(kAddr_Axl_PadSetBytes_C05005, c, rt, {1u, 4u, src273}) == 1u);
                    GA2T_CHECK(enter<&Axl_PadSetByte_C05004>(kAddr_Axl_PadSetByte_C05004, c, rt, {2u, 1u, 0u, 9u}) == 9u);
                    GA2T_CHECK(enter<&Axl_PadCloseSlot_C05009>(kAddr_Axl_PadCloseSlot_C05009, c, rt, {2u, 0u}) == 0u);
                });
                GA2T_CHECK(*mem(bytes273) == 0xccu);
            }
            {
                World world;
                seed273();
                // Already open / initialized paths do not invoke the SDK.
                constexpr uint32_t ready[]{0x2cf960u, 0x2ebf60u, 0x2d1460u, 0x2fa060u, 0x2ed020u};
                put32(ready[GA2_DISC], 1u);
                onThread(world, [&](R5900Context &c, PS2Runtime &rt) {
                    GA2T_CHECK(enter<&Axl_PadOpenSlot_C05008>(kAddr_Axl_PadOpenSlot_C05008, c, rt, {1u, 2u}) == 0u);
                    GA2T_CHECK(enter<&Axl_PadInitSlots_C05010>(kAddr_Axl_PadInitSlots_C05010, c, rt, {}) == 1u);
                });
                GA2T_CHECK(get32(flag273) == 1u);
            }
            {
                World world;
                seed273();
                constexpr uint32_t ready[]{0x2cf960u, 0x2ebf60u, 0x2d1460u, 0x2fa060u, 0x2ed020u};
                constexpr uint32_t handlers = 0x00640000u;
                put32(ready[GA2_DISC], 0u);
                put32(kData_Word_PadInitialised_t188 - 8u, 1u);
                put32(kData_Word_PadVersion_t188, 0x00040002u);
                put32(kData_SifCmdTableSys_t81, handlers);
                std::memset(mem(handlers), 0, 0x200u);
                seedPackets(1u);
                seedClient(kData_PadClient_t188);
                int32_t result = -1;
                const int turns = served(world, kData_PadClient_t188,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        result = int32_t(enter<&Axl_PadInitSlots_C05010>(kAddr_Axl_PadInitSlots_C05010, c, rt, {}));
                    }, [&](int) { put32(kData_PadBuffer_t188 + 0xcu, 1u); });
                GA2T_CHECK(turns == 1 && result == 0 && get32(ready[GA2_DISC]) == 1u);
                GA2T_CHECK(get32(flag273) == 0u && get32(kData_SlotValues_2cf9d0 + 24u) == 0xffffffffu);
                for (uint32_t n = 0; n < 6u; ++n) GA2T_CHECK(*mem(bytes273 + n) == 0u);
            }
            for (bool closing : {false, true})
            {
                World world;
                seed273();
                seedPackets(1u);
                seedClient(kData_PadClient_t188);
                put32(flag273, closing ? 1u : 0u);
                put32(record273 + 0x10u, closing ? 1u : 0u);
                int32_t result = -1;
                const int turns = served(world, kData_PadClient_t188,
                    [&](R5900Context &c, PS2Runtime &rt) {
                        if (closing)
                            result = int32_t(enter<&Axl_PadCloseSlot_C05009>(kAddr_Axl_PadCloseSlot_C05009, c, rt, {1u, 2u}));
                        else
                            result = int32_t(enter<&Axl_PadOpenSlot_C05008>(kAddr_Axl_PadOpenSlot_C05008, c, rt, {1u, 2u}));
                    }, [&](int) { put32(kData_PadBuffer_t188 + 0xcu, 1u); });
                GA2T_CHECK(turns == 1 && result == 1);
                GA2T_CHECK(get32(flag273) == (closing ? 0u : 1u));
            }
        }
    }
    int runW273Pad()
    {
        const int before = counters().failures;
        cases273();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW273Pad);
}
GA2_END_DISC_NS
