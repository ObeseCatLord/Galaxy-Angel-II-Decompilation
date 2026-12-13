#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kTimerState = kData_Data_D01288_t27;
    constexpr uint32_t kTimerStateLui = (kTimerState + 0x8000u) & 0xffff0000u;

    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig zettai 0x0027a3c0, mugen-1 0x00295fc0, mugen-2 0x0027be80, eigou-1 0x002a2d40, eigou-2 0x00297040; cluster C06013
// SetTimerCount (SDK symbol): changes the saved count and returns the old count including the running timer span.
int64_t SetTimerCount(int64_t handle, uint64_t count)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_SetTimerCount;
    const auto low = [&ctx](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&ctx](unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx->r[reg], value); };
    const auto jal = [&](uint32_t offset, uint32_t target)
    {
        put(31, entry + offset + 8u);
        ctx->pc = target;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    };

    const uint32_t frame = static_cast<uint32_t>(low(29)) - 0x50u;
    put(29, word(frame));
    ::ga2::store<uint64_t>(frame + 0x10u, low(17));
    put(17, static_cast<uint64_t>(handle));
    ::ga2::store<uint64_t>(frame + 0x20u, low(18));
    ::ga2::store<uint64_t>(frame, low(16));
    const uint32_t slotIndex = static_cast<uint32_t>(handle) >> 10;
    put(2, slotIndex);
    ::ga2::store<uint64_t>(frame + 0x30u, low(19));
    put(18, count);
    ::ga2::store<uint64_t>(frame + 0x40u, low(31));
    put(16, word(slotIndex << 6)); // DIntr JAL delay slot.
    ctx->branch_pc = entry + 0x24u;
    jal(0x24u, kAddr_DIntr);
    put(19, static_cast<uint64_t>(DIntr())); // BLTZ delay slot.

    bool valid = false;
    if (static_cast<int64_t>(low(17)) >= 0)
    {
        const uint32_t slot = static_cast<uint32_t>(low(16));
        const uint64_t generation = word(::ga2::load<uint32_t>(slot + 8u));
        put(3, generation);
        const uint64_t requested = low(17) & 0x3ffu;
        put(2, kTimerStateLui); // BNE delay slot, on a mismatch as well.
        if (requested == generation)
        {
            put(2, kTimerState);
            const uint64_t activeHandle = word(::ga2::load<uint32_t>(kTimerState + 0x1cu));
            put(3, activeHandle);
            valid = activeHandle != low(17);
            if (valid)
                put(2, ::ga2::load<uint32_t>(slot + 0xcu) & 1u); // BNE likely load then ANDI.
        }
    }

    uint64_t result = ~uint64_t{0};
    if (valid)
    {
        const bool running = low(2) != 0u;
        put(17, ::ga2::load<uint64_t>(static_cast<uint32_t>(low(16)) + 0x18u)); // BEQZ delay slot.
        if (running)
        {
            ctx->branch_pc = entry + 0x70u; // The JAL has a NOP delay slot.
            jal(0x78u, kAddr_iGetTimerSystemTime);
            const uint64_t now = iGetTimerSystemTime();
            const uint32_t slot = static_cast<uint32_t>(low(16));
            const uint64_t start = ::ga2::load<uint64_t>(slot + 0x10u);
            ::ga2::store<uint64_t>(slot + 0x18u, low(18));
            const uint64_t elapsed = now - start;
            put(3, elapsed);
            ::ga2::store<uint64_t>(slot + 0x10u, now);
            put(17, low(17) + elapsed);
        }
        else
        {
            ::ga2::store<uint64_t>(static_cast<uint32_t>(low(16)) + 0x18u, low(18));
        }

        put(2, low(17)); // BEQZ delay slot.
        if (low(19) != 0u)
        {
            ctx->branch_pc = entry + 0x9cu;
            jal(0xa4u, kAddr_EIntr);
            (void)EIntr();
        }
        result = low(17);
    }
    else
    {
        put(2, result); // BEQZ delay slot.
        if (low(19) != 0u)
        {
            ctx->branch_pc = entry + 0x54u;
            jal(0x5cu, kAddr_EIntr);
            (void)EIntr();
        }
    }

    put(2, result);
    const uint32_t liveFrame = static_cast<uint32_t>(low(29));
    const uint64_t ra = ::ga2::load<uint64_t>(liveFrame + 0x40u);
    put(31, ra);
    put(19, ::ga2::load<uint64_t>(liveFrame + 0x30u));
    put(18, ::ga2::load<uint64_t>(liveFrame + 0x20u));
    put(17, ::ga2::load<uint64_t>(liveFrame + 0x10u));
    put(16, ::ga2::load<uint64_t>(liveFrame));
    put(29, word(liveFrame + 0x50u));
    ctx->pc = static_cast<uint32_t>(ra);
    ctx->branch_pc = entry + 0xc4u;
    ctx->in_delay_slot = false;
    return static_cast<int64_t>(result);
}

GA2_END_DISC_NS
