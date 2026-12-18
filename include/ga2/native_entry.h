// The "typed entry" design shared by natives that have a guest-entry body reading a0.. from the context and a typed C++
// signature: a call from C++ (ctx->pc at no entry of the function) saves the caller's whole register file, hi/lo, pc,
// branch_pc and delay-slot flag, loads the typed arguments into a0.., points pc at the function's entry, runs the single
// guest-entry body on the caller's own sp and ra, and puts the saved state back. (Same design as Libc_strtol.) The state
// is not restored when the call unwinds through a scheduler transfer: the frame is gone then.
#pragma once

#include <cstdint>
#include <cstring>

namespace ga2::native_entry
{
    struct Saved
    {
        R5900Context *ctx;
        __m128i regs[32];
        uint64_t hi, lo;
        uint32_t pc, branchPc;
        bool inDelaySlot;

        Saved() : ctx(::ga2::g_env.ctx)
        {
            std::memcpy(regs, ctx->r, sizeof regs);
            hi = ctx->hi;
            lo = ctx->lo;
            pc = ctx->pc;
            branchPc = ctx->branch_pc;
            inDelaySlot = ctx->in_delay_slot;
        }
        // 32-bit argument: sign-extended into the 64-bit register as a guest caller leaves it
        void arg(unsigned reg, uint32_t value) const
        {
            ::ga2::abi::setScalarReg(ctx->r[reg], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        }
        void arg64(unsigned reg, uint64_t value) const { ::ga2::abi::setScalarReg(ctx->r[reg], value); }
        void enter(uint32_t target) const
        {
            ctx->pc = target;
            ctx->in_delay_slot = false;
        }
        void restore() const
        {
            R5900Context *now = ::ga2::g_env.ctx;
            std::memcpy(now->r, regs, sizeof regs);
            now->hi = hi;
            now->lo = lo;
            now->pc = pc;
            now->branch_pc = branchPc;
            now->in_delay_slot = inDelaySlot;
        }
    };

    inline bool atGuestEntry(uint32_t address)
    {
        const R5900Context *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == address;
    }
}
