#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

uint32_t Axl_GetLow2BitsOfIndirectWord(::ga2::gptr<void> self);
float Timer_ConvertTicksFolded(uint64_t ticks, uint64_t mode);
float Timer_ConvertTicksScaled(uint64_t ticks, uint64_t mode);
float Timer_ConvertTicks(uint64_t ticks, uint64_t mode);
void Libgcc_FloatsidfGuestEffects();
void Libgcc_Muldf3GuestEffects();
void Libgcc_Adddf3GuestEffects();
void Libgcc_Truncdfsf2GuestEffects();

namespace
{
    uint64_t scalar(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    uint32_t low32(uint64_t value) { return static_cast<uint32_t>(value); }

    void set64(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    void set32(unsigned index, uint32_t value)
    {
        set64(index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    bool guestEntry(uint32_t entry)
    {
        return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == entry;
    }

    void spinCheckpoint(uint32_t callee, uint32_t branch, uint32_t link)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || !::ga2::g_env.runtime)
            return;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ctx->pc = callee;
        ctx->branch_pc = branch;
        ctx->in_delay_slot = false;
        set32(31u, link);
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    uint32_t floatCallOffset(float (*convert)(uint64_t, uint64_t), uint64_t mode, bool high)
    {
        static constexpr uint32_t folded[4] = {0x40u, 0x80u, 0xc0u, 0x100u};
        static constexpr uint32_t scaled[4] = {0x40u, 0x88u, 0xd0u, 0x138u};
        static constexpr uint32_t regular[4] = {0x40u, 0x98u, 0xd0u, 0x130u};
        if (mode > 3u)
            return 0u;
        const uint32_t base = convert == Timer_ConvertTicksFolded ? folded[mode]
                            : convert == Timer_ConvertTicksScaled ? scaled[mode]
                                                                 : regular[mode];
        return base + (high ? 0x14u : 0u);
    }

    void callFloatHelper(uint32_t entry, uint32_t siteOffset, uint32_t target, void (*effects)())
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        set32(31u, entry + siteOffset + 8u);
        ctx->pc = target;
        ctx->branch_pc = entry + siteOffset;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        effects();
    }

    // Guest-side counterpart of __floatdisf (C05509). Its generated body
    // decomposes the integer and calls the already-native libgcc guest-effect
    // handlers; the typed function alone skips these checkpoints and clobbers.
    void floatdisfGuestEffects()
    {
        constexpr uint32_t entry = kAddr_Libgcc_floatdisf;
        auto *ctx = ::ga2::g_env.ctx;
        const uint64_t input = scalar(4u);
        const uint32_t frame = low32(scalar(29u)) - 0x20u;
        set32(29u, frame);
        ::ga2::at<uint64_t>(frame + 8u) = scalar(17u);
        set64(17u, input);
        set32(2u, UINT32_MAX);
        set64(2u, scalar(2u) >> 11u);
        const uint64_t cutoffPlus = scalar(17u) + scalar(2u);
        set64(3u, (UINT64_MAX << 11u) >> 10u);
        set64(3u, scalar(3u) < cutoffPlus ? 1u : 0u);
        set64(2u, scalar(17u) & 0x7ffu);
        ::ga2::at<uint64_t>(frame) = scalar(16u);
        ::ga2::at<uint64_t>(frame + 0x10u) = scalar(18u);
        const bool stickyRange = scalar(3u) != 0u;
        ::ga2::at<uint64_t>(frame + 0x18u) = scalar(31u); // unconditional branch-delay spill
        if (stickyRange)
        {
            const bool discarded = scalar(2u) != 0u;
            set32(2u, 0x800u); // delay slot runs on both paths
            if (discarded)
                set64(17u, scalar(17u) | scalar(2u));
        }

        set64(16u, 0x40f0000000000000ull); // 2^16, lui/ori/dsll32 sequence
        set64(4u, static_cast<uint64_t>(static_cast<int64_t>(scalar(17u)) >> 32u));
        callFloatHelper(entry, 0x54u, kAddr_Libgcc_floatsidf, &Libgcc_FloatsidfGuestEffects);

        set64(4u, scalar(2u));
        set64(5u, scalar(16u));
        callFloatHelper(entry, 0x64u, kAddr_Libgcc_muldf3, &Libgcc_Muldf3GuestEffects);

        set64(5u, scalar(16u));
        set64(4u, scalar(2u));
        set64(16u, scalar(17u) & 0xffffffffull); // jal delay slot
        callFloatHelper(entry, 0x7cu, kAddr_Libgcc_muldf3, &Libgcc_Muldf3GuestEffects);

        set64(16u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(scalar(16u)))));
        set64(18u, scalar(2u));
        set64(4u, scalar(16u));
        callFloatHelper(entry, 0x90u, kAddr_Libgcc_floatsidf, &Libgcc_FloatsidfGuestEffects);

        set64(5u, 0x41f0000000000000ull); // 2^32
        if (static_cast<int64_t>(scalar(16u)) < 0)
        {
            set64(4u, scalar(2u));
            callFloatHelper(entry, 0xacu, kAddr_Libgcc_adddf3, &Libgcc_Adddf3GuestEffects);
        }
        set64(5u, scalar(2u));
        set64(4u, scalar(18u));
        callFloatHelper(entry, 0xbcu, kAddr_Libgcc_adddf3, &Libgcc_Adddf3GuestEffects);

        set64(4u, scalar(2u));
        callFloatHelper(entry, 0xc8u, kAddr_Libgcc_truncdfsf2, &Libgcc_Truncdfsf2GuestEffects);

        ctx = ::ga2::g_env.ctx;
        const uint32_t liveFrame = low32(scalar(29u));
        set64(16u, ::ga2::at<uint64_t>(liveFrame));
        set64(17u, ::ga2::at<uint64_t>(liveFrame + 8u));
        set64(18u, ::ga2::at<uint64_t>(liveFrame + 0x10u));
        set64(31u, ::ga2::at<uint64_t>(liveFrame + 0x18u));
        const uint32_t returnPc = low32(scalar(31u));
        set32(29u, liveFrame + 0x20u);
        ctx->branch_pc = entry + 0xe0u;
        ctx->in_delay_slot = false;
        ctx->pc = returnPc;
    }

