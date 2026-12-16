#pragma once
// Shared helpers of the t36 tests: guest-memory accessors, a runtime scope for natives entered from guest code, and a
// minimal default-heap seed that lets the real C00022 allocate.
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

namespace t36test
{
    using namespace ::ga2test;
    inline void put32(uint32_t p, uint32_t v) { std::memcpy(mem(p), &v, 4); }
    inline uint32_t get32(uint32_t p)
    {
        uint32_t v;
        std::memcpy(&v, mem(p), 4);
        return v;
    }
    inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    inline void set(R5900Context &c, unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(c.r[r], v); }
    inline uint64_t get(const R5900Context &c, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
    }
    inline uint64_t high(const R5900Context &c, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(c.r[r], c.r[r])));
    }

    // A runtime for natives that charge cycles (spin) and enter nested natives by pc.
    struct RuntimeScope
    {
        PS2Runtime runtime;
        PS2Runtime *old = ::ga2::g_env.runtime;
        uint64_t cycles = ::ga2::g_env.liveCycles;
        bool ready = false;
        explicit RuntimeScope(R5900Context &c)
        {
            ready = runtime.memory().initialize();
            if (ready)
            {
                runtime.eeScheduler().reset(::ga2::g_arena, c);
                ::ga2::g_env.runtime = &runtime;
            }
        }
        ~RuntimeScope()
        {
            ::ga2::g_env.runtime = old;
            ::ga2::g_env.liveCycles = cycles;
        }
    };

    // Seeds the default heap at `heap` (debug word at heap-0x18) with one free 0x400 byte block at `block`.
    inline void seedHeap(uint32_t heap, uint32_t block, uint32_t size = 0x400u)
    {
        const uint32_t node = block + 0x10u;
        const uint32_t debug = heap - 0x18u;
        put32(debug, 0xffffffffu); // disables the allocator's name diagnostics
        put32(debug + 4u, 0u);
        put32(debug + 8u, 0u);
        put32(heap - 0xa0u, 0u);
        put32(heap + 0x20u, block);
        put32(heap + 0x24u, size + 0x10u);
        put32(heap + 0x28u, node);
        put32(heap + 0x2cu, 1u);
        put32(heap + 0x30u, 0x100u);
        put32(heap + 0x34u, size - 0x10u);
        put32(heap + 0x38u, 1u);
        put32(heap + 0x3cu, size);
        put32(heap + 0x40u, size + 0x10u);
        put32(heap + 0x44u, size);
        put32(heap + 0x48u, 1u);
        put32(block, 0u);
        put32(block + 4u, size);
        put32(block + 8u, 3u);
        put32(block + 12u, size);
        put32(node, 0u);
        put32(node + 4u, 0u);
        put32(node + 8u, 0u);
        put32(node + 12u, size);
        put32(block + size + 0x10u + 8u, 1u); // terminal block marker
    }
}
