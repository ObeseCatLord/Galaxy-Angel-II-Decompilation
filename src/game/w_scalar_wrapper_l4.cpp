#include "ga2gen.h"

#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    uint64_t scalar(const R5900Context &ctx, unsigned reg)
    { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); }
    uint32_t lowWord(const R5900Context &ctx, unsigned reg)
    { return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[reg])); }
    void writeWord(R5900Context &ctx, unsigned reg, uint32_t value)
    { ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<int32_t>(value)); }
    void writeScalar(R5900Context &ctx, unsigned reg, uint64_t value)
    { ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<int64_t>(value)); }

    void delay(R5900Context &ctx, uint32_t branch)
    {
        ctx.branch_pc = branch;
        ctx.pc = branch + 4u;
        ctx.in_delay_slot = true;
    }

    void pushFrame(R5900Context &ctx, uint32_t entry)
    {
        const uint32_t frame = lowWord(ctx, 29u) - 0x10u;
        writeWord(ctx, 29u, frame);
        ctx.pc = entry + 4u;
        ::ga2::store<uint64_t>(frame, scalar(ctx, 31u));
    }

#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kModeOffset = 0x450u;
    constexpr uint32_t kGlobalRoot = 0x002d2b40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kModeOffset = 0x4f0u;
    constexpr uint32_t kGlobalRoot = 0x002e0bc0u;
#else
    constexpr uint32_t kModeOffset = 0x450u;
    constexpr uint32_t kGlobalRoot = 0x002d3bc0u;
#endif

    void callWordGetter(R5900Context &ctx, uint32_t entry)
    {
        constexpr uint32_t callee = kAddr_Game_GetWord_C02734;
        constexpr uint32_t continuationOffset = 0x34u;
        const uint32_t continuation = entry + continuationOffset;
        writeWord(ctx, 2u, kGlobalRoot & 0xffff0000u); // LUI v0
        ctx.pc = entry + 0x24u;
        writeWord(ctx, 3u, ::ga2::load<uint32_t>(kGlobalRoot)); // lw v1,global(root)
        ctx.pc = entry + 0x28u;
        writeWord(ctx, 5u, ::ga2::load<uint32_t>(lowWord(ctx, 3u) + 0xcu)); // lw a1,0xc(v1)
        writeWord(ctx, 31u, continuation); // JAL link
        delay(ctx, entry + 0x2cu);
        writeWord(ctx, 4u, ::ga2::load<uint32_t>(lowWord(ctx, 5u) + 0xcu)); // JAL delay-slot lw a0
        ctx.pc = callee;
        ctx.in_delay_slot = false;

        auto *const runtime = ::ga2::g_env.runtime;
        uint64_t epoch = 0u;
        if (runtime)
        {
            epoch = runtime->eeScheduler().fiberEpoch();
            ::ga2::abi::spin(8u); // stock direct-call dispatch edge
        }
        auto *entered = ::ga2::g_env.ctx;
        if (!entered) return;

        // C02734 is `jr ra` with its signed lw v0,0x184(a0) in the delay slot.
        delay(*entered, callee);
        const int32_t word = Game_GetWord_C02734(::ga2::gptr<void>{lowWord(*entered, 4u)});
        writeWord(*entered, 2u, static_cast<uint32_t>(word));
        entered->in_delay_slot = false;
        entered->pc = continuation;

        // A wake during the JAL dispatch takes the generated continuation's
        // additional virtual pass before this caller resumes its next block.
        if (runtime && runtime->eeScheduler().fiberEpoch() != epoch)
        {
            ::ga2::abi::spin(8u);
            entered = ::ga2::g_env.ctx;
            if (entered)
            {
                entered->pc = continuation;
                entered->in_delay_slot = false;
            }
        }
    }
}

// orig mugen-1 0x0016fe70, eigou-1 0x00173b40, eigou-2 0x00170990; cluster C01725
// Mode zero returns one; mode three returns one only when the nested signed word is zero.
uint32_t Game_ModeAllows_C01725(::ga2::gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_ModeAllows_C01725;
    auto &caller = *::ga2::g_env.ctx;
    pushFrame(caller, entry);
    caller.pc = entry + 8u;
    const uint32_t mode = ::ga2::load<uint32_t>(self.addr + kModeOffset);
    writeWord(caller, 3u, mode);
    if (mode == 3u)
        callWordGetter(caller, entry);

    auto *returned = ::ga2::g_env.ctx;
    if (!returned) return 0u;
    const uint32_t result = mode == 0u || (mode == 3u && scalar(*returned, 2u) == 0u);
    const uint32_t frame = lowWord(*returned, 29u);
    writeWord(*returned, 2u, result);
    returned->pc = entry + 0x40u;
    const uint64_t ra = ::ga2::load<uint64_t>(frame);
    writeScalar(*returned, 31u, ra);
    delay(*returned, entry + 0x44u);
    writeWord(*returned, 29u, frame + 0x10u); // JR delay-slot stack restore
    returned->in_delay_slot = false;
    returned->pc = static_cast<uint32_t>(ra);
    return result;
}
#endif

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    uint32_t pushFrameC03633(R5900Context &ctx, uint32_t entry)
    {
        const uint32_t frame = lowWord(ctx, 29u) - 0x10u;
        writeWord(ctx, 29u, frame);
        ctx.pc = entry + 4u;
        ::ga2::store<uint64_t>(frame, scalar(ctx, 31u));
        return frame;
    }
}

// orig eigou-1 0x002043f0; cluster C03633
// Tail-dispatches the signed positivity test through the pointer at +0x6a8.
uint32_t Game_HasPositiveNestedWord_C03633(::ga2::gptr<void> self)
{
    constexpr uint32_t entry = kAddr_Game_HasPositiveNestedWord_C03633;
    constexpr uint32_t callee = kAddr_Game_IsPositive1C0C_C03279;
    auto &ctx = *::ga2::g_env.ctx;
    const uint32_t frame = pushFrameC03633(ctx, entry);
    ctx.pc = entry + 8u;
    const uint32_t nested = ::ga2::load<uint32_t>(lowWord(ctx, 4u) + 0x6a8u);
    writeWord(ctx, 4u, nested);
    ctx.pc = entry + 0xcu;
    const uint64_t ra = ::ga2::load<uint64_t>(frame);
    writeScalar(ctx, 31u, ra);
    delay(ctx, entry + 0x10u);
    writeWord(ctx, 29u, frame + 0x10u); // tail-jump delay slot restores the caller stack
    ctx.in_delay_slot = false;

    // Mark the direct leaf entry so its native branch helper records the leaf JR,
    // then return through the original RA as the generated tail call does.
    ctx.pc = callee;
    const uint32_t result = Game_IsPositive1C0C_C03279(::ga2::gptr<void>{nested});
    auto *returned = ::ga2::g_env.ctx;
    if (!returned) return result;
    writeWord(*returned, 2u, result);
    returned->pc = static_cast<uint32_t>(ra);
    returned->in_delay_slot = false;
    return result;
}
#endif

GA2_END_DISC_NS
