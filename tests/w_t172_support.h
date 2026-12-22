// t172 test support: the packet state with the flip switched off (state bit 0), so a packet's address is known.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/data_addr_wave_t172.h"
#include "w_t162_support.h"

GA2_BEGIN_DISC_NS
namespace t172test
{
    using namespace t162test;
    using t162test::World;

    constexpr uint32_t kPacket = 0x00a80000u;

    inline void openPacketState(uint32_t current = kPacket)
    {
        put32(kData_StateBlock_7f8d20, 1u);
        put32(kData_AxlBss - 0x2dd0u, get32(kData_AxlBss - 0x2dd0u) | 1u);
        put32(kData_StateBlock_7f8d20 + 0x64u, current);
        put32(kData_StateBlock_7f8d20 + 0x68u, 0u);
        put32(kData_StateBlock_7f8d20 + 0x6cu, 0u);
    }
    inline void fill(uint32_t address, uint32_t bytes, uint32_t seed)
    {
        for (uint32_t i = 0; i < bytes; ++i)
            *mem(address + i) = static_cast<uint8_t>(seed + i * 7u);
    }
    inline bool same(uint32_t a, uint32_t b, uint32_t bytes) { return std::memcmp(mem(a), mem(b), bytes) == 0; }
}
GA2_END_DISC_NS
