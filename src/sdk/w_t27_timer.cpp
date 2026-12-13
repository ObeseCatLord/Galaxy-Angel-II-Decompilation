// Timer 2 system-time query (SDK symbol database match iGetTimerSystemTime).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kTimer2Count = 0x10001000u;
    constexpr uint32_t kTimer2Mode = 0x10001010u;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCounterLui = 0x2du;
    constexpr int32_t kCounterOffset = 0x3570;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCounterLui = 0x2fu;
    constexpr int32_t kCounterOffset = -0x490;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCounterLui = 0x2du;
    constexpr int32_t kCounterOffset = 0x5070;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCounterLui = 0x30u;
    constexpr int32_t kCounterOffset = -0x2390;
#else
    constexpr uint32_t kCounterLui = 0x2fu;
    constexpr int32_t kCounterOffset = 0x0c30;
#endif
    constexpr uint32_t kCounterAddress = (kCounterLui << 16) + static_cast<uint32_t>(kCounterOffset);
    static_assert(kCounterAddress == kData_Data_D01288_t27);

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    // The two entries use the same timer reads and arithmetic. The interrupt-bracketed entry
    // uses s0 as its time accumulator so v0 retains DIntr's result until after the read.
    uint64_t readTimerSystemTime(R5900Context *ctx, uint32_t entryPc, unsigned resultReg)
    {
        ctx->pc = entryPc;
        // LUI/ORI v1 and LUI a0 are caller-visible even though the returned value is the only declared result.
        ::ga2::abi::setScalarReg(ctx->r[3], sign32(0x10000000u));
        ::ga2::abi::setScalarReg(ctx->r[4], sign32(kCounterLui << 16));
        ::ga2::abi::setScalarReg(ctx->r[3], sign32(0x10001000u));

        ctx->pc = entryPc + 0x0cu;
        uint64_t count = ::ga2::load<uint32_t>(kTimer2Count);
        ::ga2::abi::setScalarReg(ctx->r[resultReg], count);
        ctx->pc = entryPc + 0x10u;
        int32_t mode = ::ga2::load<int32_t>(kTimer2Mode);
        ::ga2::abi::setScalarReg(ctx->r[8], sign32(static_cast<uint32_t>(mode)));
        ctx->pc = entryPc + 0x14u;
        const uint64_t baseCounter = ::ga2::load<uint64_t>(kCounterAddress);
        ::ga2::abi::setScalarReg(ctx->r[10], baseCounter);

        const uint32_t overflow = (static_cast<uint32_t>(mode) & 0x800u) != 0u ? 1u : 0u;
        ::ga2::abi::setScalarReg(ctx->r[9], overflow != 0u ? 0x800u : 0u);
        ctx->pc = entryPc + 0x1cu;
        ctx->branch_pc = entryPc + 0x1cu;
        ctx->in_delay_slot = true;
        ctx->pc = entryPc + 0x20u;
        // The addiu in the beqz delay slot writes 2 on both paths.
        ::ga2::abi::setScalarReg(ctx->r[9], 2u);
        ctx->in_delay_slot = false;

        if (overflow != 0u)
        {
            ctx->pc = entryPc + 0x24u;
            count = ::ga2::load<uint32_t>(kTimer2Count);
            ::ga2::abi::setScalarReg(ctx->r[resultReg], count);
            ctx->pc = entryPc + 0x28u;
            ::ga2::abi::setScalarReg(ctx->r[10], baseCounter + 1u);
            ctx->pc = entryPc + 0x2cu;
        }
        else
        {
            ctx->pc = entryPc + 0x2cu; // beqz target skips the second count load and the counter increment
        }

        const uint64_t counter = baseCounter + overflow;
        const uint32_t clockMode = static_cast<uint32_t>(mode) & 3u;
        ::ga2::abi::setScalarReg(ctx->r[8], clockMode);
        ctx->pc = entryPc + 0x30u;
        const uint64_t shiftedCounter = counter << 16;
        ::ga2::abi::setScalarReg(ctx->r[10], shiftedCounter);
        ctx->pc = entryPc + 0x34u;
        uint64_t shiftSelector = clockMode == 0u ? 0u : 2u; // movz t1, zero, t0
        ::ga2::abi::setScalarReg(ctx->r[9], shiftSelector);

        ctx->pc = entryPc + 0x38u;
        const uint64_t packed = count | shiftedCounter;
        ::ga2::abi::setScalarReg(ctx->r[resultReg], packed);
        ctx->pc = entryPc + 0x3cu;
        shiftSelector <<= clockMode;
        ::ga2::abi::setScalarReg(ctx->r[9], shiftSelector);
        ctx->pc = entryPc + 0x40u;
        const uint64_t result = packed << shiftSelector;
        ::ga2::abi::setScalarReg(ctx->r[resultReg], result);
        return result;
    }
}

// orig zettai 0x00279e80, mugen-1 0x00295a80, mugen-2 0x0027b940, eigou-1 0x002a2800, eigou-2 0x00296b00; cluster C06001
// Reads timer 2, adds its overflow counter when OVFF is set, and shifts the packed 64-bit system time by the clock mode.
uint64_t iGetTimerSystemTime()
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint64_t result = readTimerSystemTime(ctx, kAddr_iGetTimerSystemTime, 2u);
    ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31])); // The JR delay slot is a NOP.
    return result;
}

// orig zettai 0x00279ed0, mugen-1 0x00295ad0, mugen-2 0x0027b990, eigou-1 0x002a2850, eigou-2 0x00296b50; cluster C06002
// GetTimerSystemTime (SDK symbol): reads the timer while interrupts are disabled and restores their previous state.
uint64_t GetTimerSystemTime()
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_GetTimerSystemTime;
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

    const uint32_t frame = static_cast<uint32_t>(low(29)) - 0x20u;
    put(29, sign32(frame));
    ::ga2::store<uint64_t>(frame, low(16));
    ::ga2::store<uint64_t>(frame + 0x10u, low(31));
    // Both JAL delay slots are NOPs and leave the preceding branch_pc readable at dispatch.
    jal(0x0cu, kAddr_DIntr);
    (void)DIntr();

    (void)readTimerSystemTime(ctx, entry + 0x14u, 16u);
    const bool interruptsWereEnabled = low(2) != 0u;
    put(2, low(16)); // BEQZ delay slot, whether or not EIntr is needed.
    if (interruptsWereEnabled)
    {
        ctx->branch_pc = entry + 0x58u;
        jal(0x60u, kAddr_EIntr);
        (void)EIntr();
    }
    const uint64_t result = low(16);
    put(2, result);

    const uint32_t liveFrame = static_cast<uint32_t>(low(29));
    const uint64_t savedRa = ::ga2::load<uint64_t>(liveFrame + 0x10u);
    put(31, savedRa);
    put(16, ::ga2::load<uint64_t>(liveFrame));
    put(29, sign32(liveFrame + 0x20u));
    ctx->pc = static_cast<uint32_t>(savedRa);
    ctx->branch_pc = entry + 0x74u;
    ctx->in_delay_slot = false;
    return result;
}

GA2_END_DISC_NS
