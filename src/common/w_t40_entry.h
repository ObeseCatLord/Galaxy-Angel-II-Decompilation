#pragma once
// Guest-entry helpers for the t40 translations. When a native is entered from recompiled code (ctx->pc equals the
// function's entry) the frame has to leave the machine state the original leaves: sp, ra, branch_pc and pc at the JR,
// the argument registers at every call (a0-a3, t0-t3) and a charge of 8 cycles per JAL as the generated dispatch has
// (w_call_o2.cpp, w_call_i2.cpp). Entered any other way (ctx null or pc elsewhere) every helper does nothing, so the
// function body is the same readable code for both.
#include "ga2/guest.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

namespace ga2t40
{
    inline uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    enum Gpr : unsigned { V0 = 2, V1 = 3, A0 = 4, A1 = 5, A2 = 6, A3 = 7, T0 = 8, T1 = 9, T2 = 10, T3 = 11, T4 = 12,
                          T5 = 13, T6 = 14, T7 = 15, S0 = 16, S1 = 17, S2 = 18, S3 = 19, S4 = 20, SP = 29, RA = 31 };

    class Entry
    {
    public:
        // frameSize: the stack frame the original allocates with its first ADDIU on sp (0 for a leaf).
        explicit Entry(uint32_t entry, uint32_t frameSize = 0) : ctx_(::ga2::g_env.ctx), entry_(entry), frame_(frameSize)
        {
            if (ctx_ && ctx_->pc != entry)
                ctx_ = nullptr;
            if (ctx_)
            {
                sp0_ = static_cast<uint32_t>(get(SP));
                ra0_ = get(RA);
            }
        }
        explicit operator bool() const { return ctx_ != nullptr; }
        // The low 64 bits of a general register (0 when the function was not entered from recompiled code).
        uint64_t get(unsigned n) const { return ctx_ ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx_->r[n])) : 0u; }
        // Writes the low 64 bits of a general register (the upper half stays).
        void put(unsigned n, uint64_t v) const
        {
            if (ctx_)
                ::ga2::abi::setScalarReg(ctx_->r[n], v);
        }
        // Writes a 32-bit result sign-extended, as ADDIU/LUI/LW/ADDU leave it.
        void put32(unsigned n, uint32_t v) const { put(n, sx(v)); }

        // JAL at entry + site to the native at target; the callee returns to entry + ret. Returns the scheduler epoch
        // to hand to resume().
        uint64_t call(uint32_t site, uint32_t target, uint32_t ret)
        {
            uint64_t epoch = 0;
            if (ctx_)
            {
                auto *runtime = ::ga2::g_env.runtime;
                epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
                put32(SP, sp0_ - frame_);
                put32(RA, entry_ + ret);
                ctx_->branch_pc = entry_ + site;
                ctx_->in_delay_slot = false;
                ctx_->pc = target;
                ::ga2::abi::spin(8u); // the generated JAL dispatch checkpoint and charge
            }
            return epoch;
        }
        // After the callee returned: false when the frame was unwound by a scheduler transfer and must stop.
        bool resume(uint64_t epoch)
        {
            if (!ctx_)
                return true;
            ctx_ = ::ga2::g_env.ctx;
            if (!ctx_)
                return false;
            auto *runtime = ::ga2::g_env.runtime;
            if (runtime && runtime->eeScheduler().fiberEpoch() != epoch && !runtime->eeScheduler().fiberVirtualPass(ctx_))
            {
                runtime->eeScheduler().fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            return true;
        }
        // A taken backward branch at entry + branchOffset to entry + targetOffset: the generated checkpoint (32 cycles).
        void backedge(uint32_t branchOffset, uint32_t targetOffset)
        {
            if (!ctx_)
                return;
            auto *runtime = ::ga2::g_env.runtime;
            const uint64_t epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
            ctx_->pc = entry_ + targetOffset;
            ctx_->branch_pc = entry_ + branchOffset;
            ctx_->in_delay_slot = false;
            ::ga2::abi::spin(32u);
            ctx_ = ::ga2::g_env.ctx;
            if (ctx_ && runtime && runtime->eeScheduler().fiberEpoch() != epoch &&
                !runtime->eeScheduler().fiberVirtualPass(ctx_))
            {
                runtime->eeScheduler().fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
        }

        // JR $ra at entry + jrOffset with the frame popped and ra restored.
        void leave(uint32_t jrOffset)
        {
            if (!ctx_)
                return;
            put32(SP, sp0_);
            put(RA, ra0_);
            ctx_->branch_pc = entry_ + jrOffset;
            ctx_->in_delay_slot = false;
            ctx_->pc = static_cast<uint32_t>(ra0_);
        }
        // J target at entry + jOffset with the frame popped and ra restored (the target then returns for us).
        uint64_t tail(uint32_t jOffset, uint32_t target)
        {
            uint64_t epoch = 0;
            if (ctx_)
            {
                auto *runtime = ::ga2::g_env.runtime;
                epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
                put32(SP, sp0_);
                put(RA, ra0_);
                ctx_->branch_pc = entry_ + jOffset;
                ctx_->in_delay_slot = false;
                ctx_->pc = target;
            }
            return epoch;
        }

    private:
        R5900Context *ctx_;
        uint32_t entry_;
        uint32_t frame_;
        uint32_t sp0_ = 0;
        uint64_t ra0_ = 0;
    };
}