    float scaleTickFloat(float (*convert)(uint64_t, uint64_t), float ticks, uint64_t mode)
    {
        if (convert == Timer_ConvertTicksFolded)
        {
            if (mode == 0u) return ticks * ::ga2::floatFromBits(0x31e90452u);
            if (mode == 1u) return ticks * ::ga2::floatFromBits(0x33e90452u);
            if (mode == 2u) return ticks * ::ga2::floatFromBits(0x35e90452u);
            if (mode == 3u) return ticks * ::ga2::fdivS(::ga2::floatFromBits(0x3f800000u), static_cast<float>(::ga2::at<int32_t>(kData_TickScaleInt)));
            return 0.0f;
        }
        if (convert == Timer_ConvertTicksScaled)
        {
            const float w100 = ::ga2::at<float>(kData_TickScaleFloat) * ::ga2::floatFromBits(0x42c80000u);
            if (mode == 0u) return ticks * (w100 / ::ga2::floatFromBits(0x4d0ca000u));
            if (mode == 1u) return ticks * ((w100 * 16.0f) / ::ga2::floatFromBits(0x4d0ca000u));
            if (mode == 2u) return ticks * ((w100 * 256.0f) / ::ga2::floatFromBits(0x4d0ca000u));
            if (mode == 3u) return ticks * ::ga2::fdivS(w100, static_cast<float>(::ga2::at<int32_t>(kData_TickScaleInt)));
            return 0.0f;
        }
        if (mode == 0u) return ticks * (static_cast<float>(::ga2::at<int32_t>(kData_TickScaleInt)) / ::ga2::floatFromBits(0x4d0ca000u));
        if (mode == 1u) return ticks * ((static_cast<float>(::ga2::at<int32_t>(kData_TickScaleInt)) * 16.0f) / ::ga2::floatFromBits(0x4d0ca000u));
        if (mode == 2u) return ticks * ((static_cast<float>(::ga2::at<int32_t>(kData_TickScaleInt)) * 256.0f) / ::ga2::floatFromBits(0x4d0ca000u));
        if (mode == 3u) return ticks;
        return 0.0f;
    }

