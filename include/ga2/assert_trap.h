#pragma once
// The program's assertion failure and divide trap, for natives (include after ga2gen.h).
//
// A failed assertion in the original is `printf(format, file, line, function, expression)` (C05648) followed by `break`,
// after which the code goes on with the next instruction. The runtime reports the break as a breakpoint exception and
// fails the thread's invocation; the recompiled code then continues exactly as written, and so does a native.
#include "ga2/disc.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
namespace trap
{
    // `break` at guest address `at`. `branch` != 0: the break sits in the delay slot of the branch at `branch`.
    inline void breakAt(uint32_t at, uint32_t branch = 0u)
    {
        auto &env = ::ga2::g_env;
        R5900Context *const ctx = env.ctx;
        if (!ctx || !env.runtime)
            return; // a unit test without a machine: nothing to raise
        const uint32_t savedPc = ctx->pc, savedBranch = ctx->branch_pc;
        const bool savedSlot = ctx->in_delay_slot;
        ctx->pc = at;
        if (branch != 0u)
        {
            ctx->branch_pc = branch;
            ctx->in_delay_slot = true;
        }
        env.runtime->handleBreak(env.rdram, ctx);
        ctx->pc = savedPc;
        ctx->branch_pc = savedBranch;
        ctx->in_delay_slot = savedSlot;
    }

    // The strings of one assertion: addresses as the listing loads them into a0 (format), a1 (file), a3 (function) and
    // t0 (expression); the line is a2.
    struct Assertion
    {
        uint32_t format, file, line, function, expression;
    };

    // The failure arm: call it where the listing tests the condition, then go on with the code after the `break`.
    inline void assertionFailed(const Assertion &a, uint32_t breakPc)
    {
        const auto word = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
        (void)Libc_printf(::ga2::gptr<const char>(a.format), word(a.file), word(a.line), word(a.function), word(a.expression),
                          0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        breakAt(breakPc);
    }

    // LO of `div dividend, divisor` (R5900): a zero divisor gives 1 for a negative dividend, else -1.
    inline int32_t divLo(int32_t dividend, int32_t divisor)
    {
        if (divisor == 0)
            return dividend < 0 ? 1 : -1;
        if (divisor == -1 && dividend == std::numeric_limits<int32_t>::min())
            return dividend;
        return dividend / divisor;
    }
} // namespace trap
GA2_END_DISC_NS
