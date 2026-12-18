// Wave t95, lib: the guarded RTTI initializers of the type_info objects of __si_type_info (C06666, name hint __tf14__si_type_info) and
// __class_type_info (C06668, name hint __tf17__class_type_info). Same body as the guarded initializers of w_derived_rtti.cpp and
// w_t81_rtti.cpp, with the base object built by C06663 (Common_UserTypeInfoTypeInfo_C06663, the __user_type_info initializer): when the
// object's guard word (its first word) is zero, C06663 runs and Abi_SiTypeInfoInitialize (C05573) builds the object with its name string
// and the base object (C06663's object); returns the object. The helper below is a copy of w_t81_rtti.cpp's (its own anonymous
// namespace); the per-disc operands (object, name, base) are the lui / addiu pairs of each disc's listing.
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
    constexpr DerivedTypeInfo dataC06666{0x00839880u, 0x004e5058u, 0x00839870u};
    constexpr DerivedTypeInfo dataC06668{0x00839890u, 0x004e5070u, 0x00839870u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr DerivedTypeInfo dataC06666{0x00557440u, 0x00502c28u, 0x00557430u};
    constexpr DerivedTypeInfo dataC06668{0x00557450u, 0x00502c40u, 0x00557430u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr DerivedTypeInfo dataC06666{0x0083b510u, 0x004e6cf8u, 0x0083b500u};
    constexpr DerivedTypeInfo dataC06668{0x0083b520u, 0x004e6d10u, 0x0083b500u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr DerivedTypeInfo dataC06666{0x00565ce0u, 0x00511498u, 0x00565cd0u};
    constexpr DerivedTypeInfo dataC06668{0x00565cf0u, 0x005114b0u, 0x00565cd0u};
#else // EIGOU_2
    constexpr DerivedTypeInfo dataC06666{0x005588c0u, 0x005040b8u, 0x005588b0u};
    constexpr DerivedTypeInfo dataC06668{0x005588d0u, 0x005040d0u, 0x005588b0u};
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

// orig zettai 0x00298700, mugen-1 0x002b4bb8, mugen-2 0x0029a210, eigou-1 0x002c2c28, eigou-2 0x002b5c38; cluster C06666
// Guarded initializer of the type_info object of __si_type_info (name hint __tf14__si_type_info): see the file header.
::ga2::gptr<void> Common_SiTypeInfoTypeInfo_C06666()
{
    return initializeDerived<&Common_UserTypeInfoTypeInfo_C06663>(dataC06666, kAddr_Common_SiTypeInfoTypeInfo_C06666,
                                                                  kAddr_Common_UserTypeInfoTypeInfo_C06663);
}

// orig zettai 0x002987d0, mugen-1 0x002b4c88, mugen-2 0x0029a2e0, eigou-1 0x002c2cf8, eigou-2 0x002b5d08; cluster C06668
// Guarded initializer of the type_info object of __class_type_info (name hint __tf17__class_type_info): see the file header.
::ga2::gptr<void> Common_ClassTypeInfoTypeInfo_C06668()
{
    return initializeDerived<&Common_UserTypeInfoTypeInfo_C06663>(dataC06668, kAddr_Common_ClassTypeInfoTypeInfo_C06668,
                                                                  kAddr_Common_UserTypeInfoTypeInfo_C06663);
}
GA2_END_DISC_NS
