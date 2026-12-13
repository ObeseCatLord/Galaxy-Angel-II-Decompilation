// Interrupt-protected timer count and base-time wrappers from the EE kernel SDK.
#include "ga2gen.h"

#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    template <typename GetTimerValue>
    uint64_t getTimerValueWithInterrupts(uint32_t entry, uint32_t valueTarget, uint64_t typedId,
                                         GetTimerValue getValue)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const auto low = [&ctx](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&ctx](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
        const bool guestEntry = ctx && ctx->pc == entry;
        const uint64_t id = guestEntry ? low(4) : typedId;
        const uint32_t originalSp = static_cast<uint32_t>(low(29));
        const uint32_t frame = originalSp - 0x30u;

        put(29, sign32(frame));
        ::ga2::store<uint64_t>(frame, low(16));
        ::ga2::store<uint64_t>(frame + 0x10u, low(17));
        ::ga2::store<uint64_t>(frame + 0x20u, low(31));
        put(16, id); // DIntr JAL delay slot copies a0 to s0.

        const auto jal = [&](uint32_t offset, uint32_t target, bool hasExecutedDelaySlot)
        {
            put(31, entry + offset + 8u);
            if (hasExecutedDelaySlot)
                ctx->branch_pc = entry + offset;
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
        };

        jal(0x10u, kAddr_DIntr, true);
        (void)DIntr();
        ctx = ::ga2::g_env.ctx;

        put(4, low(16));
        put(17, low(2)); // iGetTimerCount/iGetTimerBaseTime JAL delay slot.
        jal(0x1cu, valueTarget, true);
        // A checkpoint can resume this fiber with live argument registers changed; the stock JAL consumes resumed a0.
        const uint64_t resultFromCallee = getValue(low(4));
        ctx = ::ga2::g_env.ctx;
        put(2, resultFromCallee);

        put(16, low(2)); // BEQZ s1's delay slot captures the 64-bit callee result on either path.
        const bool restoreInterrupts = low(17) != 0u;
        ctx->branch_pc = entry + 0x24u;
        ctx->in_delay_slot = false;
        if (restoreInterrupts)
        {
            // The generated EIntr JAL has a NOP delay slot; branch_pc remains the BEQZ at entry + 0x24.
            jal(0x2cu, kAddr_EIntr, false);
            (void)EIntr();
            ctx = ::ga2::g_env.ctx;
        }
        put(2, low(16)); // The instruction after the conditional EIntr call restores the timer result.

        const uint32_t liveFrame = static_cast<uint32_t>(low(29));
        const uint64_t savedRa = ::ga2::load<uint64_t>(liveFrame + 0x20u);
        put(31, savedRa);
        put(17, ::ga2::load<uint64_t>(liveFrame + 0x10u));
        put(16, ::ga2::load<uint64_t>(liveFrame));
        put(29, sign32(liveFrame + 0x30u)); // JR delay slot: ADDIU sp,sp,+0x30.
        ctx->branch_pc = entry + 0x44u;
        ctx->pc = static_cast<uint32_t>(savedRa);
        ctx->in_delay_slot = false;
        return low(2);
    }
}

// orig zettai 0x0027a4d8, mugen-1 0x002960d8, mugen-2 0x0027bf98, eigou-1 0x002a2e58, eigou-2 0x00297158; cluster C06015
// SDK GetTimerBaseTime(s32): disables interrupts, reads the timer's start-minus-count value, and reenables only when needed.
uint64_t GetTimerBaseTime(int32_t id)
{
    return getTimerValueWithInterrupts(kAddr_GetTimerBaseTime, kAddr_Timer_GetStartMinusCount_C06014,
                                       static_cast<uint64_t>(static_cast<int64_t>(id)),
                                       [](uint64_t handle) -> uint64_t
                                       { return static_cast<uint64_t>(Timer_GetStartMinusCount_C06014(static_cast<int64_t>(handle))); });
}

// orig zettai 0x0027a598, mugen-1 0x00296198, mugen-2 0x0027c058, eigou-1 0x002a2f18, eigou-2 0x00297218; cluster C06017
// SDK GetTimerCount(s32): disables interrupts, reads the timer count, and reenables only when needed.
uint64_t GetTimerCount(int32_t id)
{
    return getTimerValueWithInterrupts(kAddr_GetTimerCount, kAddr_iGetTimerCount,
                                       static_cast<uint64_t>(static_cast<int64_t>(id)),
                                       [](uint64_t handle) -> uint64_t
                                       { return static_cast<uint64_t>(iGetTimerCount(static_cast<int64_t>(handle))); });
}
GA2_END_DISC_NS
