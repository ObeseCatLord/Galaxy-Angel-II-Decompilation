// t162: the assertion sequence of the original (`jal` printf with format, file, line, function, expression, then `break`, after
// which the code goes on).
#pragma once
#include "ga2gen.h"

#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w162
{
    // A 32 bit register value as the 64 bit image the original holds it in.
    inline uint64_t sx(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    inline void print(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u, uint64_t a3 = 0u, uint64_t a4 = 0u, uint64_t a5 = 0u,
                      uint64_t a6 = 0u, uint64_t a7 = 0u)
    {
        Libc_printf(::ga2::gptr<const char>(format), a1, a2, a3, a4, a5, a6, a7, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }

    // The `break 0` at `address`; the code continues with the next instruction.
    inline void breakAt(uint32_t address)
    {
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t pc = ctx->pc;
            ctx->pc = address;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->pc = pc;
        }
    }

    inline void assertion(uint32_t format, uint32_t file, uint32_t line, uint32_t function, uint32_t expression, uint32_t address)
    {
        print(format, sx(file), line, sx(function), sx(expression));
        breakAt(address);
    }
}
GA2_END_DISC_NS
