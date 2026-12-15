#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/guest.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

void Axl_AddRef(::ga2::gptr<void> self);
void Vu0_OuterProduct(::ga2::gptr<float> out, ::ga2::gptr<float> a, ::ga2::gptr<float> b);
void Vu0_MulVector(::ga2::gptr<float> out, ::ga2::gptr<float> a, ::ga2::gptr<float> b);

namespace
{
    uint64_t r64(unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[n])); }
    uint32_t r32(unsigned n) { return static_cast<uint32_t>(r64(n)); }
    void set64(unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[n], static_cast<int64_t>(v)); }
    void set32(unsigned n, uint32_t v)
    {
        set64(n, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))));
    }
    void frame(uint32_t size, uint32_t raoff)
    {
        auto *ctx = ::ga2::g_env.ctx;
        (void)ctx;
        const uint32_t sp = r32(29);
        set32(29, sp - size);
        ::ga2::at<uint64_t>(sp - size + raoff) = r64(31);
    }
    void dispatch(uint32_t entry, uint32_t calloff, uint32_t target)
    {
        set32(31, entry + calloff + 8u);
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = entry + calloff;
        ctx->in_delay_slot = false;
        ctx->pc = target;
    }
    void returnFromCallee(uint32_t callee, uint32_t jrOffset, uint32_t continuation)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = callee + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = continuation;
    }
    void continuationPass(uint64_t epoch)
    {
        auto *ctx = ::ga2::g_env.ctx;
        auto &s = ::ga2::g_env.runtime->eeScheduler();
        if (s.fiberEpoch() != epoch && !s.fiberVirtualPass(ctx))
        {
            s.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
    void callBegin(uint32_t entry, uint32_t target)
    {
        frame(0x10u, 0u);
        dispatch(entry, 8u, target);
    }
    void callEnd(uint32_t entry, uint32_t jrOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t sp = r32(29);
        set64(31, ::ga2::at<uint64_t>(sp));
        const uint32_t ret = r32(31);
        set32(29, sp + 0x10u);
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = ret;
    }
}

// orig zettai 0x00120af0, mugen-1 0x00120d08, mugen-2 0x00120b70, eigou-1 0x00120d08, eigou-2 0x00120d08; cluster C00568
// One charged JAL to Axl_AddRef, then restore the saved return address and stack.
void Common_AxlAddRef_C00568(::ga2::gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        Axl_AddRef(self);
        return;
    }
    const uint32_t entry = kAddr_Common_AxlAddRef_C00568;
    if (ctx->pc == entry + 0x10u)
    {
        callEnd(entry, 0x14u);
        return;
    }
    if (ctx->pc != entry)
    {
        Axl_AddRef(self);
        return;
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callee = 0x0022ebc0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callee = 0x00248618u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callee = 0x00230670u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callee = 0x00255318u;
#else
    constexpr uint32_t callee = 0x00249688u;
#endif
    callBegin(entry, callee);
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    // Exact callee body: lw v0,24(a0); addiu v0,v0,1; JR with no delay instruction; sw v0,24(a0).
    const uint32_t a0 = r32(4);
    const uint32_t value = ::ga2::at<uint32_t>(a0 + 0x18u) + 1u;
    ::ga2::at<uint32_t>(a0 + 0x18u) = value;
    set32(2, value);
    returnFromCallee(callee, 8u, entry + 0x10u);
    continuationPass(epoch);
    callEnd(entry, 0x14u);
}

// orig zettai 0x0012bce8, mugen-1 0x0012c560, mugen-2 0x0012c3a8, eigou-1 0x0012c6c0, eigou-2 0x0012c560; cluster C00759
// Dispatches the native VU outer product directly to the caller's output.
void Common_Vu0OuterProduct_C00759(::ga2::gptr<float> out, ::ga2::gptr<float> a, ::ga2::gptr<float> b)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        Vu0_OuterProduct(out, a, b);
        return;
    }
    const uint32_t entry = kAddr_Common_Vu0OuterProduct_C00759;
    if (ctx->pc == entry + 0x10u)
    {
        callEnd(entry, 0x14u);
        return;
    }
    if (ctx->pc != entry)
    {
        Vu0_OuterProduct(out, a, b);
        return;
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callee = 0x00249380u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callee = 0x00262f80u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callee = 0x0024ae30u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callee = 0x0026fcf8u;
#else
    constexpr uint32_t callee = 0x00263ff0u;
#endif
    callBegin(entry, callee);
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    Vu0_OuterProduct(::ga2::gptr<float>(r32(4)), ::ga2::gptr<float>(r32(5)), ::ga2::gptr<float>(r32(6)));
    returnFromCallee(callee, 0x14u, entry + 0x10u);
    continuationPass(epoch);
    callEnd(entry, 0x14u);
}

