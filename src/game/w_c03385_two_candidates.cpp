#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t reg64(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t reg32(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(reg64(ctx, index));
    }

    uint64_t signWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void set64(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], static_cast<int64_t>(value));
    }

    void set32(R5900Context &ctx, unsigned index, uint32_t value)
    {
        set64(ctx, index, signWord(value));
    }
}

// orig zettai 0x001d5a48, mugen-1 0x001edc88, mugen-2 0x001d74f0, eigou-1 0x001f7d38, eigou-2 0x001ee868; cluster C03385
// Scans the two candidate words at self + 0x94 and returns one when C03363 accepts a nonzero candidate.
uint32_t Game_TestFirstTwoCandidates_C03385(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_TestFirstTwoCandidates_C03385;
    if (!ctx || ctx->pc != entry)
    {
        return (field<uint32_t>(self, 0x94u) != 0u || field<uint32_t>(self, 0x98u) != 0u) ? 1u : 0u;
    }

    const uint64_t entryS0 = reg64(*ctx, 16u);
    const uint64_t entryS1 = reg64(*ctx, 17u);
    const uint64_t entryRa = reg64(*ctx, 31u);
    const uint32_t frameSp = reg32(*ctx, 29u) - 0x20u;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();

    // Prologue: save ra, s0, and s1; then s0 points at the first candidate.
    set32(*ctx, 29u, frameSp);
    ::ga2::store<uint64_t>(frameSp + 0x10u, entryRa);
    ::ga2::store<uint64_t>(frameSp, entryS0);
    set32(*ctx, 16u, reg32(*ctx, 4u) + 0x94u);
    ::ga2::store<uint64_t>(frameSp + 8u, entryS1);
    set64(*ctx, 17u, 0u);

    // The initial lw/nop precede the loop head at entry + 0x20.
    set32(*ctx, 2u, field<uint32_t>(gptr<void>(reg32(*ctx, 16u)), 0u));
    ctx->pc = entry + 0x20u;
    uint32_t result = 0u;
    bool loopParked = false;

    for (;;)
    {
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return result;

        // addiu s0,s0,4; beqz v0 with daddu a0,v0,zero in its delay slot.
        const uint32_t nextSlot = reg32(*ctx, 16u) + 4u;
        set32(*ctx, 16u, nextSlot);
        ctx->pc = entry + 0x24u;
        ctx->branch_pc = entry + 0x24u;
        ctx->in_delay_slot = true;
        ctx->pc = entry + 0x28u;
        set64(*ctx, 4u, reg64(*ctx, 2u));
        ctx->in_delay_slot = false;

        bool counterAdvanced = false;
        if (reg64(*ctx, 2u) != 0u)
        {
            // JAL C03363. Its return address is the following beqz at entry + 0x34.
            set32(*ctx, 31u, entry + 0x34u);
            ctx->branch_pc = entry + 0x2cu;
            ctx->pc = kAddr_Game_C03363;
            ctx->in_delay_slot = false;
            const uint64_t callEpoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u);

            // spin may suspend this native frame. Continue using the resumed live context.
            ctx = ::ga2::g_env.ctx;
            if (!ctx)
                return result;
            ctx->pc = kAddr_Game_C03363; // resumed JAL target
            (void)Game_C03363();
            ctx = ::ga2::g_env.ctx;
            if (!ctx)
                return result;

            // beqz v0, target; addiu s1,s1,1 executes in the branch delay slot.
            ctx->pc = entry + 0x34u;
            if (scheduler.fiberEpoch() != callEpoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            const bool calleeReturnedZero = reg64(*ctx, 2u) == 0u;
            ctx->branch_pc = entry + 0x34u;
            ctx->in_delay_slot = true;
            ctx->pc = entry + 0x38u;
            set32(*ctx, 17u, reg32(*ctx, 17u) + 1u);
            ctx->in_delay_slot = false;
            counterAdvanced = true;
            if (!calleeReturnedZero)
            {
                // b +7; addiu v0,zero,1 in the branch delay slot.
                ctx->pc = entry + 0x3cu;
                ctx->branch_pc = entry + 0x3cu;
                ctx->in_delay_slot = true;
                ctx->pc = entry + 0x40u;
                set32(*ctx, 2u, 1u);
                ctx->in_delay_slot = false;
                ctx->pc = entry + 0x5cu;
                result = 1u;
                break;
            }
            // A zero callee result branches to the shared loop-count check at entry + 0x4c.
            ctx->pc = entry + 0x4cu;
        }
        else
        {
            // The taken beqz skips the callee and lands on addiu s1,s1,1.
            ctx->pc = entry + 0x48u;
            if (loopParked)
            {
                if (!scheduler.fiberVirtualPass(ctx))
                {
                    scheduler.fiberRearmResumeThrow();
                    throw EeDispatcherTransfer{};
                }
                ctx = ::ga2::g_env.ctx;
            }
        }

        // addiu s1,s1,1; sltiu v0,s1,2; bnel v0,zero with lw v0,0(s0) in its delay slot.
        ctx = ::ga2::g_env.ctx;
        if (!ctx)
            return result;
        if (!counterAdvanced)
            set32(*ctx, 17u, reg32(*ctx, 17u) + 1u);
        ctx->pc = entry + 0x4cu;
        if (loopParked)
        {
            if (!scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            ctx = ::ga2::g_env.ctx;
        }
        const bool anotherSlot = reg64(*ctx, 17u) < 2u;
        set64(*ctx, 2u, anotherSlot ? 1u : 0u);
        ctx->pc = entry + 0x50u;
        if (anotherSlot)
        {
            ctx->branch_pc = entry + 0x50u;
            ctx->in_delay_slot = true;
            ctx->pc = entry + 0x54u;
            set32(*ctx, 2u, field<uint32_t>(gptr<void>(reg32(*ctx, 16u)), 0u));
            ctx->in_delay_slot = false;
            ctx->pc = entry + 0x20u;
            const uint64_t loopEpoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(32u);
            // The stock checkpoint returns at the loop head, then the dispatcher charges a
            // separate pass before that fragment continues. Preserve that pass only when the
            // checkpoint actually parked this fiber.
            ctx = ::ga2::g_env.ctx;
            if (ctx && scheduler.fiberEpoch() != loopEpoch)
            {
                loopParked = true;
                if (!scheduler.fiberVirtualPass(ctx))
                {
                    scheduler.fiberRearmResumeThrow();
                    throw EeDispatcherTransfer{};
                }
                ctx = ::ga2::g_env.ctx;
            }
            continue;
        }

        // The not-taken branch-likely skips its delay slot; addu v0,zero,zero follows.
        ctx->pc = entry + 0x58u;
        set64(*ctx, 2u, 0u);
        result = 0u;
        break;
    }

    // Epilogue restores s0/s1/ra from the live frame and executes sp += 0x20 in jr's delay slot.
    ctx = ::ga2::g_env.ctx;
    if (ctx)
    {
        const uint32_t liveFrame = reg32(*ctx, 29u);
        set64(*ctx, 16u, ::ga2::load<uint64_t>(liveFrame));
        set64(*ctx, 17u, ::ga2::load<uint64_t>(liveFrame + 8u));
        set64(*ctx, 31u, ::ga2::load<uint64_t>(liveFrame + 0x10u));
        set32(*ctx, 2u, result);
        ctx->branch_pc = entry + 0x68u;
        ctx->pc = static_cast<uint32_t>(reg64(*ctx, 31u));
        set32(*ctx, 29u, liveFrame + 0x20u);
        ctx->in_delay_slot = false;
    }
    return result;
}

GA2_END_DISC_NS
