// Wave t160: the program's assertion as the listings inline it. `jal printf(format, file, line, function, expression)`, then
// `break`, after which the code goes on.
#pragma once
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w160
{
    inline void assertFailed(uint32_t format, uint32_t file, uint32_t line, uint32_t function, uint32_t expression,
                             uint32_t breakAddress)
    {
        Libc_printf(::ga2::gptr<const char>(format), file, line, function, expression, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                    0.0f, 0.0f, 0.0f, 0.0f);
        if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
        {
            const uint32_t pc = ctx->pc;
            ctx->pc = breakAddress;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
            ctx->pc = pc;
        }
    }
}
GA2_END_DISC_NS
