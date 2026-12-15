#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime.h"

GA2_BEGIN_DISC_NS
void Libc_MemsetGuestEffects();
namespace
{
uint64_t o3r(const R5900Context &c, unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
}
uint32_t o3w(const R5900Context &c, unsigned r)
{
    return static_cast<uint32_t>(o3r(c, r));
}
void o3set(R5900Context &c, unsigned r, uint64_t v)
{
    ::ga2::abi::setScalarReg(c.r[r], v);
}
void o3word(R5900Context &c, unsigned r, uint32_t v)
{
    o3set(c, r, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))));
}
struct O3GuestCall
{
    bool inFiber;
    uint64_t epoch;
};
O3GuestCall o3BeginGuestCall(R5900Context *&c, uint32_t entry, uint32_t offset, uint32_t target)
{
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    const bool inFiber = scheduler.fiberBoundaries(c);
    const uint64_t epoch = inFiber ? scheduler.fiberEpoch() : 0u;
    o3word(*c, 31, entry + offset + 8u);
    c->branch_pc = entry + offset;
    c->pc = target;
    c->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    c = ::ga2::g_env.ctx;
    return {inFiber, epoch};
}
void o3FinishGuestCall(R5900Context *&c, O3GuestCall call)
{
    c = ::ga2::g_env.ctx;
    auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
    if (call.inFiber && scheduler.fiberEpoch() != call.epoch && !scheduler.fiberVirtualPass(c))
    {
        scheduler.fiberRearmResumeThrow();
        throw EeDispatcherTransfer{};
    }
}
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sema = 0x2d25fcu, head = 0x82fc98u, initFlag = 0x82fc00u, object = 0x82fb20u, global = 0x82fc08u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sema = 0x2eebfcu, head = 0x54d7d8u, initFlag = 0x54d740u, object = 0x54d660u, global = 0x54d748u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sema = 0x2d40fcu, head = 0x831918u, initFlag = 0x831880u, object = 0x8317a0u, global = 0x831888u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sema = 0x2fccfcu, head = 0x55c058u, initFlag = 0x55bfc0u, object = 0x55bee0u, global = 0x55bfc8u;
#else
constexpr uint32_t sema = 0x2efcbcu, head = 0x54ec58u, initFlag = 0x54ebc0u, object = 0x54eae0u, global = 0x54ebc8u;
#endif
}

// orig zettai 0x2620a8, mugen-1 0x27dcb0, mugen-2 0x263b58, eigou-1 0x28aa30, eigou-2 0x27ed20; cluster C05558
// Initialize a frame-registration record and link it under the runtime semaphore.
void Libgcc_RegisterFrameInfoTable(::ga2::gptr<const void>, ::ga2::gptr<void>)
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Libgcc_RegisterFrameInfoTable;
    uint32_t frame = o3w(*c, 29) - 0x20u;
    ::ga2::store<uint64_t>(frame, o3r(*c, 16));
    ::ga2::store<uint64_t>(frame + 8u, o3r(*c, 17));
    ::ga2::store<uint64_t>(frame + 16u, o3r(*c, 31));
    o3word(*c, 29, frame);
    o3set(*c, 16, o3r(*c, 5));
    o3word(*c, 17, sema);
    const uint32_t rec = o3w(*c, 16);
    ::ga2::at<uint32_t>(rec + 0xcu) = o3w(*c, 4);
    ::ga2::at<uint32_t>(rec + 8u) = o3w(*c, 4);
    ::ga2::at<uint32_t>(rec + 4u) = 0;
    ::ga2::at<uint32_t>(rec) = 0;
    ::ga2::at<uint32_t>(rec + 0x10u) = 0;
    auto callSema = [&](uint32_t target, uint32_t site, uint32_t continuation, auto fn) {
        auto &sched = ::ga2::g_env.runtime->eeScheduler();
        c = ::ga2::g_env.ctx;
        c->pc = target;
        c->in_delay_slot = false;
        bool fiber = sched.fiberBoundaries(c);
        uint64_t epoch = fiber ? sched.fiberEpoch() : 0;
        c->branch_pc = site;
        o3word(*c, 31, continuation);
        ::ga2::abi::spin(8u);
        c = ::ga2::g_env.ctx;
        c->pc = target;
        fn(o3r(*c, 4));
        c = ::ga2::g_env.ctx;
        c->pc = continuation;
        if (fiber && sched.fiberEpoch() != epoch && !sched.fiberVirtualPass(c))
        {
            sched.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    };
    o3word(*c, 31, e + 0x38u);
    c->branch_pc = e + 0x30u;
    o3word(*c, 4, ::ga2::at<uint32_t>(sema));
    callSema(kAddr_WaitSema, e + 0x30u, e + 0x38u, [](uint64_t id) { WaitSema(id); });
    c = ::ga2::g_env.ctx;
    o3word(*c, 3, head);
    o3word(*c, 4, ::ga2::at<uint32_t>(sema));
    uint32_t old = ::ga2::at<uint32_t>(head);
    o3word(*c, 2, old);
    ::ga2::at<uint32_t>(rec + 0x14u) = old;
    o3word(*c, 31, e + 0x54u);
    c->branch_pc = e + 0x4cu;
    ::ga2::at<uint32_t>(head) = rec;
    callSema(kAddr_SignalSema, e + 0x4cu, e + 0x54u, [](uint64_t id) { SignalSema(id); });
    c = ::ga2::g_env.ctx;
    frame = o3w(*c, 29);
    o3set(*c, 16, ::ga2::load<uint64_t>(frame));
    o3set(*c, 17, ::ga2::load<uint64_t>(frame + 8u));
    o3set(*c, 31, ::ga2::load<uint64_t>(frame + 16u));
    o3word(*c, 29, frame + 0x20u);
    c->pc = o3w(*c, 31);
    c->branch_pc = e + 0x60u;
    c->in_delay_slot = false;
}

