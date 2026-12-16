#pragma once
// Helpers shared by the t37 translations: the machine state the original leaves when a native is entered from
// recompiled code (ctx->pc equals the function's entry) and the way it hands a jal/j to another native (ra, sp,
// branch_pc and pc as the callee's guest entry expects them), following heap_delete_wrappers.cpp and w_call_o1.cpp.
#include "ga2/guest.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

namespace ga2t37
{
    inline uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    enum Gpr : unsigned { V0 = 2, V1 = 3, A0 = 4, A1 = 5, A2 = 6, A3 = 7, T0 = 8, T1 = 9, T2 = 10, T3 = 11, T4 = 12,
                          T5 = 13, T6 = 14, T7 = 15, S0 = 16, S1 = 17, S2 = 18, S3 = 19, S4 = 20, S5 = 21, T8 = 24,
                          T9 = 25, SP = 29, RA = 31 };

    class T37Entry
    {
    public:
        // frame: the stack frame size the original allocates (the callee natives derive their own frames from sp).
        explicit T37Entry(uint32_t e, uint32_t frameSize = 0) : ctx_(::ga2::g_env.ctx), entry_(e), frame_(frameSize)
        {
            if (ctx_ && ctx_->pc != e)
                ctx_ = nullptr;
            if (ctx_)
            {
                sp0_ = low(SP);
                ra0_ = get(RA);
            }
        }
        explicit operator bool() const { return ctx_ != nullptr; }
        uint64_t get(unsigned n) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx_->r[n])); }
        uint32_t low(unsigned n) const { return static_cast<uint32_t>(get(n)); }
        void reg(unsigned n, uint64_t v) const
        {
            if (ctx_)
                ::ga2::abi::setScalarReg(ctx_->r[n], v);
        }
        void w(unsigned n, uint32_t v) const { reg(n, sext(v)); }
        R5900Context *ctx() const { return ctx_; }

        // JAL at entry + site to a native at target; the callee returns to entry + ret. Returns the scheduler epoch.
        uint64_t begin(uint32_t site, uint32_t target, uint32_t ret)
        {
            uint64_t epoch = 0;
            if (ctx_)
            {
                auto *runtime = ::ga2::g_env.runtime;
                epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
                reg(SP, sext(sp0_ - frame_));
                reg(RA, sext(entry_ + ret));
                ctx_->branch_pc = entry_ + site;
                ctx_->pc = target;
                ctx_->in_delay_slot = false;
            }
            return epoch;
        }
        // After the callee returned: false when the frame must stop (it was unwound by a scheduler transfer).
        bool resume(uint64_t epoch)
        {
            if (!ctx_)
                return true;
            ctx_ = ::ga2::g_env.ctx;
            if (!ctx_)
                return false;
            auto *runtime = ::ga2::g_env.runtime;
            if (runtime && runtime->eeScheduler().fiberEpoch() != epoch &&
                !runtime->eeScheduler().fiberVirtualPass(ctx_))
            {
                runtime->eeScheduler().fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            return true;
        }
        // JR $ra at entry + jrOffset with the frame popped and ra restored.
        void leave(uint32_t jrOffset)
        {
            if (!ctx_)
                return;
            reg(SP, sext(sp0_));
            reg(RA, ra0_);
            ctx_->branch_pc = entry_ + jrOffset;
            ctx_->pc = static_cast<uint32_t>(ra0_);
            ctx_->in_delay_slot = false;
        }
        // J target at entry + jOffset with the frame popped and ra restored; the caller then runs the native target,
        // which finishes the guest return itself.
        uint64_t tail(uint32_t jOffset, uint32_t target)
        {
            uint64_t epoch = 0;
            if (ctx_)
            {
                auto *runtime = ::ga2::g_env.runtime;
                epoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
                reg(SP, sext(sp0_));
                reg(RA, ra0_);
                ctx_->branch_pc = entry_ + jOffset;
                ctx_->pc = target;
                ctx_->in_delay_slot = false;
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
