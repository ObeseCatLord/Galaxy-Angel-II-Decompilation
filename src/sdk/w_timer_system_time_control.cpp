#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kTimerMode = 0x10001010u;
    constexpr uint32_t kCountEnable = 0x80u;

    uint64_t reg(const R5900Context &ctx, unsigned i)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
    }

    void set(R5900Context &ctx, unsigned i, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[i], value);
    }

    void setWord(R5900Context &ctx, unsigned i, uint32_t value)
    {
        set(ctx, i, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    R5900Context &dispatch(R5900Context &ctx, uint32_t site, uint32_t target)
    {
        set(ctx, 31, site + 8u);
        ctx.pc = target;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        return *::ga2::g_env.ctx;
    }

    R5900Context &readMode(uint32_t entry)
    {
        auto &ctx = *::ga2::g_env.ctx;
        const uint32_t frame = static_cast<uint32_t>(reg(ctx, 29)) - 0x20u;
        setWord(ctx, 29, frame);
        store<uint64_t>(frame, reg(ctx, 16));
        store<uint64_t>(frame + 0x10u, reg(ctx, 31));

        auto &disabled = dispatch(ctx, entry + 0x0cu, kAddr_DIntr);
        DIntr();
        set(disabled, 16, reg(disabled, 2));

        disabled.pc = entry + 0x20u;
        const uint32_t mode = load<uint32_t>(kTimerMode);
        setWord(disabled, 2, mode);
        set(disabled, 3, mode & kCountEnable);
        return disabled;
    }

    int32_t finishMode(R5900Context &ctx, uint32_t guard, uint32_t jr, int32_t result)
    {
        auto *active = &ctx;
        ctx.branch_pc = guard;
        set(ctx, 2, static_cast<uint64_t>(result)); // BEQZ delay slot.
        if (reg(ctx, 16) != 0u)
        {
            active = &dispatch(ctx, guard + 8u, kAddr_EIntr);
            EIntr();
            set(*active, 2, static_cast<uint64_t>(result));
        }

        const uint32_t frame = static_cast<uint32_t>(reg(*active, 29));
        const uint64_t ra = load<uint64_t>(frame + 0x10u);
        set(*active, 31, ra);
        set(*active, 16, load<uint64_t>(frame));
        setWord(*active, 29, frame + 0x20u);
        active->branch_pc = jr;
        active->pc = static_cast<uint32_t>(ra);
        active->in_delay_slot = false;
        return result;
    }
}

// orig zettai 0x00279878, mugen-1 0x00295478, mugen-2 0x0027b338, eigou-1 0x002a21f8, eigou-2 0x002964f8; cluster C05995
// libkernel StartTimerSystemTime enables Timer 2 and updates the pending compare value.
int32_t StartTimerSystemTime()
{
    const uint32_t entry = kAddr_StartTimerSystemTime;
    auto &ctx = readMode(entry);
    if (reg(ctx, 3) != 0u)
        return finishMode(ctx, entry + 0x30u, entry + 0x88u, 1);

    // Clear W1C bits in the MODE argument before setting CUE in the JAL delay slot.
    set(ctx, 4, (reg(ctx, 2) & 0xfffffffffffff3ffull) | kCountEnable);
    ctx.branch_pc = entry + 0x54u;
    auto &mode = dispatch(ctx, entry + 0x54u, kAddr_Sce_SetTimer2Mode_C05991);
    Sce_SetTimer2Mode_C05991(reg(mode, 4));

    auto &clock = dispatch(mode, entry + 0x5cu, kAddr_iGetTimerSystemTime);
    iGetTimerSystemTime();
    set(clock, 4, reg(clock, 2)); // SetNextComp JAL delay slot.
    clock.branch_pc = entry + 0x64u;
    auto &compare = dispatch(clock, entry + 0x64u, kAddr_SetNextComp);
    SetNextComp(reg(compare, 4));
    return finishMode(compare, entry + 0x6cu, entry + 0x88u, 0);
}

// orig zettai 0x00279908, mugen-1 0x00295508, mugen-2 0x0027b3c8, eigou-1 0x002a2288, eigou-2 0x00296588; cluster C05996
// libkernel StopTimerSystemTime clears Timer 2's CUE while preserving the caller's EIE state.
int32_t StopTimerSystemTime()
{
    const uint32_t entry = kAddr_StopTimerSystemTime;
    auto &ctx = readMode(entry);
    if (reg(ctx, 3) == 0u)
        return finishMode(ctx, entry + 0x30u, entry + 0x74u, 0);

    set(ctx, 4, reg(ctx, 2) & 0xfffffffffffff37full);
    ctx.branch_pc = entry + 0x50u;
    auto &mode = dispatch(ctx, entry + 0x50u, kAddr_Sce_SetTimer2Mode_C05991);
    Sce_SetTimer2Mode_C05991(reg(mode, 4));
    return finishMode(mode, entry + 0x58u, entry + 0x74u, 1);
}

GA2_END_DISC_NS
