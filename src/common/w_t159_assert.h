// t159: the assertion of the listings (jal printf with format, file, line, function and expression, then `break 0`, after which
// the code goes on). Include after ga2gen.h.
#pragma once
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace t159
{
    // The break is raised with pc at the `break` instruction, restored afterwards.
    inline void assertionFailed(uint32_t format, uint32_t file, uint64_t line, uint32_t function, uint32_t expression,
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
