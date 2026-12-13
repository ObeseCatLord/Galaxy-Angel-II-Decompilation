#include "ga2gen.h"

#include "ga2/field.h"
#include "ps2_syscalls.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    uint64_t reg(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t low(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[index]));
    }

    void set(R5900Context &ctx, unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], value);
    }

    void setWord(R5900Context &ctx, unsigned index, uint32_t value)
    {
        set(ctx, index, static_cast<int32_t>(value));
    }

    void beginJal(R5900Context &ctx, uint32_t entry, uint32_t offset)
    {
        set(ctx, 31, entry + offset + 8u);
        ctx.branch_pc = entry + offset;
        ctx.pc = entry + offset + 4u;
        ctx.in_delay_slot = true;
    }

    void dispatchJal(R5900Context *&ctx, uint32_t target)
    {
        ctx->in_delay_slot = false;
        ctx->pc = target;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
    }

    void waitSema(R5900Context *&ctx, uint32_t entry, uint32_t offset, uint64_t id)
    {
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
        beginJal(*ctx, entry, offset);
        set(*ctx, 4, id); // lw a0, 0x40(s0) in the JAL delay slot.
        dispatchJal(ctx, kAddr_WaitSema);
        (void)WaitSema(reg(*ctx, 4));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + offset + 8u;
        // After a park, the stock dispatcher enters the caller continuation
        // once more before executing its first instruction.
        if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void signalSema(R5900Context *&ctx, uint32_t entry, uint32_t offset, uint64_t id)
    {
        beginJal(*ctx, entry, offset);
        set(*ctx, 4, id);
        dispatchJal(ctx, kAddr_SignalSema);
        (void)SignalSema(reg(*ctx, 4));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + offset + 8u;
    }

    void writeIpuChcr(R5900Context *&ctx, uint32_t entry, uint32_t offset, uint32_t value)
    {
        beginJal(*ctx, entry, offset);
        setWord(*ctx, 4, value); // addiu a0,zero,value or the generated delay-slot ORI.
        const uint32_t dmaEntry = kAddr_Dma_WriteToIpuChcr;
        dispatchJal(ctx, dmaEntry);
        const uint32_t frame = low(*ctx, 29) - 0x10u;
        setWord(*ctx, 29, frame);
        ::ga2::store<uint64_t>(frame, reg(*ctx, 16));
        ::ga2::store<uint64_t>(frame + 8u, reg(*ctx, 31));
        beginJal(*ctx, dmaEntry, 0x0cu);
        set(*ctx, 16, reg(*ctx, 4));
        dispatchJal(ctx, kAddr_DIntr);
        (void)DIntr();

        // The generated DMA wrapper's tail jump preserves these argument registers.
        constexpr uint32_t kEnableRead = 0x1000f520u;
        constexpr uint32_t kEnableWrite = 0x1000f590u;
        constexpr uint32_t kChannelControl = 0x1000b400u;
        constexpr uint32_t kSuspend = 0x10000u;
        setWord(*ctx, 5, kEnableRead);
        setWord(*ctx, 6, kEnableWrite);
        setWord(*ctx, 7, kSuspend);
        setWord(*ctx, 4, kChannelControl);
        ctx->pc = dmaEntry + 0x3cu;
        ::ga2::store<uint32_t>(kEnableWrite, ::ga2::load<uint32_t>(kEnableRead) | kSuspend);
        ctx->pc = dmaEntry + 0x44u;
        ::ga2::store<uint32_t>(kChannelControl, low(*ctx, 16));
        set(*ctx, 31, ::ga2::load<uint64_t>(frame + 8u));
        set(*ctx, 16, ::ga2::load<uint64_t>(frame));
        ctx->pc = dmaEntry + 0x58u;
        ::ga2::store<uint32_t>(kEnableWrite, ::ga2::load<uint32_t>(kEnableRead) & ~kSuspend);
        ctx->branch_pc = dmaEntry + 0x5cu;
        setWord(*ctx, 29, frame + 0x10u);
        ctx->pc = kAddr_EIntr;
        (void)EIntr();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + offset + 8u;
    }

    void packTag(R5900Context *&ctx, uint32_t entry, uint32_t offset, uint32_t tag, uint32_t addr,
                 uint32_t id, uint32_t qwc, bool addressInDelay)
    {
        setWord(*ctx, 4, tag);
        setWord(*ctx, 6, id);
        setWord(*ctx, 7, qwc);
        if (!addressInDelay)
            setWord(*ctx, 5, addr);
        beginJal(*ctx, entry, offset);
        if (addressInDelay)
            setWord(*ctx, 5, addr);
        else
            setWord(*ctx, 7, qwc); // addiu a3,zero,0x40 in the loop JAL delay slot.
        dispatchJal(ctx, kAddr_Dma_PackTagAddrIdQwc);
        Dma_PackTagAddrIdQwc(gptr<uint64_t>(low(*ctx, 4)), low(*ctx, 5), low(*ctx, 6), low(*ctx, 7));
        ctx = ::ga2::g_env.ctx;
        set(*ctx, 6, static_cast<uint64_t>(id) << 28);
        set(*ctx, 7, qwc);
        set(*ctx, 5, (static_cast<uint64_t>(addr) << 32) | reg(*ctx, 6) | qwc);
        ctx->pc = entry + offset + 8u;
    }

    void divide(R5900Context &ctx, uint32_t entry, uint32_t offset, uint32_t dividend, uint32_t divisor,
                uint32_t breakDelayOffset, bool breakAfterDivide)
    {
        ctx.pc = entry + offset;
        const auto handleZeroDivisor = [&]
        {
            ctx.pc = entry + breakDelayOffset;
            ctx.branch_pc = entry + breakDelayOffset - 4u;
            ctx.in_delay_slot = true;
            ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, &ctx);
            ctx.in_delay_slot = false;
            ctx.pc = entry + offset;
        };
        if (divisor == 0u && breakDelayOffset != 0u && !breakAfterDivide)
            handleZeroDivisor();
        const int32_t signedDividend = static_cast<int32_t>(dividend);
        const int32_t signedDivisor = static_cast<int32_t>(divisor);
        if (signedDivisor != 0)
        {
            if (signedDivisor == -1 && signedDividend == INT32_MIN)
            {
                ctx.lo = static_cast<uint64_t>(static_cast<int64_t>(INT32_MIN));
                ctx.hi = 0;
            }
            else
            {
                ctx.lo = static_cast<uint64_t>(static_cast<int64_t>(signedDividend / signedDivisor));
                ctx.hi = static_cast<uint64_t>(static_cast<int64_t>(signedDividend % signedDivisor));
            }
        }
        else
        {
            ctx.lo = signedDividend < 0 ? 1u : UINT64_MAX;
            ctx.hi = static_cast<uint64_t>(static_cast<int64_t>(signedDividend));
        }
        if (divisor == 0u && breakDelayOffset != 0u && breakAfterDivide)
            handleZeroDivisor();
    }

    void restoreCalleeSaved(R5900Context &ctx, uint32_t entry, uint32_t frame, uint32_t returnOffset, uint32_t result)
    {
        setWord(ctx, 2, result);
        for (unsigned regIndex = 16u; regIndex <= 23u; ++regIndex)
        {
            const uint32_t slot = regIndex == 17u ? 8u : regIndex == 23u ? 0x38u : (regIndex - 16u) * 8u;
            set(ctx, regIndex, ::ga2::load<uint64_t>(frame + slot));
        }
        set(ctx, 31, ::ga2::load<uint64_t>(frame + 0x40u));
        ctx.branch_pc = entry + returnOffset;
        ctx.pc = entry + returnOffset + 4u;
        ctx.in_delay_slot = true;
        setWord(ctx, 29, frame + 0x50u);
        ctx.in_delay_slot = false;
        ctx.pc = low(ctx, 31);
    }
}

