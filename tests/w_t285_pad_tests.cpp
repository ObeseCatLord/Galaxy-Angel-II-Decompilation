// t285: command byte clamping and the full-width enable argument.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t188.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    int runW285Pad()
    {
        const int before = ::ga2test::counters().failures;
        ::t115test::Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok) return ::ga2test::counters().failures - before;
        constexpr uint32_t tables[] = {0x2b68d0u, 0x2d2dd0u, 0x2b83d0u, 0x2e0e50u, 0x2d3e50u};
        constexpr uint32_t dma = 0x00650000u;
        const uint32_t byte = kData_SlotBytes_7fea75 - 5u;
        for (bool guest : {false, true})
        {
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            put32(tables[GA2_DISC], 0u);
            *mem(byte) = 0xccu; *mem(byte + 1u) = 0xccu;
            (void)::t115test::invoke<&C00634>(env, guest, kAddr_C00634, uint64_t{0}, int64_t{12});
            (void)::t115test::invoke<&C00635>(env, guest, kAddr_C00635, uint64_t{0}, uint64_t{1});
            GA2T_CHECK(*mem(byte) == 0xccu && *mem(byte + 1u) == 0xccu);
            put32(tables[GA2_DISC], dma);
            put32(kData_SlotFlags_7fea00, 1u);
            put32(kData_SlotValues_2cf9d0, 1u);
            std::memset(mem(kData_PadPorts_t188), 0, 0x1c0u);
            put32(kData_PadPorts_t188, dma);
            std::memset(mem(dma), 0, 0x100u); // SDK rejects the unready DMA header
            const int64_t values[] = {INT64_MIN, -1, 0, 1, 254, 255, 256, INT64_MAX};
            const uint8_t expected[] = {0, 0, 0, 1, 254, 255, 255, 255};
            for (unsigned i = 0; i < 8u; ++i)
            {
                (void)::t115test::invoke<&C00634>(env, guest, kAddr_C00634, uint64_t{0}, values[i]);
                GA2T_CHECK(*mem(byte + 1u) == expected[i]);
            }
            for (uint64_t v : {0ull, 1ull, 2ull, 0x100000001ull})
            {
                (void)::t115test::invoke<&C00635>(env, guest, kAddr_C00635, uint64_t{0}, v);
                GA2T_CHECK(*mem(byte) == (v == 1u ? 1u : 0u));
            }
            GA2T_CHECK(env.preserved());
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW285Pad);
}
GA2_END_DISC_NS