    float timerState(uint32_t entry, uint32_t tickOffset, float (*convert)(uint64_t, uint64_t))
    {
        const uint32_t state = kData_StateBlock_7f8d20;
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry)
        {
            if (::ga2::at<int32_t>(state + 0x94u) < 0)
                return 0.0f;
            const uint64_t ticks = ::ga2::at<uint64_t>(state + tickOffset);
            const uint32_t mode = Axl_GetLow2BitsOfIndirectWord(::ga2::gptr<void>(state + 0x98u));
            return convert(ticks, mode);
        }

        // Prologue: lui/addiu state, allocate 0x10, save s0; bltz delay always saves ra.
        const uint64_t entryS0 = scalar(16u);
        const uint64_t entryRa = scalar(31u);
        const uint32_t callerSp = low32(scalar(29u));
        const uint32_t frameSp = callerSp - 0x10u;
        ctx->pc = entry;
        set32(2u, static_cast<uint32_t>(kData_StateBlock_7f8d20 & 0xffff0000u));
        set32(29u, frameSp);
        ::ga2::at<uint64_t>(frameSp) = entryS0;
        const uint32_t stateWord = ::ga2::at<uint32_t>(state + 0x94u);
        set32(3u, state);
        set32(2u, stateWord); // lw v0, +0x94, sign-extended
        set32(4u, state + 0x98u);
        ::ga2::at<uint64_t>(frameSp + 8u) = entryRa; // branch delay store

        if (static_cast<int32_t>(stateWord) < 0)
        {
            ctx->branch_pc = entry + 0x18u;
            ctx->in_delay_slot = false;
            ctx->pc = entry + 0x48u; // branch target: mtc1 zero,f0
            ctx->f[0] = 0.0f;
            set64(16u, ::ga2::at<uint64_t>(frameSp));
            set64(31u, ::ga2::at<uint64_t>(frameSp + 8u));
            const uint32_t returnPc = low32(scalar(31u));
            set32(29u, frameSp + 0x10u); // jr delay slot
            ctx->branch_pc = entry + 0x54u;
            ctx->in_delay_slot = false;
            ctx->pc = returnPc;
            return 0.0f;
        }

        const uint64_t ticks = ::ga2::at<uint64_t>(state + tickOffset);
        set64(16u, ticks); // ld s0, tickOffset(v1)
        // C04570 is a leaf: JAL dispatch has one 8-cycle checkpoint; its JR delay is nop.
        const uint32_t modeEntry = kAddr_Axl_GetLow2BitsOfIndirectWord;
        spinCheckpoint(modeEntry, entry + 0x24u, entry + 0x2cu);
        ctx = ::ga2::g_env.ctx;
        const uint32_t modePointer = low32(scalar(4u)); // resume from live a0
        const uint32_t indirect = ::ga2::at<uint32_t>(modePointer);
        const uint32_t mode = Axl_GetLow2BitsOfIndirectWord(::ga2::gptr<void>(modePointer));
        set32(3u, indirect);
        set32(2u, mode);
        ctx->branch_pc = modeEntry + 8u; // C04570 jr ra, nop delay
        ctx->in_delay_slot = false;
        ctx->pc = low32(scalar(31u));

        // Caller continuation: reload saved ra, pass s0/v0 in a0/a1, restore s0,
        // then the tail J uses addiu sp,+0x10 in its delay slot.
        set64(31u, ::ga2::at<uint64_t>(low32(scalar(29u)) + 8u));
        set64(5u, scalar(2u));
        set64(4u, scalar(16u));
        set64(16u, ::ga2::at<uint64_t>(low32(scalar(29u))));
        const uint32_t converterEntry = convert == Timer_ConvertTicksFolded ? kAddr_Timer_ConvertTicksFolded
                                      : convert == Timer_ConvertTicksScaled ? kAddr_Timer_ConvertTicksScaled
                                                                           : kAddr_Timer_ConvertTicks;
        const uint32_t converterRa = low32(scalar(31u));
        const uint32_t tailSp = low32(scalar(29u)) + 0x10u;
        ctx->branch_pc = entry + 0x3cu;
        ctx->in_delay_slot = false;
        set32(29u, tailSp);
        ctx->pc = converterEntry;

