#pragma once
// Register mirror for the t36 natives. A native entered from guest code (ctx->pc == its entry) keeps every register
// lane the original leaves, charges the call-site cycles and re-enters nested natives the way the stock jal does;
// called from C++ it keeps the same values in a local array. Requires "ga2gen.h" before this header.
#include "ga2/guest.h"

#include <array>
#include <cstdint>
#include <optional>

namespace ga2::t36
{
    enum Reg : unsigned
    {
        zero = 0, v0 = 2, v1 = 3, a0 = 4, a1 = 5, a2 = 6, a3 = 7, t0 = 8, t1 = 9, t2 = 10, t3 = 11, t4 = 12, t5 = 13,
        t6 = 14, t7 = 15, s0 = 16, s1 = 17, s2 = 18, s3 = 19, s4 = 20, s5 = 21, s6 = 22, s7 = 23, t8 = 24, t9 = 25,
        gp = 28, sp = 29, s8 = 30, fp = 30, ra = 31
    };

    inline uint64_t sx(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
    // lui: the high half, sign-extended
    inline uint64_t lui(uint32_t imm16) { return sx(imm16 << 16); }

    class Regs
    {
    public:
        explicit Regs(uint32_t entry) : ctx_(::ga2::g_env.ctx), entry_(entry)
        {
            if (ctx_ && ctx_->pc != entry)
                ctx_ = nullptr;
        }
        bool guest() const { return ctx_ != nullptr; }
        uint32_t entry() const { return entry_; }
        R5900Context *ctx() const { return ctx_; }
        uint64_t get(unsigned r) const
        {
            return ctx_ ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx_->r[r])) : local_[r];
        }
        uint32_t w(unsigned r) const { return static_cast<uint32_t>(get(r)); }
        void put(unsigned r, uint64_t value)
        {
            if (!ctx_)
            {
                local_[r] = value;
                return;
            }
            ctx_->r[r] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(static_cast<int64_t>(value)),
                                            _mm_srli_si128(ctx_->r[r], 8));
        }
        // value of a word register after a 32-bit result
        void putw(unsigned r, uint32_t value) { put(r, sx(value)); }
        // C++ entry: the arguments are the register values the caller set
        void arg(unsigned r, uint64_t value)
        {
            if (!ctx_)
                local_[r] = value;
        }
        // jal at entry+site to a native callee (which re-enters by pc); charges the call
        void jal(uint32_t site, uint32_t callee, uint32_t cycles = 8u)
        {
            if (!ctx_)
                return;
            put(ra, entry_ + site + 8u);
            ctx_->branch_pc = entry_ + site;
            ctx_->pc = callee;
            ctx_->in_delay_slot = false;
            ::ga2::abi::spin(cycles);
        }
        // the callee has no body of its own (a bare jr ra): it leaves control at the return address
        void leafReturn(uint32_t callee)
        {
            if (!ctx_)
                return;
            ctx_->branch_pc = callee;
            ctx_->pc = static_cast<uint32_t>(get(ra));
            ctx_->in_delay_slot = false;
        }
        // a native callee came back (it may have switched fibers)
        void back()
        {
            if (ctx_)
                ctx_ = ::ga2::g_env.ctx;
        }
        // a taken backward branch at entry+site back to entry+target charges one checkpoint
        void loop(uint32_t site, uint32_t target, uint32_t cycles = 32u)
        {
            if (!ctx_)
                return;
            ctx_->branch_pc = entry_ + site;
            ctx_->pc = entry_ + target;
            ctx_->in_delay_slot = false;
            ::ga2::abi::spin(cycles);
            ctx_ = ::ga2::g_env.ctx;
        }
        // HI/LO
        uint64_t lo() const { return ctx_ ? static_cast<uint64_t>(ctx_->lo) : lo_; }
        uint64_t hi() const { return ctx_ ? static_cast<uint64_t>(ctx_->hi) : hi_; }
        void setLoHi(uint64_t lo, uint64_t hi)
        {
            if (ctx_)
            {
                ctx_->lo = lo;
                ctx_->hi = hi;
            }
            else
            {
                lo_ = lo;
                hi_ = hi;
            }
        }
        // mult rd, rs, rt (signed 32-bit operands; rd receives LO)
        void mult(unsigned rd, uint64_t rs, uint64_t rt)
        {
            const int64_t product = static_cast<int64_t>(static_cast<int32_t>(rs)) * static_cast<int32_t>(rt);
            setLoHi(sx(static_cast<uint32_t>(product)), sx(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32u)));
            put(rd, lo());
        }
        // frame: sp -= size, store the listed registers at the listed offsets
        // Called from C++ (no guest frame of its own) the locals live in a frame below the caller's sp, as the original's
        // would; without a native-call context there is no frame (functions with locals then need one).
        uint32_t enter(uint32_t size)
        {
            if (!ctx_)
            {
                if (::ga2::g_env.ctx)
                    return temp_.emplace(size).addr();
                return 0u;
            }
            const uint32_t frame = w(sp) - size;
            putw(sp, frame);
            return frame;
        }
        void save(uint32_t frame, unsigned r, uint32_t offset)
        {
            if (ctx_)
                ::ga2::store<uint64_t>(frame + offset, get(r));
        }
        void restore(uint32_t frame, unsigned r, uint32_t offset)
        {
            if (ctx_)
                put(r, ::ga2::load<uint64_t>(frame + offset));
        }
        // jr ra at entry+site (the delay slot has run)
        void ret(uint32_t site)
        {
            if (!ctx_)
                return;
            ctx_->pc = static_cast<uint32_t>(get(ra));
            ctx_->branch_pc = entry_ + site;
            ctx_->in_delay_slot = false;
        }

    private:
        R5900Context *ctx_;
        uint32_t entry_;
        std::array<uint64_t, 32> local_{};
        uint64_t lo_ = 0, hi_ = 0;
        std::optional<::ga2::GuestFrame> temp_;
    };

    inline uint32_t ld(uint64_t address) { return ::ga2::load<uint32_t>(static_cast<uint32_t>(address)); }
    inline void st(uint64_t address, uint64_t value)
    {
        ::ga2::store<uint32_t>(static_cast<uint32_t>(address), static_cast<uint32_t>(value));
    }
    // lw: sign-extended word
    inline uint64_t lw(uint64_t address) { return sx(ld(address)); }
}
