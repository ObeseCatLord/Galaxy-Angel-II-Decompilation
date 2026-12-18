// Wave t64, common: the RTTI initializer of CEnemyUnitModel (cluster C06466, RTTI name hint __tf15CEnemyUnitModel). It has the 0x74
// byte shape of Common_DeviceControllerTypeInfo (w_derived_rtti_parents.cpp, C06132): the class object's guard word zero runs the
// parent's one-time user_type_info constructor (when its own guard word is zero) and the si_type_info constructor, and the
// address of the class object is returned. The two generated JAL dispatch charges (8 cycles each) and the machine state the stock
// code leaves are represented explicitly as in that file. Every number is taken from the disc's listing (lui / addiu pairs).
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    using ::ga2::field;
    struct RttiInitAddresses
    {
        uint32_t gpHigh;       // lui of the class object (s2)
        int32_t derivedDisp;   // its addiu
        uint32_t parentHigh;   // lui of the parent object (v0)
        int32_t parentDisp;    // its addiu
        uint32_t parentName;   // lui / addiu of the parent name argument
        uint32_t derivedName;  // lui / addiu of the class name argument
    };

#if GA2_DISC_IS(ZETTAI)
    constexpr RttiInitAddresses kEnemyUnitModel{0x00840000u, -0x7178, 0x004E0000u, 0x6590, 0x002E2688u, 0x002E2698u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr RttiInitAddresses kEnemyUnitModel{0x00550000u, 0x69D8, 0x00500000u, 0x4118, 0x002FFBB0u, 0x002FFBC0u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr RttiInitAddresses kEnemyUnitModel{0x00840000u, -0x54E8, 0x004F0000u, -0x7DF0, 0x002E4328u, 0x002E4338u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr RttiInitAddresses kEnemyUnitModel{0x00560000u, 0x5278, 0x00510000u, 0x2998, 0x0030E110u, 0x0030E120u};
#else
    constexpr RttiInitAddresses kEnemyUnitModel{0x00550000u, 0x7E58, 0x00500000u, 0x5598, 0x00300FE0u, 0x00300FF0u};
#endif

    uint64_t guardedRttiScalar(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint64_t guardedRttiSignExtendWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void guardedRttiPutScalar(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }

    uint32_t guardedRttiAddiuWord(uint32_t base, int32_t displacement)
    {
        return base + static_cast<uint32_t>(displacement);
    }

    void saveRttiCallerFrame(R5900Context &ctx, uint32_t stack)
    {
        ::ga2::store<uint64_t>(stack + 0x10u, guardedRttiScalar(ctx, 18));
        ::ga2::store<uint64_t>(stack + 8u, guardedRttiScalar(ctx, 17));
        ::ga2::store<uint64_t>(stack, guardedRttiScalar(ctx, 16));
        // The stock branch delay slot at the first bnez stores ra.
        ::ga2::store<uint64_t>(stack + 0x18u, guardedRttiScalar(ctx, 31));
    }

    void restoreRttiCallerFrame(R5900Context &ctx, uint32_t stack, uint32_t entryStack)
    {
        guardedRttiPutScalar(ctx, 16, ::ga2::load<uint64_t>(stack));
        guardedRttiPutScalar(ctx, 17, ::ga2::load<uint64_t>(stack + 8u));
        guardedRttiPutScalar(ctx, 18, ::ga2::load<uint64_t>(stack + 0x10u));
        guardedRttiPutScalar(ctx, 31, ::ga2::load<uint64_t>(stack + 0x18u));
        guardedRttiPutScalar(ctx, 29, guardedRttiSignExtendWord(entryStack)); // JR delay slot restores sp.
    }

    // The native C05574 is void, but stock C05574 leaves the vtable address in v0. Set up the full guest call state
    // before spin(8): its scheduler checkpoint is the stock JAL dispatch point with the delay slot already executed.
    void callUserTypeInfo(uint32_t parent, uint32_t parentName, uint32_t targetPc, uint32_t returnPc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        guardedRttiPutScalar(*ctx, 4, guardedRttiSignExtendWord(parent));
        guardedRttiPutScalar(*ctx, 5, guardedRttiSignExtendWord(parentName));
        guardedRttiPutScalar(*ctx, 31, guardedRttiSignExtendWord(returnPc));
        ctx->branch_pc = returnPc - 8u;
        ctx->pc = targetPc;
        PS2Runtime *const runtime = ::ga2::g_env.runtime;
        EeScheduler *const scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        const uint64_t epoch = scheduler ? scheduler->fiberEpoch() : 0u;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx; // A served checkpoint may restore the live thread context.
        __user_type_info___user_type_info(parent, parentName);
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(field<uint32_t>(gptr<void>(parent), 4)));
        ctx->pc = returnPc;
        // Stock resumes this caller through another charged dispatcher pass after a parked JAL.
        if (scheduler && scheduler->fiberEpoch() != epoch && !scheduler->fiberVirtualPass(ctx))
        {
            scheduler->fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    }

    // C05573 is value-returning and its i32 result is exactly the stock v0 after its JR delay slot.
    void callSiTypeInfo(uint32_t derived, uint32_t derivedName, uint32_t parent, uint32_t targetPc, uint32_t returnPc, uint64_t callerEpoch)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        guardedRttiPutScalar(*ctx, 4, guardedRttiSignExtendWord(derived));
        guardedRttiPutScalar(*ctx, 5, guardedRttiSignExtendWord(derivedName));
        guardedRttiPutScalar(*ctx, 6, guardedRttiSignExtendWord(parent));
        guardedRttiPutScalar(*ctx, 31, guardedRttiSignExtendWord(returnPc));
        ctx->branch_pc = returnPc - 8u;
        ctx->pc = targetPc;
        PS2Runtime *const runtime = ::ga2::g_env.runtime;
        EeScheduler *const scheduler = runtime ? &runtime->eeScheduler() : nullptr;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx; // A served checkpoint may restore the live thread context.
        const int32_t result = Abi_SiTypeInfoInitialize(derived, derivedName, parent);
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(static_cast<uint32_t>(result)));
        ctx->pc = returnPc;
        // If the first JAL parked, its continuation ends immediately after this
        // second JAL. The epilogue then needs its own dispatcher pass even
        // when the constructor itself returned without interruption.
        if (scheduler && scheduler->fiberEpoch() != callerEpoch && !scheduler->fiberVirtualPass(ctx))
        {
            scheduler->fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
        ctx = ::ga2::g_env.ctx;
    }

    gptr<void> initializeOneDerivedType(const RttiInitAddresses &addresses, uint32_t entryPc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t entryStack = static_cast<uint32_t>(guardedRttiScalar(*ctx, 29));
        const uint32_t stack = guardedRttiAddiuWord(entryStack, -0x20);
        guardedRttiPutScalar(*ctx, 29, guardedRttiSignExtendWord(stack));
        saveRttiCallerFrame(*ctx, stack);

        // The caller's LUI/ADDIU pair builds s2/s1; lw is signed and the branch tests the full sign-extended word.
        guardedRttiPutScalar(*ctx, 18, guardedRttiSignExtendWord(addresses.gpHigh));
        const uint32_t derived = guardedRttiAddiuWord(addresses.gpHigh, addresses.derivedDisp);
        guardedRttiPutScalar(*ctx, 17, guardedRttiSignExtendWord(derived));
        const int32_t derivedGuard = field<int32_t>(gptr<void>(derived), 0);
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(static_cast<uint32_t>(derivedGuard)));

        if (derivedGuard == 0)
        {
            const uint32_t parent = guardedRttiAddiuWord(addresses.parentHigh, addresses.parentDisp);
            guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(addresses.parentHigh));
            guardedRttiPutScalar(*ctx, 16, guardedRttiSignExtendWord(parent));
            const int32_t parentGuard = field<int32_t>(gptr<void>(parent), 0);
            guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(static_cast<uint32_t>(parentGuard)));
            // bnez's delay slot moves s0 to a0 on both paths.
            guardedRttiPutScalar(*ctx, 4, guardedRttiSignExtendWord(parent));
            auto *runtime = ::ga2::g_env.runtime;
            const uint64_t callerEpoch = runtime ? runtime->eeScheduler().fiberEpoch() : 0u;
            if (parentGuard == 0)
            {
                const uint32_t firstJal = entryPc + 0x3cu;
                callUserTypeInfo(parent, addresses.parentName,
                                 kAddr___user_type_info___user_type_info, firstJal + 8u);
            }
            // The stock caller prepares a0/a1/a2 and executes the JAL delay-slot ADDIU before dispatch.
            const uint32_t secondJal = entryPc + 0x50u;
            callSiTypeInfo(derived, addresses.derivedName, parent,
                           kAddr_Abi_SiTypeInfoInitialize, secondJal + 8u, callerEpoch);
        }

        // Both the initialized and constructed paths return the address assembled in v0 by addiu s2, displacement.
        ctx = ::ga2::g_env.ctx;
        guardedRttiPutScalar(*ctx, 2, guardedRttiSignExtendWord(derived));
        restoreRttiCallerFrame(*ctx, stack, entryStack);
        ctx->pc = static_cast<uint32_t>(guardedRttiScalar(*ctx, 31));
        ctx->branch_pc = entryPc + 0x6cu; // JR ra instruction in the 0x74-byte stock body.
        ctx->in_delay_slot = false;
        return gptr<void>(derived);
    }
}

// orig zettai 0x0028f578, mugen-1 0x002abad8, mugen-2 0x00291088, eigou-1 0x002b9b20, eigou-2 0x002acb58; cluster C06466
// Initializes __tf15CEnemyUnitModel (the RTTI name hint); the class names come from the recovered __tf symbol.
gptr<void> __tf15CEnemyUnitModel_C06466()
{
    return initializeOneDerivedType(kEnemyUnitModel, kAddr___tf15CEnemyUnitModel_C06466);
}

GA2_END_DISC_NS