        // Each converter saves RA in its own 0x10 frame and dispatches C05509
        // once for modes 0..3. The high-half path uses (ticks >> 1) | (ticks & 1)
        // in the JAL delay sequence; both call sites are represented separately.
        const uint32_t guestMode = low32(scalar(5u));
        const uint64_t guestTicks = scalar(4u);
        const bool high = (guestTicks >> 63u) != 0u;
        const uint32_t callOffset = floatCallOffset(convert, guestMode, high);
        if (callOffset != 0u)
        {
            const uint32_t converterSp = low32(scalar(29u)) - 0x10u;
            set32(29u, converterSp);
            ::ga2::at<uint64_t>(converterSp) = scalar(31u);
            set64(3u, guestTicks);
            set64(2u, guestTicks >> 1u);
            set64(4u, high ? ((guestTicks >> 1u) | (guestTicks & 1u)) : guestTicks);
            spinCheckpoint(kAddr_Libgcc_floatdisf, converterEntry + callOffset,
                           converterEntry + callOffset + 8u);
            floatdisfGuestEffects();
            ctx = ::ga2::g_env.ctx;
            ctx->pc = converterEntry + callOffset + 8u;
            ctx->in_delay_slot = false;
            // The branch was selected before C05509. Its returned f0 is copied
            // or doubled by the generated delay/continuation sequence.
            const float helperFloat = ctx->f[0];
            const float ticksFloat = high ? helperFloat + helperFloat : helperFloat;
            if (convert == Timer_ConvertTicksFolded)
            {
                if (guestMode == 3u)
                {
                    ctx->f[2] = ticksFloat;
                    ctx->f[1] = static_cast<float>(::ga2::at<int32_t>(kData_TickScaleInt));
                    set32(2u, ((kData_TickScaleInt + 0x8000u) & 0xffff0000u));
                    set32(1u, 0x3f800000u);
                }
                else
                {
                    ctx->f[1] = ticksFloat;
                    set32(1u, guestMode == 0u ? 0x31e90452u : guestMode == 1u ? 0x33e90452u : 0x35e90452u);
                }
            }
            else if (convert == Timer_ConvertTicksScaled)
            {
                ctx->f[(guestMode == 0u || guestMode == 3u) ? 3u : 4u] = ticksFloat;
                if (guestMode == 3u)
                {
                    ctx->f[2] = ::ga2::floatFromBits(0x42c80000u);
                    ctx->f[1] = static_cast<float>(::ga2::at<int32_t>(kData_TickScaleInt));
                    set32(3u, ((kData_TickScaleInt + 0x8000u) & 0xffff0000u));
                    set32(2u, ((kData_TickScaleInt + 0x8000u) & 0xffff0000u));
                    set32(1u, 0x42c80000u);
                }
                else
                {
                    ctx->f[2] = ::ga2::floatFromBits(0x42c80000u);
                    ctx->f[1] = ::ga2::floatFromBits(0x4d0ca000u);
                    if (guestMode == 1u) ctx->f[3] = ::ga2::floatFromBits(0x41800000u);
                    if (guestMode == 2u) ctx->f[3] = ::ga2::floatFromBits(0x43800000u);
                    set32(2u, ((kData_TickScaleInt + 0x8000u) & 0xffff0000u));
                    set32(1u, 0x4d0ca000u);
                }
            }
            else
            {
                if (guestMode == 0u)
                {
                    ctx->f[2] = ticksFloat;
                    ctx->f[1] = ::ga2::floatFromBits(0x4d0ca000u);
                    set32(2u, ((kData_TickScaleInt + 0x8000u) & 0xffff0000u));
                    set32(1u, 0x4d0ca000u);
                }
                else if (guestMode == 1u || guestMode == 2u)
                {
                    ctx->f[3] = ticksFloat;
                    ctx->f[2] = ::ga2::floatFromBits(guestMode == 1u ? 0x41800000u : 0x43800000u);
                    ctx->f[1] = ::ga2::floatFromBits(0x4d0ca000u);
                    set32(2u, ((kData_TickScaleInt + 0x8000u) & 0xffff0000u));
                    set32(1u, 0x4d0ca000u);
                }
            }
            const float result = scaleTickFloat(convert, ticksFloat, guestMode);
            ctx = ::ga2::g_env.ctx;
            ctx->f[0] = result;
            const uint32_t liveSp = low32(scalar(29u));
            set64(31u, ::ga2::at<uint64_t>(liveSp));
            const uint32_t liveReturn = low32(scalar(31u));
            set32(29u, liveSp + 0x10u);
            const uint32_t converterJr = convert == Timer_ConvertTicksFolded ? 0x150u
                                       : convert == Timer_ConvertTicksScaled ? 0x198u : 0x160u;
            ctx->branch_pc = converterEntry + converterJr;
            ctx->in_delay_slot = false;
            ctx->pc = liveReturn;
            return result;
        }

