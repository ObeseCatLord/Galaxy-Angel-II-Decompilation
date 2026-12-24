// t290: synthetic pad DMA and record-vector insertion on the EE.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t84.h"
#include "w_t181_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace ::t115test;
        constexpr uint32_t dma290 = 0x00650000u, obj290 = 0x00900000u, value290 = 0x00910000u;
        constexpr uint32_t name290 = 0x00920000u;
        constexpr uint32_t namePtr290[]{0x2b6948u, 0x2d2e48u, 0x2c8448u, 0x2e0ec8u, 0x2d3ec8u};

        void pad290()
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok) return;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            constexpr uint32_t index = 6u;
            const uint32_t a = kData_SlotTableA_2cf970 + 4u * index;
            const uint32_t b = kData_SlotTableB_2cf9b0 + 4u * index;
            const uint32_t c = kData_SlotValues_2cf9d0 + 4u * index;
            const uint32_t d = kData_SlotTableD_2cf9f0 + 4u * index;
            const uint32_t port = kData_Ptr_PadDmaTable_t190 + 0x70u + 2u * 0x1cu;
            for (bool guest : {false, true})
                for (uint32_t phase : {0u, 1u, 2u, 3u, 4u, 5u, 6u, 7u, 8u})
                {
                    std::memset(mem(dma290), 0, 0x100u);
                    std::memset(mem(kData_SlotFlags_7fea00), 0, 0x1a0u);
                    std::memset(mem(port), 0, 0x1cu);
                    put32(port, dma290); put32(port + 4u, dma290); put32(port + 0x10u, 1u);
                    put32(kData_SlotFlags_7fea00 + index * 4u, 1u);
                    put32(a, phase); put32(b, 7u); put32(c, 0u); put32(d, 0u);
                    // State 6, request state 0; read length 4. Invalid mode/actuator
                    // headers exercise the no-capability paths without issuing RPCs.
                    put32(dma290 + 0x60u, 4u);
                    *mem(dma290 + 0x70u) = 6u;
                    env.prepare();
                    const uint64_t result = invoke<&Axl_PollPadSlot_C05007>(
                        env, guest, kAddr_Axl_PollPadSlot_C05007, uint64_t{1}, uint64_t{2});
                    const uint32_t expected[]{3u, 3u, 3u, 5u, 5u, 7u, 7u, 8u, 0u};
                    GA2T_CHECK(get32(a) == expected[phase]);
                    GA2T_CHECK(result == 0u);
                    if (phase == 5u) GA2T_CHECK(get32(d) == 1u);
                    GA2T_CHECK(!guest || env.preserved());
                }
            for (bool guest : {false, true})
                for (uint32_t scenario = 0; scenario < 5u; ++scenario)
                {
                    std::memset(mem(dma290), 0, 0x100u);
                    std::memset(mem(kData_SlotFlags_7fea00), 0, 0x1a0u);
                    std::memset(mem(port), 0, 0x1cu);
                    put32(port, dma290); put32(port + 4u, dma290); put32(port + 0x10u, 1u);
                    put32(kData_SlotFlags_7fea00 + index * 4u, 1u);
                    put32(a, 8u); put32(b, 0u); put32(c, 0u); put32(d, 2u);
                    put32(dma290 + 0x60u, 4u);
                    // A zero mode nibble matches B=0. A changed mode resets C and D.
                    *mem(dma290 + 0x70u) = scenario < 2u ? 2u : scenario < 4u ? 6u : 0u;
                    if (scenario == 1u) put32(b, 7u);
                    if (scenario == 3u) put32(b, 7u);
                    env.prepare();
                    const uint64_t got = invoke<&Axl_PollPadSlot_C05007>(
                        env, guest, kAddr_Axl_PollPadSlot_C05007, uint64_t{1}, uint64_t{2});
                    const uint32_t data = kData_SlotFlags_7fea00 + 0xa0u + index * 0x20u;
                    GA2T_CHECK(got == ((scenario == 0u || scenario == 2u) ? data : 0u));
                    if (scenario == 1u)
                        GA2T_CHECK(get32(b) == 0u && get32(c) == 0xffffffffu && get32(d) == 0u);
                    if (scenario >= 3u) GA2T_CHECK(get32(a) == 0u);
                }
            env.prepare();
            const uint64_t invalid = invoke<&Axl_PollPadSlot_C05007>(
                env, true, kAddr_Axl_PollPadSlot_C05007, 0x100000001ull, uint64_t{2});
            GA2T_CHECK(invalid == 0u);
        }

        void record290(uint32_t at, uint32_t tag)
        {
            for (uint32_t n = 0; n < 0x11cu; ++n)
                *mem(at + n) = static_cast<uint8_t>(tag + n * 13u);
            // Inactive records need no asynchronous service or resource release.
            put32(at, 0u); put32(at + 4u, 0u); put32(at + 0x14u, 0u);
        }
        void vector290(bool guest, uint32_t size, uint32_t capacity, uint32_t pos, uint32_t count, int alias)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok) return;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            t181test::seedDefaultHeap();
            put32(namePtr290[GA2_DISC], name290);
            *mem(name290) = 0u;
            env.prepare();
            uint32_t begin = 0u;
            if (capacity)
                begin = C00022(gptr<void>(kData_RepallocHeap_2b6420), capacity * 0x11cu, 0x10u,
                               gptr<const char>(name290), gptr<const char>(name290), 1u).addr;
            GA2T_CHECK(!capacity || begin != 0u);
            if (capacity && !begin) return;
            std::vector<uint8_t> expected;
            for (uint32_t i = 0; i < size; ++i)
            {
                record290(begin + i * 0x11cu, 31u + 17u * i);
                expected.insert(expected.end(), mem(begin + i * 0x11cu), mem(begin + i * 0x11cu) + 0x11cu);
            }
            record290(value290, 0xa5u);
            const uint32_t value = alias < 0 ? value290 : begin + static_cast<uint32_t>(alias) * 0x11cu;
            const std::vector<uint8_t> saved(mem(value), mem(value) + 0x11cu);
            for (uint32_t i = 0; i < count; ++i)
                expected.insert(expected.begin() + (pos + i) * 0x11cu, saved.begin(), saved.end());
            put32(obj290 + 4u, begin); put32(obj290 + 8u, begin + size * 0x11cu);
            put32(obj290 + 12u, begin + capacity * 0x11cu);
            env.prepare();
            (void)invoke<&Common_VectorFillInsert11C_C06196>(
                env, guest, kAddr_Common_VectorFillInsert11C_C06196, gptr<void>(obj290),
                uint64_t{begin + pos * 0x11cu}, uint64_t{count}, gptr<const void>(value));
            const uint32_t result = get32(obj290 + 4u);
            GA2T_CHECK(get32(obj290 + 8u) == result + (size + count) * 0x11cu);
            GA2T_CHECK(expected.empty() || (result && std::memcmp(mem(result), expected.data(), expected.size()) == 0));
            GA2T_CHECK(!guest || env.preserved());
        }
    }
    int runW290()
    {
        const int before = ::ga2test::counters().failures;
        pad290();
        for (bool guest : {false, true})
        {
            vector290(guest, 0u, 0u, 0u, 0u, -1);
            vector290(guest, 0u, 0u, 0u, 2u, -1);
            vector290(guest, 4u, 8u, 1u, 2u, 3);
            vector290(guest, 4u, 8u, 3u, 3u, 0);
            vector290(guest, 4u, 4u, 2u, 3u, 1);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW290);
}
GA2_END_DISC_NS
