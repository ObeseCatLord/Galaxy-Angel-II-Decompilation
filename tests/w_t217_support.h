// t217 test support: w_t197_support.h's native-against-model memory comparison, with the guest entry of a native and a
// record of the whole compared memory at every call of the atomic render stub.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t217.h"
#include "w_t197_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t217test
{
    using namespace t197test;

    inline std::vector<std::pair<uint64_t, uint64_t>> &renders()
    {
        static std::vector<std::pair<uint64_t, uint64_t>> all;
        return all;
    }
    // FNV-1a over the compared memory, a doubleword at a time
    inline uint64_t memoryHash()
    {
        uint64_t h = 0xcbf29ce484222325ull;
        const uint8_t *base = mem(0u);
        for (uint32_t at = 0; at < kSnap; at += 8u)
        {
            uint64_t v;
            std::memcpy(&v, base + at, 8u);
            h = (h ^ v) * 0x100000001b3ull;
        }
        return h;
    }
    inline void recordRender(unsigned stub, R5900Context *ctx)
    {
        if (stub == 2u)
            renders().push_back({get(*ctx, 4u), memoryHash()});
    }
    inline void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
}
GA2_END_DISC_NS
