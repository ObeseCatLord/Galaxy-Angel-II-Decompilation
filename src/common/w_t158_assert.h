// t158: the program's assertion as its callers have it: jal printf (C05648) with format, file, line, function and
// expression, then `break`, after which the code goes on.
#pragma once
#include "ga2gen.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w158
{
    // breakAddress: the address of the `break` instruction (the runtime records it as the exception address).
    inline void assertionFailed(uint32_t format, uint32_t file, uint32_t line, uint32_t function, uint32_t expression,
                                uint32_t breakAddress)
    {
        const auto sx = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
        // The printf's other register and float words are only spilled into its own dead frame.
        (void)Libc_printf(::ga2::gptr<const char>(format), sx(file), line, sx(function), sx(expression), 0u, 0u, 0u, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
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
