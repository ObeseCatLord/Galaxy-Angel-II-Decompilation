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

#define GA2_DERIVED_RTTI(id, object, name, parentObject) \
    constexpr DerivedTypeInfo id{object, name, parentObject};
#include "w_derived_rtti_addresses.inc"
#undef GA2_DERIVED_RTTI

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

#define GA2_DERIVED_RTTI(name, parent, data) \
    ::ga2::gptr<void> name() \
    { \
        return initializeDerived<&parent>(data, kAddr_##name, kAddr_##parent); \
    }
#include "w_derived_rtti_wrappers.inc"
#undef GA2_DERIVED_RTTI
GA2_END_DISC_NS