// orig zettai 0x2600e0, mugen-1 0x27bc48, mugen-2 0x261b90, eigou-1 0x2889c8, eigou-2 0x27ccb8; cluster C05523
// Lazily zero and initialize the process-wide static exception context.
::ga2::gptr<void> Libgcc_EhContextStatic()
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Libgcc_EhContextStatic;
    uint32_t frame = o3w(*c, 29) - 0x20u;
    ::ga2::store<uint64_t>(frame, o3r(*c, 16));
    ::ga2::store<uint64_t>(frame + 8u, o3r(*c, 17));
    ::ga2::store<uint64_t>(frame + 16u, o3r(*c, 31));
    o3word(*c, 29, frame);
    o3word(*c, 7, initFlag);
    uint32_t flag = ::ga2::at<uint32_t>(initFlag);
    o3word(*c, 17, object & 0xffff0000u);
    if (!flag)
    {
        o3word(*c, 2, 1u);
        o3word(*c, 16, object);
        ::ga2::at<uint32_t>(initFlag) = 1u;
        o3word(*c, 5, 0);
        o3word(*c, 4, object);
        o3word(*c, 6, 0xe0u);
        const auto call = o3BeginGuestCall(c, e, 0x38u, kAddr_Libc_memset);
        Libc_MemsetGuestEffects();
        o3FinishGuestCall(c, call);
        ::ga2::at<uint32_t>(object + 4u) = global;
        o3word(*c, 3, global);
        o3word(*c, 2, object);
    }
    else
    {
        o3word(*c, 3, flag);
        o3word(*c, 2, object);
    }
    frame = o3w(*c, 29);
    o3set(*c, 16, ::ga2::load<uint64_t>(frame));
    o3set(*c, 17, ::ga2::load<uint64_t>(frame + 8u));
    o3set(*c, 31, ::ga2::load<uint64_t>(frame + 16u));
    o3word(*c, 29, frame + 0x20u);
    c->pc = o3w(*c, 31);
    c->branch_pc = e + 0x5cu;
    c->in_delay_slot = false;
    return ::ga2::gptr<void>(object);
}

// orig zettai 0x291ab8, mugen-1 0x2adf68, mugen-2 0x2935c8, eigou-1 0x2bbfb0, eigou-2 0x2aefe8; cluster C06534
// Copy a FixString30 payload and retain the source length field.
void Common_FixString30_Copy(::ga2::gptr<void>, ::ga2::gptr<const void>)
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Common_FixString30_Copy;
    uint32_t d = o3w(*c, 4), s = o3w(*c, 5), frame = o3w(*c, 29) - 0x20u;
    ::ga2::store<uint64_t>(frame, o3r(*c, 16));
    ::ga2::store<uint64_t>(frame + 8u, o3r(*c, 17));
    ::ga2::store<uint64_t>(frame + 16u, o3r(*c, 31));
    o3word(*c, 29, frame);
    o3set(*c, 16, d);
    o3set(*c, 17, s);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t vt = 0x2d5be0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t vt = 0x2f23f8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t vt = 0x2d7728u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t vt = 0x300638u;
