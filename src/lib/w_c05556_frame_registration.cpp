#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSema = 0x002d25fcu;
    constexpr uint32_t kHead = 0x0082fc98u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSema = 0x002eebfcu;
    constexpr uint32_t kHead = 0x0054d7d8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSema = 0x002d40fcu;
    constexpr uint32_t kHead = 0x00831918u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSema = 0x002fccfcu;
    constexpr uint32_t kHead = 0x0055c058u;
#else
    constexpr uint32_t kSema = 0x002efcbcu;
    constexpr uint32_t kHead = 0x0054ec58u;
#endif

    uint64_t reg(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    uint32_t address(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(reg(ctx, index));
    }

    void put(R5900Context &ctx, unsigned index, uint64_t bits)
    {
        ::ga2::abi::setScalarReg(ctx.r[index], bits);
    }

    void putWord(R5900Context &ctx, unsigned index, uint32_t word)
    {
        put(ctx, index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))));
    }

    template<int32_t (*Syscall)(uint64_t)>
    R5900Context *callSema(uint32_t target, uint32_t continuation)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        ctx->pc = target;
        ctx->in_delay_slot = false;
        const bool inFiber = scheduler.fiberBoundaries(ctx);
        const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        ctx->pc = target;
        Syscall(reg(*ctx, 4));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = continuation;
        if (inFiber && scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        return ::ga2::g_env.ctx;
    }
}

// orig zettai 0x00262010, mugen-1 0x0027dc18, mugen-2 0x00263ac0, eigou-1 0x0028a998, eigou-2 0x0027ec88; cluster C05556
// SDK __register_frame_info. Initialize the caller's node and prepend it to
// the list under the semaphore stored in the original disc's globals.
void Libgcc_RegisterFrameInfo(::ga2::gptr<const void> frameInfo, ::ga2::gptr<void> node)
{
    using ::ga2::at;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entry = kAddr_Libgcc_RegisterFrameInfo;
    if (ctx->pc != entry)
    {
        putWord(*ctx, 4, frameInfo.addr);
        putWord(*ctx, 5, node.addr);
    }
    const uint32_t stackFrame = address(*ctx, 29) - 0x20u;
    putWord(*ctx, 29, stackFrame);
    at<uint64_t>(stackFrame) = reg(*ctx, 16);
    put(*ctx, 16, reg(*ctx, 5));
    at<uint64_t>(stackFrame + 8u) = reg(*ctx, 17);
    at<uint64_t>(stackFrame + 0x10u) = reg(*ctx, 31);
    putWord(*ctx, 17, kSema);
    const uint32_t object = address(*ctx, 16);
    at<uint32_t>(object + 8u) = address(*ctx, 4);
    at<uint32_t>(object + 4u) = 0;
    at<uint32_t>(object) = 0;
    at<uint32_t>(object + 0xcu) = 0;
    at<uint32_t>(object + 0x10u) = 0;

    putWord(*ctx, 31, entry + 0x38u);
    ctx->branch_pc = entry + 0x30u;
    putWord(*ctx, 4, at<uint32_t>(address(*ctx, 17)));
    ctx = callSema<&WaitSema>(kAddr_WaitSema, entry + 0x38u);

    putWord(*ctx, 3, kHead);
    putWord(*ctx, 4, at<uint32_t>(address(*ctx, 17)));
    const uint32_t oldHead = at<uint32_t>(address(*ctx, 3));
    putWord(*ctx, 2, oldHead);
    at<uint32_t>(address(*ctx, 16) + 0x14u) = oldHead;
    putWord(*ctx, 31, entry + 0x54u);
    ctx->branch_pc = entry + 0x4cu;
    at<uint32_t>(address(*ctx, 3)) = address(*ctx, 16);
    ctx = callSema<&SignalSema>(kAddr_SignalSema, entry + 0x54u);

    const uint32_t liveFrame = address(*ctx, 29);
    put(*ctx, 16, at<uint64_t>(liveFrame));
    put(*ctx, 17, at<uint64_t>(liveFrame + 8u));
    put(*ctx, 31, at<uint64_t>(liveFrame + 0x10u));
    putWord(*ctx, 29, liveFrame + 0x20u);
    ctx->pc = address(*ctx, 31);
    ctx->branch_pc = entry + 0x60u;
    ctx->in_delay_slot = false;
}
GA2_END_DISC_NS