        // Invalid selector modes return zero directly from the conversion body.
        const float result = convert(scalar(4u), scalar(5u));
        ctx = ::ga2::g_env.ctx;
        ctx->f[0] = result;
        const uint32_t converterJr = convert == Timer_ConvertTicksFolded ? 0x150u
                                   : convert == Timer_ConvertTicksScaled ? 0x198u : 0x160u;
        ctx->branch_pc = converterEntry + converterJr;
        ctx->in_delay_slot = false;
        ctx->pc = converterRa;
        return result;
    }
}

// orig zettai 0x002244f0, mugen-1 0x0023df48, mugen-2 0x00225fa0, eigou-1 0x0024ac48, eigou-2 0x0023efb8; cluster C04583
// Uses the +0xc0 timer word, obtains the selector through C04570, then tail-calls C04560.
float Timer_StateTicksFolded_C04583() { return timerState(kAddr_Timer_StateTicksFolded_C04583, 0xc0u, Timer_ConvertTicksFolded); }

// orig zettai 0x00224550, mugen-1 0x0023dfa8, mugen-2 0x00226000, eigou-1 0x0024aca8, eigou-2 0x0023f018; cluster C04584
// Uses the +0xc0 timer word, obtains the selector through C04570, then tail-calls C04561.
float Timer_StateTicksScaled_C04584() { return timerState(kAddr_Timer_StateTicksScaled_C04584, 0xc0u, Timer_ConvertTicksScaled); }

// orig zettai 0x002245b0, mugen-1 0x0023e008, mugen-2 0x00226060, eigou-1 0x0024ad08, eigou-2 0x0023f078; cluster C04585
// Uses the +0xc0 timer word, obtains the selector through C04570, then tail-calls C04562.
float Timer_StateTicks_C04585() { return timerState(kAddr_Timer_StateTicks_C04585, 0xc0u, Timer_ConvertTicks); }

// orig zettai 0x00224610, mugen-1 0x0023e068, mugen-2 0x002260c0, eigou-1 0x0024ad68, eigou-2 0x23f0d8; cluster C04586
// Uses the +0xc8 timer word, obtains the selector through C04570, then tail-calls C04560.
float Timer_StateTicksFoldedAlt_C04586() { return timerState(kAddr_Timer_StateTicksFoldedAlt_C04586, 0xc8u, Timer_ConvertTicksFolded); }

// orig zettai 0x00224670, mugen-1 0x0023e0c8, mugen-2 0x00226120, eigou-1 0x0024adc8, eigou-2 0x0023f138; cluster C04587
// Uses the +0xc8 timer word, obtains the selector through C04570, then tail-calls C04561.
float Timer_StateTicksScaledAlt_C04587() { return timerState(kAddr_Timer_StateTicksScaledAlt_C04587, 0xc8u, Timer_ConvertTicksScaled); }

// orig zettai 0x002246d0, mugen-1 0x0023e128, mugen-2 0x00226180, eigou-1 0x0024ae28, eigou-2 0x0023f198; cluster C04588
// Uses the +0xc8 timer word, obtains the selector through C04570, then tail-calls C04562.
float Timer_StateTicksAlt_C04588() { return timerState(kAddr_Timer_StateTicksAlt_C04588, 0xc8u, Timer_ConvertTicks); }

GA2_END_DISC_NS