#else
    constexpr uint32_t vt = 0x2f34b8u;
#endif
    ::ga2::at<uint32_t>(d + 0x24u) = vt;
    uint32_t len = ::ga2::at<uint16_t>(s + 0x20u);
    o3word(*c, 6, len);
    o3word(*c, 6, len + 1u);
    const auto call = o3BeginGuestCall(c, e, 0x28u, kAddr_Libc_memcpy);
    (void)Libc_memcpy(::ga2::gptr<void>(d), ::ga2::gptr<const void>(s), len + 1u);
    o3FinishGuestCall(c, call);
    o3word(*c, 3, ::ga2::at<uint16_t>(s + 0x20u));
    ::ga2::at<uint16_t>(d + 0x20u) = static_cast<uint16_t>(o3w(*c, 3));
    uint32_t f = o3w(*c, 29);
    o3set(*c, 31, ::ga2::load<uint64_t>(f + 16u));
    o3set(*c, 16, ::ga2::load<uint64_t>(f));
    o3set(*c, 17, ::ga2::load<uint64_t>(f + 8u));
    o3word(*c, 29, f + 0x20u);
    c->pc = o3w(*c, 31);
    c->branch_pc = e + 0x44u;
    c->in_delay_slot = false;
}

// orig zettai 0x291b08, mugen-1 0x2adfb8, mugen-2 0x293618, eigou-1 0x2bc000, eigou-2 0x2af038; cluster C06535
// Copy FixString30 records over the half-open destination range, one native memcpy call per element.
void Common_FixString30_CopyRange28(::ga2::gptr<void>, ::ga2::gptr<void>, ::ga2::gptr<const void>)
{
    auto *c = ::ga2::g_env.ctx;
    const uint32_t e = kAddr_Common_FixString30_CopyRange28;
    uint32_t frame = o3w(*c, 29) - 0x20u;
    ::ga2::store<uint64_t>(frame, o3r(*c, 16));
    ::ga2::store<uint64_t>(frame + 8u, o3r(*c, 17));
    ::ga2::store<uint64_t>(frame + 16u, o3r(*c, 18));
    ::ga2::store<uint64_t>(frame + 24u, o3r(*c, 31));
    o3word(*c, 29, frame);
    o3set(*c, 16, o3r(*c, 4));
    o3set(*c, 18, o3r(*c, 5));
    o3set(*c, 17, o3r(*c, 6));
    if (o3r(*c, 16) != o3r(*c, 18))
        do
        {
            uint32_t src = o3w(*c, 17), dst = o3w(*c, 16), len = ::ga2::at<uint16_t>(src + 0x20u);
            o3word(*c, 6, len);
            o3word(*c, 4, dst);
            o3word(*c, 5, src);
            o3word(*c, 6, len + 1u);
            const auto call = o3BeginGuestCall(c, e, 0x30u, kAddr_Libc_memcpy);
            (void)Libc_memcpy(::ga2::gptr<void>(dst), ::ga2::gptr<const void>(src), len + 1u);
            o3FinishGuestCall(c, call);
            o3word(*c, 3, ::ga2::at<uint16_t>(src + 0x20u));
            ::ga2::at<uint16_t>(dst + 0x20u) = static_cast<uint16_t>(o3w(*c, 3));
            o3word(*c, 16, o3w(*c, 16) + 0x28u);
            if (o3r(*c, 16) != o3r(*c, 18))
            {
                o3word(*c, 6, ::ga2::at<uint16_t>(src + 0x20u));
                c->branch_pc = e + 0x44u;
                c->pc = e + 0x2cu;
                c->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                c = ::ga2::g_env.ctx;
            }
        } while (o3r(*c, 16) != o3r(*c, 18));
    frame = o3w(*c, 29);
    o3set(*c, 16, ::ga2::load<uint64_t>(frame));
    o3set(*c, 17, ::ga2::load<uint64_t>(frame + 8u));
    o3set(*c, 18, ::ga2::load<uint64_t>(frame + 16u));
    o3set(*c, 31, ::ga2::load<uint64_t>(frame + 24u));
    o3word(*c, 29, frame + 0x20u);
    c->pc = o3w(*c, 31);
    c->branch_pc = e + 0x5cu;
    c->in_delay_slot = false;
}
GA2_END_DISC_NS
