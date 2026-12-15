// RTTI initializer for CTaskBase (__tf9CTaskBase), with the generated entry's
// guest JAL checkpoints represented explicitly.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t22.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
::ga2::gptr<void> __tft13CListItemBase1Z12tagHIERARCHY_C06104();
namespace
{
    uint64_t reg64(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    void setReg(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kEntry = 0x0027e310u, kRootGuard = 0x00837970u;
    constexpr uint32_t kBaseLui = 0x00830000u, kInnerBase = 0x00837970u;
    constexpr uint32_t kHierarchyObject = 0x00837980u, kParentObject = 0x004e64a0u, kUserObject = 0x004e6498u;
    constexpr uint32_t kHierarchyName = 0x002d8530u, kHierarchyBaseName = 0x002d8548u;
    constexpr uint32_t kParentName = 0x002d8570u, kUserTypeName = 0x002d8550u, kRootTypeName = 0x002d8598u, kRootBaseName = 0x002d85a8u;
    constexpr uint32_t kC05574 = 0x00262f50u, kC05572 = 0x00262f08u, kC06104 = 0x0027e828u;
    constexpr int32_t kBaseAdd = 0x7970;
    constexpr uint32_t kHierarchyLui = 0x002e0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kEntry = 0x00299e70u, kRootGuard = 0x005554b0u;
    constexpr uint32_t kBaseLui = 0x00550000u, kInnerBase = 0x005554b0u;
    constexpr uint32_t kHierarchyObject = 0x005554c0u, kParentObject = 0x00504020u, kUserObject = 0x00504018u;
    constexpr uint32_t kHierarchyName = 0x002f4d40u, kHierarchyBaseName = 0x002f4d58u;
    constexpr uint32_t kParentName = 0x002f4d80u, kUserTypeName = 0x002f4d60u, kRootTypeName = 0x002f4da8u, kRootBaseName = 0x002f4db8u;
    constexpr uint32_t kC05574 = 0x0027eb58u, kC05572 = 0x0027eb10u, kC06104 = 0x0029a388u;
    constexpr int32_t kBaseAdd = 0x54b0;
    constexpr uint32_t kHierarchyLui = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEntry = 0x0027fdd0u, kRootGuard = 0x008395f0u;
    constexpr uint32_t kBaseLui = 0x00840000u, kInnerBase = 0x008395f0u;
    constexpr uint32_t kHierarchyObject = 0x00839600u, kParentObject = 0x004e8120u, kUserObject = 0x004e8118u;
    constexpr uint32_t kHierarchyName = 0x002da0b8u, kHierarchyBaseName = 0x002da0d0u;
    constexpr uint32_t kParentName = 0x002da0f8u, kUserTypeName = 0x002da0d8u, kRootTypeName = 0x002da120u, kRootBaseName = 0x002da130u;
    constexpr uint32_t kC05574 = 0x00264a00u, kC05572 = 0x002649b8u, kC06104 = 0x002802e8u;
    constexpr int32_t kBaseAdd = -0x6a10;
    constexpr uint32_t kHierarchyLui = 0x002e0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kEntry = 0x002a6bf0u, kRootGuard = 0x00563d30u;
    constexpr uint32_t kBaseLui = 0x00560000u, kInnerBase = 0x00563d30u;
    constexpr uint32_t kHierarchyObject = 0x00563d40u, kParentObject = 0x005128a0u, kUserObject = 0x00512898u;
    constexpr uint32_t kHierarchyName = 0x00302fc0u, kHierarchyBaseName = 0x00302fd8u;
    constexpr uint32_t kParentName = 0x00303000u, kUserTypeName = 0x00302fe0u, kRootTypeName = 0x00303028u, kRootBaseName = 0x00303038u;
    constexpr uint32_t kC05574 = 0x0028b8d8u, kC05572 = 0x0028b890u, kC06104 = 0x002a7108u;
    constexpr int32_t kBaseAdd = 0x3d30;
    constexpr uint32_t kHierarchyLui = 0x00300000u;
#else
    constexpr uint32_t kEntry = 0x0029aef0u, kRootGuard = 0x00556930u;
    constexpr uint32_t kBaseLui = 0x00550000u, kInnerBase = 0x00556930u;
    constexpr uint32_t kHierarchyObject = 0x00556940u, kParentObject = 0x005054a0u, kUserObject = 0x00505498u;
    constexpr uint32_t kHierarchyName = 0x002f5e40u, kHierarchyBaseName = 0x002f5e58u;
    constexpr uint32_t kParentName = 0x002f5e80u, kUserTypeName = 0x002f5e60u, kRootTypeName = 0x002f5ea8u, kRootBaseName = 0x002f5eb8u;
    constexpr uint32_t kC05574 = 0x0027fbc8u, kC05572 = 0x0027fb80u, kC06104 = 0x0029b408u;
    constexpr int32_t kBaseAdd = 0x6930;
    constexpr uint32_t kHierarchyLui = 0x002f0000u;
#endif

    void callUserTypeInfo(uint32_t callPc, uint32_t self, uint32_t name)
    {
        auto *ctx = ::ga2::g_env.ctx;
        setReg(4, self);
        setReg(5, name); // JAL delay-slot ADDIU a1.
        setReg(31, callPc + 8u);
        ctx->pc = kC05574;
        ctx->branch_pc = callPc;
        ctx->in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        __user_type_info___user_type_info(reg64(4), static_cast<uint32_t>(reg64(5)));
        ctx = ::ga2::g_env.ctx;
        setReg(2, ::ga2::load<uint32_t>(static_cast<uint32_t>(reg64(4)) + 4u));
        ctx->branch_pc = kC05574 + 0x14u;
        ctx->pc = callPc + 8u;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void callClassTypeInfo(uint32_t callPc, uint64_t self, uint32_t name, uint32_t baseName, uint32_t flags)
    {
        auto *ctx = ::ga2::g_env.ctx;
        setReg(4, self);
        setReg(5, name);
        setReg(6, baseName);
        setReg(7, flags); // JAL delay-slot ADDIU a3.
        setReg(31, callPc + 8u);
        ctx->pc = kC05572;
        ctx->branch_pc = callPc;
        ctx->in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        __class_type_info___class_type_info(reg64(4), static_cast<uint32_t>(reg64(5)),
                                            static_cast<uint32_t>(reg64(6)), static_cast<uint32_t>(reg64(7)));
        ctx = ::ga2::g_env.ctx;
        setReg(2, ::ga2::load<uint32_t>(static_cast<uint32_t>(reg64(4)) + 4u));
        ctx->branch_pc = kC05572 + 0x1cu;
        ctx->pc = callPc + 8u;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    void callHierarchy(uint32_t callPc)
    {
        auto *ctx = ::ga2::g_env.ctx;
        setReg(31, callPc + 8u);
        ctx->pc = kC06104;
        ctx->in_delay_slot = false;
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        (void)__tft13CListItemBase1Z12tagHIERARCHY_C06104();
        ctx = ::ga2::g_env.ctx;
        ctx->pc = callPc + 8u;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }
}

// orig zettai 0x0027e310, mugen-1 0x00299e70, mugen-2 0x0027fdd0, eigou-1 0x002a6bf0, eigou-2 0x0029aef0; cluster C06090
// Lazily initialize CTaskBase's typeinfo and return its guest address. JAL
// boundaries are self-timed and retain the generated live argument registers.
::ga2::gptr<void> __tf9CTaskBase_C06090()
{
    auto *ctx = ::ga2::g_env.ctx;
    const uint64_t entrySp = reg64(29);
    const uint32_t frame = static_cast<uint32_t>(entrySp - 0x20u);
    const uint64_t savedS0 = reg64(16), savedS1 = reg64(17), savedS2 = reg64(18), savedRa = reg64(31);

    setReg(29, sign32(frame));
    setReg(18, kBaseLui);
    ::ga2::store<uint64_t>(frame + 0x10u, savedS2);
    ::ga2::store<uint64_t>(frame + 0x08u, savedS1);
    setReg(17, kInnerBase);
    const int32_t rootGuard = ::ga2::load<int32_t>(kRootGuard);
    ::ga2::store<uint64_t>(frame, savedS0);
    setReg(2, sign32(static_cast<uint32_t>(rootGuard)));
    ::ga2::store<uint64_t>(frame + 0x18u, savedRa); // BNEZ delay slot.
    ctx->branch_pc = kEntry + 0x1cu;
    ctx->in_delay_slot = false;

    if (rootGuard == 0)
    {
        // A parked call may return to a separate dispatch fragment. Account
        // for each subsequent fragment boundary until rejoining the main body.
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        auto epoch = scheduler.fiberEpoch();
        auto boundary = [&](uint32_t offset) {
            ctx->pc = kEntry + offset;
            if (!scheduler.fiberVirtualPass(ctx)) {
                scheduler.fiberRearmResumeThrow();
                throw EeDispatcherTransfer{};
            }
            ctx = ::ga2::g_env.ctx;
        };
        // Two guarded __user_type_info objects.
        setReg(2, kParentObject);
        int32_t guard = ::ga2::load<int32_t>(kParentObject);
        setReg(3, sign32(static_cast<uint32_t>(guard)));
        setReg(4, reg64(2)); // BNEZ delay-slot daddu a0,v0,zero.
        ctx->branch_pc = kEntry + 0x30u;
        if (guard == 0)
            callUserTypeInfo(kEntry + 0x3cu, kParentObject, kParentName);
        else
            ctx->pc = kEntry + 0x44u;

        ctx = ::ga2::g_env.ctx;
        bool split = scheduler.fiberEpoch() != epoch;
        epoch = scheduler.fiberEpoch();
        setReg(2, kUserObject);
        guard = ::ga2::load<int32_t>(kUserObject);
        setReg(3, sign32(static_cast<uint32_t>(guard)));
        setReg(4, reg64(2));
        ctx->branch_pc = kEntry + 0x50u;
        if (guard == 0)
            callUserTypeInfo(kEntry + 0x5cu, kUserObject, kUserTypeName);
        else
            ctx->pc = kEntry + 0x64u;

        ctx = ::ga2::g_env.ctx;
        if (scheduler.fiberEpoch() != epoch)
            split = true;
        else if (split)
            boundary(0x64u);
        epoch = scheduler.fiberEpoch();
        setReg(2, kBaseLui);
        setReg(16, kHierarchyObject);
        guard = ::ga2::load<int32_t>(kHierarchyObject);
        setReg(3, sign32(static_cast<uint32_t>(guard)));
        setReg(5, kHierarchyLui); // branch delay-slot LUI a1 executes on both outcomes.
        ctx->branch_pc = kEntry + 0x70u;
        if (guard == 0)
        {
            callHierarchy(kEntry + 0x78u);
            ctx = ::ga2::g_env.ctx;
            setReg(4, reg64(16));
            setReg(5, kHierarchyName);
            setReg(6, kHierarchyBaseName);
            callClassTypeInfo(kEntry + 0x94u, reg64(16), kHierarchyName, kHierarchyBaseName, 1u);
        }
        else
            ctx->pc = kEntry + 0xa0u;

        ctx = ::ga2::g_env.ctx;
        // The hierarchy calls resume inside the main function.
        if (scheduler.fiberEpoch() != epoch)
            split = false;
        setReg(5, kHierarchyLui);
        if (split)
            boundary(0xa0u);
        epoch = scheduler.fiberEpoch();
        setReg(4, kInnerBase);
        callClassTypeInfo(kEntry + 0xb0u, reg64(17), kRootTypeName, kRootBaseName, 3u);
        ctx = ::ga2::g_env.ctx;
        if (split && scheduler.fiberEpoch() == epoch)
            boundary(0xb8u);
    }
    else
    {
        ctx->pc = kEntry + 0xb8u;
    }

    ctx = ::ga2::g_env.ctx;
    const uint32_t liveFrame = static_cast<uint32_t>(reg64(29));
    const uint64_t liveS2 = reg64(18);
    setReg(2, static_cast<uint32_t>(liveS2 + static_cast<uint32_t>(kBaseAdd)));
    setReg(16, ::ga2::load<uint64_t>(liveFrame));
    setReg(17, ::ga2::load<uint64_t>(liveFrame + 8u));
    setReg(18, ::ga2::load<uint64_t>(liveFrame + 0x10u));
    setReg(31, ::ga2::load<uint64_t>(liveFrame + 0x18u));
    setReg(29, sign32(liveFrame + 0x20u));
    ctx->pc = static_cast<uint32_t>(reg64(31));
    ctx->branch_pc = kEntry + 0xccu;
    ctx->in_delay_slot = false;
    return ::ga2::gptr<void>(static_cast<uint32_t>(reg64(2)));
}

GA2_END_DISC_NS