// orig zettai 0x002464d0, mugen-1 0x002600d0, mugen-2 0x00247f80, eigou-1 0x0026ce10, eigou-2 0x00261140; cluster C05084
// Waits on self+0x40, builds the IPU tag sequence for the outstanding ranges, then wakes the semaphore waiters.
int32_t C05084(gptr<void> self)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_C05084;
    if (ctx->pc != entry)
    {
        setWord(*ctx, 4, self.addr);
        ctx->pc = entry;
    }

    const uint32_t frame = low(*ctx, 29) - 0x50u;
    setWord(*ctx, 29, frame);
    ::ga2::store<uint64_t>(frame, reg(*ctx, 16));
    ::ga2::store<uint64_t>(frame + 8u, reg(*ctx, 17));
    ::ga2::store<uint64_t>(frame + 0x10u, reg(*ctx, 18));
    ::ga2::store<uint64_t>(frame + 0x18u, reg(*ctx, 19));
    ::ga2::store<uint64_t>(frame + 0x20u, reg(*ctx, 20));
    ::ga2::store<uint64_t>(frame + 0x28u, reg(*ctx, 21));
    ::ga2::store<uint64_t>(frame + 0x30u, reg(*ctx, 22));
    ::ga2::store<uint64_t>(frame + 0x38u, reg(*ctx, 23));
    ::ga2::store<uint64_t>(frame + 0x40u, reg(*ctx, 31));
    set(*ctx, 17, ctx->pc == entry ? reg(*ctx, 4) : self.addr);
    setWord(*ctx, 23, 0u);

    const uint32_t inputSelf = low(*ctx, 4);
    waitSema(ctx, entry, 0x30u,
             static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(::ga2::load<uint32_t>(inputSelf + 0x40u)))));
    const uint32_t object = low(*ctx, 17);
    setWord(*ctx, 3, ::ga2::load<uint32_t>(object + 0x44u));
    if (low(*ctx, 3) == 0u)
    {
        restoreCalleeSaved(*ctx, entry, low(*ctx, 29), 0x1e4u, 0u);
        return _mm_cvtsi128_si32(ctx->r[2]);
    }

    writeIpuChcr(ctx, entry, 0x44u, 5u);
    ctx->pc = entry + 0x5cu;
    setWord(*ctx, 21, ::ga2::load<uint32_t>(0x1000b400u));
    ctx->pc = entry + 0x60u;
    setWord(*ctx, 5, ::ga2::load<uint32_t>(0x1000b410u));
    beginJal(*ctx, entry, 0x64u);
    set(*ctx, 4, low(*ctx, 17));
    dispatchJal(ctx, kAddr_Common_OffsetInKiB);
    const uint32_t baseOffset = Common_OffsetInKiB(gptr<void>(low(*ctx, 4)), low(*ctx, 5));
    ctx = ::ga2::g_env.ctx;
    setWord(*ctx, 2, baseOffset);
    ctx->pc = entry + 0x6cu;

    const uint32_t relative = ::ga2::load<uint32_t>(low(*ctx, 17) + 0x0cu);
    const uint32_t count = ::ga2::load<uint32_t>(low(*ctx, 17) + 8u);
    setWord(*ctx, 3, relative);
    setWord(*ctx, 6, count);
    setWord(*ctx, 2, baseOffset - relative + count);
    divide(*ctx, entry, 0x84u, low(*ctx, 2), count, 0x80u, false);

    uint32_t value = ::ga2::load<uint32_t>(low(*ctx, 17) + 0x10u);
    setWord(*ctx, 2, value);
    const uint32_t rem0 = static_cast<uint32_t>(ctx->hi);
    setWord(*ctx, 4, rem0);
    setWord(*ctx, 3, low(*ctx, 3) + rem0);
    value -= rem0;
    setWord(*ctx, 2, value);
    divide(*ctx, entry, 0x98u, low(*ctx, 3), count, 0u, false);
    ::ga2::store<uint32_t>(low(*ctx, 17) + 0x10u, value);
    const uint32_t rem1 = static_cast<uint32_t>(ctx->hi);
    setWord(*ctx, 5, rem1);
    const uint32_t combined = rem1 + value;
    setWord(*ctx, 7, combined);
    ::ga2::store<uint32_t>(low(*ctx, 17) + 0x0cu, rem1);
    divide(*ctx, entry, 0xacu, combined, count, 0u, false);

    const uint32_t frameCount = ::ga2::load<uint32_t>(low(*ctx, 17) + 0x14u);
    const uint32_t ceilCandidate = frameCount + 0x3ffu;
    setWord(*ctx, 4, frameCount);
    setWord(*ctx, 3, static_cast<int32_t>(frameCount) < 0 ? 1u : 0u);
    setWord(*ctx, 5, ceilCandidate);
    uint32_t roundedInput = frameCount;
    if (low(*ctx, 3) != 0u)
        roundedInput = ceilCandidate;
    const int32_t blocks = static_cast<int32_t>(roundedInput) >> 10;
    setWord(*ctx, 19, static_cast<uint32_t>(blocks));
    const uint32_t lowPart = frameCount - (static_cast<uint32_t>(blocks) << 10);
    setWord(*ctx, 4, lowPart);
    const uint32_t initialRem = static_cast<uint32_t>(ctx->hi);
    setWord(*ctx, 16, initialRem);

    ctx->branch_pc = entry + 0xd4u;
    ctx->pc = entry + 0xd8u;
    ctx->in_delay_slot = true;
    ::ga2::store<uint32_t>(low(*ctx, 17) + 0x14u, lowPart);
    ctx->in_delay_slot = false;
    ctx->pc = entry + 0xdcu;

    if (static_cast<int32_t>(low(*ctx, 19)) > 0)
    {
        const uint32_t packValue = combined + count - 1u;
        setWord(*ctx, 2, packValue);
        setWord(*ctx, 7, 0x40u);
        divide(*ctx, entry, 0xf0u, packValue, count, 0xecu, false);
        setWord(*ctx, 6, 3u);
        const uint32_t tagBase = ::ga2::load<uint32_t>(low(*ctx, 17) + 4u);
        setWord(*ctx, 8, tagBase);
        const uint32_t addrBase = ::ga2::load<uint32_t>(low(*ctx, 17));
        const uint32_t rem2 = static_cast<uint32_t>(ctx->hi);
        const uint32_t tag = tagBase + (rem2 << 4);
        const uint32_t addr = addrBase + (rem2 << 10);
        setWord(*ctx, 4, tag);
        setWord(*ctx, 5, addr);
        setWord(*ctx, 23, 1u);
        packTag(ctx, entry, 0x114u, tag, addr, 3u, 0x40u, true);

        setWord(*ctx, 18, 0u); // The blez delay slot sets the first loop index.
        setWord(*ctx, 20, low(*ctx, 19) - 1u);
        setWord(*ctx, 22, 3u);
        for (;;)
        {
            const uint32_t index = low(*ctx, 18);
            const uint32_t remainder = low(*ctx, 16);
            const uint32_t tagWord = ::ga2::load<uint32_t>(low(*ctx, 17) + 4u);
            const uint32_t addrWord = ::ga2::load<uint32_t>(low(*ctx, 17));
            const uint32_t tag = tagWord + (remainder << 4);
            const uint32_t addr = addrWord + (remainder << 10);
            const uint32_t id = (index ^ low(*ctx, 20)) != 0u ? low(*ctx, 22) : 0u;
            packTag(ctx, entry, 0x154u, tag, addr, id, 0x40u, false);

            const uint32_t nextRemainder = low(*ctx, 16) + 1u;
            const uint32_t loopDivisor = ::ga2::load<uint32_t>(low(*ctx, 17) + 8u);
            const uint32_t nextIndex = low(*ctx, 18) + 1u;
            setWord(*ctx, 3, nextRemainder);
            setWord(*ctx, 2, loopDivisor);
            setWord(*ctx, 5, static_cast<int32_t>(nextIndex) < static_cast<int32_t>(low(*ctx, 19)) ? 1u : 0u);
            setWord(*ctx, 18, nextIndex);
            divide(*ctx, entry, 0x16cu, nextRemainder, loopDivisor, 0x174u, true);
            const uint32_t nextHi = static_cast<uint32_t>(ctx->hi);
            set(*ctx, 4, ctx->hi);
            set(*ctx, 16, ctx->hi); // bnez delay slot writes s0 on either branch.
            if (low(*ctx, 5) == 0u)
            {
                ctx->branch_pc = entry + 0x17cu;
                ctx->pc = entry + 0x180u;
                break;
            }
            ctx->branch_pc = entry + 0x17cu;
            ctx->pc = entry + 0x130u;
            ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
            ctx->pc = entry + 0x130u;
        }
    }
    else
    {
        setWord(*ctx, 18, 0u); // Taken blez still runs its delay slot.
    }
    ctx->pc = entry + 0x184u;
    value = ::ga2::load<uint32_t>(low(*ctx, 17) + 0x10u) + low(*ctx, 19);
    setWord(*ctx, 2, value);
    ::ga2::store<uint32_t>(low(*ctx, 17) + 0x10u, value);
    if (value != 0u)
    {
        uint32_t chcr = low(*ctx, 21);
        if (low(*ctx, 23) != 0u)
            chcr = (chcr & 0x0fffffffu) | 0x30000000u;
        writeIpuChcr(ctx, entry, 0x1acu, chcr | 0x100u);
    }

    const uint32_t semaphore = ::ga2::load<uint32_t>(low(*ctx, 17) + 0x40u);
    signalSema(ctx, entry, 0x1b4u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(semaphore))));
    const int32_t liveBlocks = static_cast<int32_t>(low(*ctx, 19));
    restoreCalleeSaved(*ctx, entry, low(*ctx, 29), 0x1e4u, static_cast<uint32_t>(liveBlocks));
    return _mm_cvtsi128_si32(ctx->r[2]);
}

