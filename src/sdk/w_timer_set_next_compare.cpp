#include "ga2gen.h"

#include "ga2/data_addr_wave_t27.h"
#include "ga2/ee.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::load;
    using ::ga2::store;

    constexpr uint32_t kTimerCount = 0x10001000u;
    constexpr uint32_t kTimerMode = 0x10001010u;
    constexpr uint64_t kModeMask = 0xfffffffffffff7ffull;
    constexpr uint64_t kCompareSpan = 0x7333u;

    uint64_t reg(const R5900Context &ctx, unsigned i)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
    }

    uint32_t word(const R5900Context &ctx, unsigned i)
    {
        return static_cast<uint32_t>(reg(ctx, i));
    }

    void set(R5900Context &ctx, unsigned i, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[i], value);
    }

    void setWord(R5900Context &ctx, unsigned i, uint32_t value)
    {
        set(ctx, i, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    template<void (*timer)(uint64_t)>
    void callTimer(R5900Context &ctx, uint32_t target, uint32_t jal)
    {
        set(ctx, 31, jal + 8u);
        ctx.branch_pc = jal;
        ctx.pc = target;
        ctx.in_delay_slot = false;
        ::ga2::abi::spin(8u);
        timer(reg(*::ga2::g_env.ctx, 4));
    }

    void restoreFrame(R5900Context &ctx, uint32_t branch)
    {
        const uint32_t frame = word(ctx, 29);
        set(ctx, 31, load<uint64_t>(frame + 0x30u));
        set(ctx, 18, load<uint64_t>(frame + 0x20u));
        set(ctx, 17, load<uint64_t>(frame + 0x10u));
        set(ctx, 16, load<uint64_t>(frame));
        setWord(ctx, 29, frame + 0x40u);
        ctx.branch_pc = branch;
        ctx.in_delay_slot = false;
    }

    // Subsequent list nodes use a1 for the subtractend. The first uses a0
    // and leaves a1 alone, which is observable when the list has one node.
    uint64_t readFollowingDeadline(R5900Context &ctx)
    {
        const uint32_t node = word(ctx, 6);
        set(ctx, 2, load<uint64_t>(node + 0x20u));
        set(ctx, 4, load<uint64_t>(node + 0x10u));
        set(ctx, 5, load<uint64_t>(node + 0x18u));
        const uint64_t deadline = reg(ctx, 2) + reg(ctx, 4) - reg(ctx, 5);
        set(ctx, 2, deadline);
        return deadline;
    }
}

// orig zettai 0x00279988, mugen-1 0x00295588, mugen-2 0x0027b448, eigou-1 0x002a2308, eigou-2 0x00296608; cluster C05997
// libkernel SetNextComp walks the pending timer list and programs Timer 2's mode and compare registers.
void SetNextComp(uint64_t now)
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_SetNextComp;
    constexpr uint32_t state = kData_Data_D01288_t27;
    const uint32_t frame = word(*ctx, 29) - 0x40u;
    setWord(*ctx, 29, frame);
    store<uint64_t>(frame + 0x30u, reg(*ctx, 31));
    setWord(*ctx, 2, state);
    store<uint64_t>(frame + 0x20u, reg(*ctx, 18));
    set(*ctx, 7, now);
    store<uint64_t>(frame + 0x10u, reg(*ctx, 17));
    store<uint64_t>(frame, reg(*ctx, 16));
    const int32_t status = load<int32_t>(state + 0x1cu);
    setWord(*ctx, 3, static_cast<uint32_t>(status));
    ctx->branch_pc = entry + 0x24u;
    setWord(*ctx, 6, load<uint32_t>(state + 0x18u));
    if (status >= 0)
    {
        restoreFrame(*ctx, entry + 0x188u);
        ctx->pc = word(*ctx, 31);
        return;
    }

    setWord(*ctx, 2, kTimerMode);
    ctx->pc = entry + 0x34u;
    setWord(*ctx, 18, load<uint32_t>(kTimerMode));
    if (reg(*ctx, 6) == 0u)
    {
        set(*ctx, 4, 0u);
        callTimer<&Sce_SetTimer2Compare_C05992>(*ctx, kAddr_Sce_SetTimer2Compare_C05992, entry + 0x40u);
        ctx = ::ga2::g_env.ctx;
        const uint64_t mode = reg(*ctx, 18) & kModeMask;
        restoreFrame(*ctx, entry + 0x64u);
        Sce_SetTimer2Mode_C05991(mode);
        return;
    }

    ctx->branch_pc = entry + 0x38u;
    const uint32_t first = word(*ctx, 6);
    set(*ctx, 2, load<uint64_t>(first + 0x20u));
    set(*ctx, 3, load<uint64_t>(first + 0x10u));
    set(*ctx, 4, load<uint64_t>(first + 0x18u));
    set(*ctx, 2, reg(*ctx, 2) + reg(*ctx, 3));
    setWord(*ctx, 6, load<uint32_t>(first));
    ctx->branch_pc = entry + 0x7cu;
    set(*ctx, 16, reg(*ctx, 2) - reg(*ctx, 4));

    bool useEarlyDifference = false;
    if (reg(*ctx, 6) != 0u)
    {
        const uint64_t threshold = reg(*ctx, 16) + kCompareSpan;
        const uint64_t second = readFollowingDeadline(*ctx);
        set(*ctx, 3, second < threshold);
        ctx->branch_pc = entry + 0xa0u;
        set(*ctx, 17, reg(*ctx, 18) & 3u);
        if (second < threshold)
        {
            set(*ctx, 16, second);
            for (;;)
            {
                setWord(*ctx, 6, load<uint32_t>(word(*ctx, 6)));
                ctx->branch_pc = entry + 0xb4u;
                const uint64_t nextThreshold = reg(*ctx, 16) + kCompareSpan;
                set(*ctx, 3, nextThreshold);
                if (reg(*ctx, 6) == 0u)
                    break;
                const uint64_t next = readFollowingDeadline(*ctx);
                set(*ctx, 3, next < nextThreshold);
                if (next >= nextThreshold)
                {
                    ctx->branch_pc = entry + 0xd4u;
                    useEarlyDifference = true;
                    break;
                }

                set(*ctx, 16, next);
                ctx->pc = entry + 0xb0u;
                ctx->branch_pc = entry + 0xdcu;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
            }
        }
    }

    if (!useEarlyDifference)
        set(*ctx, 17, reg(*ctx, 18) & 3u);
    const int64_t difference = std::bit_cast<int64_t>(reg(*ctx, 16) - reg(*ctx, 7));
    const bool near = difference < static_cast<int64_t>(kCompareSpan);
    ctx->branch_pc = entry + 0xf0u;
    setWord(*ctx, 2, 0x10000000u);
    if (near)
    {
        const uint32_t shift = (word(*ctx, 17) << 2u) & 63u;
        setWord(*ctx, 5, word(*ctx, 17) << 2u);
        setWord(*ctx, 2, kTimerCount);
        ctx->pc = entry + 0x108u;
        const uint32_t count = load<uint32_t>(kTimerCount);
        setWord(*ctx, 3, count);
        setWord(*ctx, 4, count + static_cast<uint32_t>(kCompareSpan >> shift));
        callTimer<&Sce_SetTimer2Compare_C05992>(*ctx, kAddr_Sce_SetTimer2Compare_C05992, entry + 0x114u);
        ctx = ::ga2::g_env.ctx;
        const uint64_t mode = reg(*ctx, 18) & kModeMask;
        restoreFrame(*ctx, entry + 0x138u);
        Sce_SetTimer2Mode_C05991(mode);
        return;
    }

    set(*ctx, 4, reg(*ctx, 18) & kModeMask);
    callTimer<&Sce_SetTimer2Mode_C05991>(*ctx, kAddr_Sce_SetTimer2Mode_C05991, entry + 0x148u);
    ctx = ::ga2::g_env.ctx;
    const uint32_t shift = (word(*ctx, 17) << 2u) & 63u;
    const uint32_t compare = static_cast<uint32_t>(reg(*ctx, 16) >> shift);
    restoreFrame(*ctx, entry + 0x170u);
    Sce_SetTimer2Compare_C05992(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(compare))));
}

GA2_END_DISC_NS
