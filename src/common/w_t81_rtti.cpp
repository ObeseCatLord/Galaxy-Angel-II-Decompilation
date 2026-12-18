// Wave t81: the guarded RTTI initializer of __user_type_info's type_info function (cluster C06663; name hint __tf16__user_type_info).
// Same body as the guarded initializers of w_derived_rtti.cpp (C06675 ...): the class object is built through the type_info
// initializer C06654 and the si constructor C05573 when its guard word is zero; the helper below is a copy of that file's
// (its own anonymous namespace), with the per-disc operands taken from this function's listings.
#include "ga2gen.h"

#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    struct DerivedTypeInfo
    {
        uint32_t object;
        uint32_t name;
        uint32_t parentObject;
    };

#if GA2_DISC_IS(ZETTAI)
    constexpr DerivedTypeInfo dataC06663{0x00839870u, 0x004e5040u, 0x004e65f0u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr DerivedTypeInfo dataC06663{0x00557430u, 0x00502c10u, 0x00504170u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr DerivedTypeInfo dataC06663{0x0083b500u, 0x004e6ce0u, 0x004e8270u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr DerivedTypeInfo dataC06663{0x00565cd0u, 0x00511480u, 0x005129f0u};
#else // EIGOU_2
    constexpr DerivedTypeInfo dataC06663{0x005588b0u, 0x005040a0u, 0x005055f0u};
#endif

    uint64_t scalar(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint32_t lowWord(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[reg]));
    }

    void setWord(R5900Context &ctx, unsigned reg, uint32_t word)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<int32_t>(word));
    }

    void enterDelaySlot(R5900Context &ctx, uint32_t branch)
    {
        ctx.branch_pc = branch;
        ctx.pc = branch + 4u;
        ctx.in_delay_slot = true;
    }

    void resumeCaller(EeScheduler &scheduler, uint64_t epoch)
    {
        // A parked callee returns to a separate charged dispatcher pass.
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(::ga2::g_env.ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    template <auto Parent>
    ::ga2::gptr<void> initializeDerived(const DerivedTypeInfo &info, uint32_t entry, uint32_t parentEntry)
    {
        auto &caller = *::ga2::g_env.ctx;
        const uint32_t frame = lowWord(caller, 29) - 0x10u;
        setWord(caller, 29, frame);
        setWord(caller, 2, (info.object + 0x8000u) & 0xffff0000u);
        caller.pc = entry + 8u;
        ::ga2::store<uint64_t>(frame, scalar(caller, 16));
        setWord(caller, 16, info.object);
        caller.pc = entry + 0x10u;
        const uint32_t guard = ::ga2::load<uint32_t>(info.object);
        setWord(caller, 3, guard);
        enterDelaySlot(caller, entry + 0x14u);
        ::ga2::store<uint64_t>(frame + 8u, scalar(caller, 31));
        caller.in_delay_slot = false;

        if (guard == 0u)
        {
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            uint64_t epoch = scheduler.fiberEpoch();
            ::ga2::abi::setScalarReg(caller.r[31], entry + 0x24u);
            caller.pc = parentEntry;
            // The first JAL has a NOP delay slot, which stock leaves out.
            ::ga2::abi::spin(8u);
            const auto parent = Parent();
            auto &fromParent = *::ga2::g_env.ctx;
            setWord(fromParent, 2, parent.addr);
            fromParent.pc = entry + 0x24u;
            resumeCaller(scheduler, epoch);

            auto &beforeConstructor = *::ga2::g_env.ctx;
            setWord(beforeConstructor, 5, info.name);
            setWord(beforeConstructor, 6, info.parentObject);
            ::ga2::abi::setScalarReg(beforeConstructor.r[31], entry + 0x3cu);
            enterDelaySlot(beforeConstructor, entry + 0x34u);
            ::ga2::abi::setScalarReg(beforeConstructor.r[4], scalar(beforeConstructor, 16));
            beforeConstructor.in_delay_slot = false;
            beforeConstructor.pc = kAddr_Abi_SiTypeInfoInitialize;
            epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u);
            auto &constructor = *::ga2::g_env.ctx;
            const int32_t value = Abi_SiTypeInfoInitialize(scalar(constructor, 4),
                                                           lowWord(constructor, 5), lowWord(constructor, 6));
            auto &afterConstructor = *::ga2::g_env.ctx;
            setWord(afterConstructor, 2, static_cast<uint32_t>(value));
            afterConstructor.branch_pc = kAddr_Abi_SiTypeInfoInitialize;
            afterConstructor.pc = entry + 0x3cu;
            resumeCaller(scheduler, epoch);
        }

        auto &returned = *::ga2::g_env.ctx;
        const uint32_t result = lowWord(returned, 16);
        ::ga2::abi::setScalarReg(returned.r[2], scalar(returned, 16));
        const uint32_t liveFrame = lowWord(returned, 29);
        returned.pc = entry + 0x40u;
        ::ga2::abi::setScalarReg(returned.r[16], ::ga2::load<uint64_t>(liveFrame));
        returned.pc = entry + 0x44u;
        const uint64_t ra = ::ga2::load<uint64_t>(liveFrame + 8u);
        ::ga2::abi::setScalarReg(returned.r[31], ra);
        enterDelaySlot(returned, entry + 0x48u);
        setWord(returned, 29, liveFrame + 0x10u);
        returned.in_delay_slot = false;
        returned.pc = static_cast<uint32_t>(ra);
        return ::ga2::gptr<void>{result};
    }
}

// orig zettai 0x00298578, mugen-1 0x002b4a30, mugen-2 0x0029a088, eigou-1 0x002c2aa0, eigou-2 0x002b5ab0; cluster C06663
// Guarded initializer of the type_info object of __user_type_info: when its guard word (the object's first word) is zero,
// Common_TypeInfoTypeInfo (C06654) runs and Abi_SiTypeInfoInitialize (C05573) builds the object with its name string and the
// type_info object as base; returns the object.
::ga2::gptr<void> Common_UserTypeInfoTypeInfo_C06663()
{
    return initializeDerived<&Common_TypeInfoTypeInfo>(dataC06663, kAddr_Common_UserTypeInfoTypeInfo_C06663,
                                                       kAddr_Common_TypeInfoTypeInfo);
}
GA2_END_DISC_NS