// orig zettai 0x0012bba8, mugen-1 0x0012c420, mugen-2 0x0012c268, eigou-1 0x0012c580, eigou-2 0x0012c420; cluster C00755
// Calls MulVector(out,out,b); the JAL delay slot supplies the second out pointer.
void Common_Vu0MulVector_C00755(::ga2::gptr<float> out, ::ga2::gptr<float> b)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        Vu0_MulVector(out, out, b);
        return;
    }
    const uint32_t entry = kAddr_Common_Vu0MulVector_C00755;
    if (ctx->pc == entry + 0x14u)
    {
        callEnd(entry, 0x18u);
        return;
    }
    if (ctx->pc != entry)
    {
        Vu0_MulVector(out, out, b);
        return;
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callee = 0x00249558u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callee = 0x00263158u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callee = 0x0024b008u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callee = 0x0026fed0u;
#else
    constexpr uint32_t callee = 0x002641c8u;
#endif
    frame(0x10u, 0u);
    auto *live = ::ga2::g_env.ctx;
    set64(6, r64(5)); // daddu a2,a1,zero
    set64(5, r64(4)); // delay slot: daddu a1,a0,zero
    dispatch(entry, 0x0cu, callee);
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    Vu0_MulVector(::ga2::gptr<float>(r32(4)), ::ga2::gptr<float>(r32(5)), ::ga2::gptr<float>(r32(6)));
    returnFromCallee(callee, 0x0cu, entry + 0x14u);
    continuationPass(epoch);
    callEnd(entry, 0x18u);
    (void)live;
}

// orig zettai 0x0012bca8, mugen-1 0x0012c520, mugen-2 0x0012c368, eigou-1 0x0012c680, eigou-2 0x0012c520; cluster C00758
// Forms the outer product in the 16-byte stack temporary, copies two quadwords, and returns out.
::ga2::gptr<float> Common_Vu0OuterProductCopy_C00758(::ga2::gptr<float> out, ::ga2::gptr<float> a, ::ga2::gptr<float> b)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx)
    {
        ::ga2::GuestFrame frame(0x20u);
        Vu0_OuterProduct(frame.ptr<float>(0), a, b);
        for (unsigned i = 0; i < 4; ++i) out[i] = frame.ptr<float>(0)[i];
        return out;
    }
    const uint32_t entry = kAddr_Common_Vu0OuterProductCopy_C00758;
    auto finishCopy = [&]() -> ::ga2::gptr<float> {
        ctx = ::ga2::g_env.ctx;
        const uint32_t liveSp = r32(29), liveOut = r32(16);
        set64(2, r64(16));
        const uint64_t low = ::ga2::at<uint64_t>(liveSp);
        const uint64_t high = ::ga2::at<uint64_t>(liveSp + 8u);
        set64(3, low);
        set64(4, high);
        set64(31, ::ga2::at<uint64_t>(liveSp + 0x18u));
        ::ga2::at<uint64_t>(liveOut) = low;
        ::ga2::at<uint64_t>(liveOut + 8u) = high;
        set64(16, ::ga2::at<uint64_t>(liveSp + 0x10u));
        const uint32_t ret = r32(31);
        set32(29, liveSp + 0x20u);
        ctx->branch_pc = entry + 0x34u;
        ctx->in_delay_slot = false;
        ctx->pc = ret;
        return ::ga2::gptr<float>(liveOut);
    };
    if (ctx->pc == entry + 0x18u)
        return finishCopy();
    if (ctx->pc != entry)
    {
        ::ga2::GuestFrame frame(0x20u);
        Vu0_OuterProduct(frame.ptr<float>(0), a, b);
        for (unsigned i = 0; i < 4; ++i) out[i] = frame.ptr<float>(0)[i];
        return out;
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callee = 0x00249380u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callee = 0x00262f80u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t callee = 0x0024ae30u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callee = 0x0026fcf8u;
#else
    constexpr uint32_t callee = 0x00263ff0u;
#endif
    const uint64_t savedS0 = r64(16), savedRa = r64(31);
    const uint32_t sp = r32(29), frameSp = sp - 0x20u;
    set32(29, frameSp);
    ::ga2::at<uint64_t>(frameSp + 0x10u) = savedS0;
    set64(16, r64(4));
    ::ga2::at<uint64_t>(frameSp + 0x18u) = savedRa;
    set64(4, frameSp); // JAL delay slot
    dispatch(entry, 0x10u, callee);
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const auto epoch = scheduler.fiberEpoch();
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    Vu0_OuterProduct(::ga2::gptr<float>(r32(4)), ::ga2::gptr<float>(r32(5)), ::ga2::gptr<float>(r32(6)));
    returnFromCallee(callee, 0x14u, entry + 0x18u);
    continuationPass(epoch); // register_functions.cpp exposes this continuation as a separate dispatcher block.
    return finishCopy();
}

GA2_END_DISC_NS
