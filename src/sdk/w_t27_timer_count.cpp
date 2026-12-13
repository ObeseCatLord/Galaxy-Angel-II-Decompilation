#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x0027a528, mugen-1 0x00296128, mugen-2 0x0027bfe8, eigou-1 0x002a2ea8, eigou-2 0x002971a8; cluster C06016
// iGetTimerCount (SDK symbol): validates the timer handle, then returns its stored count plus elapsed running time.
int64_t iGetTimerCount(int64_t handle)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_iGetTimerCount;
    const auto low = [&ctx](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto set = [&ctx](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto signedWord = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };

    uint32_t frame = static_cast<uint32_t>(low(29)) - 0x30u;
    set(29, signedWord(frame));
    ::ga2::store<uint64_t>(frame + 0x10u, low(17));
    ::ga2::store<uint64_t>(frame + 0x20u, low(31));
    const uint32_t slot = (static_cast<uint32_t>(handle) >> 10) << 6;
    set(17, signedWord(slot));
    ::ga2::store<uint64_t>(frame, low(16)); // BLTZ delay slot, including a rejected negative handle.

    uint64_t result = ~uint64_t{0};
    if (handle >= 0)
    {
        const int32_t generation = ::ga2::load<int32_t>(slot + 8u);
        set(3, static_cast<uint64_t>(static_cast<int64_t>(generation)));
        if (static_cast<int32_t>(static_cast<uint32_t>(handle) & 0x3ffu) == generation)
        {
            // BEQL loads the flags only after handle validation. BEQZ loads the stored count on either path.
            const uint32_t flags = ::ga2::load<uint32_t>(slot + 0xcu);
            set(2, flags & 1u);
            set(16, ::ga2::load<uint64_t>(slot + 0x18u));
            ctx->branch_pc = entry + 0x38u;
            ctx->in_delay_slot = false;
            if ((flags & 1u) != 0u)
            {
                // The timer JAL has a NOP delay slot. The preceding BEQZ owns branch_pc.
                set(31, entry + 0x48u);
                ctx->pc = kAddr_iGetTimerSystemTime;
                ::ga2::abi::spin(8u);
                ctx = ::ga2::g_env.ctx;
                const uint64_t now = iGetTimerSystemTime();
                const uint32_t currentSlot = static_cast<uint32_t>(low(17));
                const uint64_t start = ::ga2::load<uint64_t>(currentSlot + 0x10u);
                set(3, start);
                set(16, low(16) + (now - start));
            }
            result = low(16);
        }
    }

    set(2, result);
    frame = static_cast<uint32_t>(low(29));
    const uint64_t savedRa = ::ga2::load<uint64_t>(frame + 0x20u);
    set(31, savedRa);
    set(17, ::ga2::load<uint64_t>(frame + 0x10u));
    set(16, ::ga2::load<uint64_t>(frame));
    set(29, signedWord(frame + 0x30u));
    ctx->branch_pc = entry + 0x64u;
    ctx->pc = static_cast<uint32_t>(savedRa);
    ctx->in_delay_slot = false;
    return static_cast<int64_t>(result);
}

GA2_END_DISC_NS
