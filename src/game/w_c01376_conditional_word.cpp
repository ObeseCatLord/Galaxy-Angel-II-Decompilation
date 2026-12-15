#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    void setReg(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], value);
    }

    uint64_t signedWord(int32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(value));
    }
}

// orig zettai 0x00153c68, mugen-1 0x00157be8, mugen-2 0x00154560, eigou-1 0x00159b98, eigou-2 0x00158a58; cluster C01376
// When the guard word is zero, mode 0 copies the other object's getter
// result and mode 1 copies this object's nearby word to the destination.
void Game_UpdateConditionalWord_C01376(::ga2::gptr<void> self, ::ga2::gptr<void> other, int64_t mode)
{
    using ::ga2::at;
    using ::ga2::gptr;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t guardOffset = 0xe2cu;
    constexpr uint32_t destOffset = 0xe6cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t guardOffset = 0x1098u;
    constexpr uint32_t destOffset = 0x10dcu;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t guardOffset = 0xe30u;
    constexpr uint32_t destOffset = 0xe70u;
#else
    constexpr uint32_t guardOffset = 0xcf0u;
    constexpr uint32_t destOffset = 0xd30u;
#endif
    constexpr uint32_t localOffset = destOffset - 8u;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Game_UpdateConditionalWord_C01376;
    if (ctx->pc != entry)
    {
        setReg(*ctx, 4, signedWord(static_cast<int32_t>(self.addr)));
        setReg(*ctx, 5, signedWord(static_cast<int32_t>(other.addr)));
        setReg(*ctx, 6, static_cast<uint64_t>(mode));
    }

    const uint32_t frame = static_cast<uint32_t>(reg(*ctx, 29)) - 0x10u;
    setReg(*ctx, 29, signedWord(static_cast<int32_t>(frame)));
    at<uint64_t>(frame) = reg(*ctx, 16);
    setReg(*ctx, 16, reg(*ctx, 4));
    at<uint64_t>(frame + 8u) = reg(*ctx, 31);

    const int32_t guard = at<int32_t>(static_cast<uint32_t>(reg(*ctx, 16)) + guardOffset);
    setReg(*ctx, 2, signedWord(guard));
    setReg(*ctx, 4, reg(*ctx, 5)); // delay slot before the guard's early return
    if (guard == 0)
    {
        const int64_t liveMode = static_cast<int64_t>(reg(*ctx, 6));
        setReg(*ctx, 2, liveMode < 2 ? 1u : 0u);
        if (liveMode == 1)
        {
            const uint32_t base = static_cast<uint32_t>(reg(*ctx, 16));
            const int32_t word = at<int32_t>(base + localOffset);
            setReg(*ctx, 2, signedWord(word));
            at<int32_t>(base + destOffset) = word;
        }
        else if (liveMode == 0)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t getter = kAddr_Game_GetWord_C01540;
#else
            constexpr uint32_t getter = kAddr_Game_GetWord1F0;
#endif
            const uint32_t continuation = entry + 0x40u;
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            const bool inFiber = scheduler.fiberBoundaries(ctx);
            const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
            setReg(*ctx, 31, continuation);
            ctx->branch_pc = entry + 0x38u; // JAL to the disc-specific word getter
            ctx->in_delay_slot = false;
            ctx->pc = getter;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
            const gptr<void> argument(static_cast<uint32_t>(reg(*ctx, 4)));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const int32_t word = Game_GetWord_C01540(argument);
#else
            const int32_t word = static_cast<int32_t>(Game_GetWord1F0(argument));
#endif
            setReg(*ctx, 2, signedWord(word));
            ctx->pc = continuation;
            ctx->branch_pc = getter; // the getter's JR has the word load in its delay slot
            if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
            {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            ctx = ::ga2::g_env.ctx;
            at<uint32_t>(static_cast<uint32_t>(reg(*ctx, 16)) + destOffset) =
                static_cast<uint32_t>(reg(*ctx, 2));
        }
    }

    const uint32_t liveFrame = static_cast<uint32_t>(reg(*ctx, 29));
    setReg(*ctx, 16, at<uint64_t>(liveFrame));
    setReg(*ctx, 31, at<uint64_t>(liveFrame + 8u));
    setReg(*ctx, 29, signedWord(static_cast<int32_t>(liveFrame + 0x10u)));
    ctx->pc = static_cast<uint32_t>(reg(*ctx, 31));
    ctx->branch_pc = entry + 0x58u;
    ctx->in_delay_slot = false;
}
GA2_END_DISC_NS