// orig zettai 0x00246bd0, mugen-1 0x002607d0, mugen-2 0x00248680, eigou-1 0x0026d510, eigou-2 0x00261840; cluster C05090
// Waits on self+0x40, rounds self+0x14 up to the next 0x400 boundary, and tail-calls SignalSema.
int32_t C05090(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_C05090)
    {
        (void)WaitSema(::ga2::field<uint32_t>(self, 0x40));
        const uint32_t value = ::ga2::field<uint32_t>(self, 0x14);
        const uint32_t biased = value + 0x3ffu;
        const uint32_t adjusted = static_cast<int32_t>(biased) < 0 ? value + 0x7feu : biased;
        ::ga2::field<uint32_t>(self, 0x14) = adjusted & 0xfffffc00u;
        return SignalSema(::ga2::field<uint32_t>(self, 0x40));
    }

    const uint32_t entry = kAddr_C05090;
    const uint32_t frame = low(*ctx, 29) - 0x10u;
    setWord(*ctx, 29, frame);
    ctx->pc = entry + 4u;
    ::ga2::store<uint64_t>(frame, reg(*ctx, 16));
    ctx->pc = entry + 0x0cu;
    set(*ctx, 16, reg(*ctx, 4)); // daddu s0,a0,zero
    ::ga2::store<uint64_t>(frame + 8u, reg(*ctx, 31));

    ctx = ::ga2::g_env.ctx;
    const uint32_t object = low(*ctx, 16);
    waitSema(ctx, entry, 0x10u,
             static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(::ga2::load<uint32_t>(object + 0x40u)))));
    ctx = ::ga2::g_env.ctx;

    const uint32_t value = ::ga2::load<uint32_t>(low(*ctx, 16) + 0x14u);
    setWord(*ctx, 3, value); // lw v1, 0x14(s0)
    setWord(*ctx, 4, ::ga2::load<uint32_t>(low(*ctx, 16) + 0x40u));
    setWord(*ctx, 2, value + 0x3ffu);
    setWord(*ctx, 3, value + 0x7feu);
    setWord(*ctx, 5, static_cast<int32_t>(value + 0x3ffu) < 0 ? 1u : 0u);

    const uint32_t liveFrame = low(*ctx, 29);
    set(*ctx, 31, ::ga2::load<uint64_t>(liveFrame + 8u)); // ld ra, 8(sp)
    if (low(*ctx, 5) != 0u)
        setWord(*ctx, 2, value + 0x7feu); // movn v0,v1,a1
    const int32_t quotient = static_cast<int32_t>(low(*ctx, 2)) >> 10;
    setWord(*ctx, 2, static_cast<uint32_t>(quotient) << 10);
    ::ga2::store<uint32_t>(low(*ctx, 16) + 0x14u, low(*ctx, 2));
    set(*ctx, 16, ::ga2::load<uint64_t>(liveFrame));

    ctx->branch_pc = entry + 0x44u;
    ctx->pc = entry + 0x48u;
    ctx->in_delay_slot = true;
    setWord(*ctx, 29, liveFrame + 0x10u);
    ctx->in_delay_slot = false;
    // The generated tail jump uses the SDK adapter, which publishes the
    // caller's return PC and enters SignalSema with the existing v1 intact.
    ctx->pc = low(*ctx, 31);
    ::ps2_syscalls::SignalSema(::ga2::g_env.rdram, ctx, ::ga2::g_env.runtime);
    return _mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]);
}

GA2_END_DISC_NS
