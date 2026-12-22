// t164: three guarded RTTI initializers, in the machine-state form of the earlier ones: C06315 (user_type_info, the shape of
// C06065, w_derived_rtti_parents.cpp) and C06495 / C06510 (si_type_info below __tf10CSLGCamera, the shape of C06508,
// w_call_o4.cpp). Each JAL costs its 8 cycle dispatch checkpoint; a parked callee returns through another dispatcher pass.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t164.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t scalar164(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }
    uint32_t low164(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[reg]));
    }
    void putScalar164(R5900Context &ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], value);
    }
    void putWord164(R5900Context &ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<int32_t>(value));
    }
    // The LUI half of a LUI / ADDIU pair that builds `address`.
    uint32_t upper164(uint32_t address) { return (address + 0x8000u) & 0xffff0000u; }

    void delaySlot164(R5900Context &ctx, uint32_t branch)
    {
        ctx.branch_pc = branch;
        ctx.pc = branch + 4u;
        ctx.in_delay_slot = true;
    }
    void resume164(EeScheduler &scheduler, uint64_t epoch)
    {
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(::ga2::g_env.ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    // The common prologue: 0x10 byte frame, s0 = object, v1 = its guard word; ra is stored in the guard branch's delay slot.
    struct Guarded164
    {
        uint32_t frame;
        uint32_t guard;
    };
    Guarded164 enter164(uint32_t object, uint32_t branch, bool objectInA0)
    {
        R5900Context &ctx = *::ga2::g_env.ctx;
        const uint32_t frame = low164(ctx, 29) - 0x10u;
        putWord164(ctx, 29, frame);
        putWord164(ctx, 2, upper164(object));
        ::ga2::store<uint64_t>(frame, scalar164(ctx, 16));
        putWord164(ctx, 16, object);
        const uint32_t guard = ::ga2::load<uint32_t>(object);
        putWord164(ctx, 3, guard);
        if (objectInA0)
            putWord164(ctx, 4, object); // daddu a0,s0,zero before the branch
        delaySlot164(ctx, branch);
        ::ga2::store<uint64_t>(frame + 8u, scalar164(ctx, 31));
        ctx.in_delay_slot = false;
        return {frame, guard};
    }
    // v0 = s0, s0 / ra restored, jr at `jr` with the stack release in its delay slot.
    gptr<void> leave164(uint32_t object, uint32_t frame, uint32_t jr)
    {
        R5900Context &ctx = *::ga2::g_env.ctx;
        putScalar164(ctx, 2, scalar164(ctx, 16));
        putScalar164(ctx, 16, ::ga2::load<uint64_t>(frame));
        putScalar164(ctx, 31, ::ga2::load<uint64_t>(frame + 8u));
        const uint64_t ra = scalar164(ctx, 31);
        delaySlot164(ctx, jr);
        putWord164(ctx, 29, frame + 0x10u);
        ctx.in_delay_slot = false;
        ctx.pc = static_cast<uint32_t>(ra);
        return gptr<void>(object);
    }

    gptr<void> initializeUserType164(uint32_t object, uint32_t name, uint32_t entry)
    {
        const Guarded164 state = enter164(object, entry + 0x18u, true);
        if (state.guard == 0u)
        {
            R5900Context &ctx = *::ga2::g_env.ctx;
            putWord164(ctx, 5, name);
            putScalar164(ctx, 31, entry + 0x2cu);
            ctx.branch_pc = entry + 0x24u;
            ctx.pc = kAddr___user_type_info___user_type_info;
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            const uint64_t epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u);
            __user_type_info___user_type_info(object, name);
            R5900Context &after = *::ga2::g_env.ctx;
            putWord164(after, 2, ::ga2::load<uint32_t>(object + 4u)); // C05574 leaves the vtable word in v0
            after.branch_pc = kAddr___user_type_info___user_type_info;
            after.pc = entry + 0x2cu;
            resume164(scheduler, epoch);
        }
        return leave164(object, state.frame, entry + 0x38u);
    }

    gptr<void> initializeCameraType164(uint32_t object, uint32_t name, uint32_t entry)
    {
        const uint32_t parent = kData_Obj_CslgCamera_t164;
        const Guarded164 state = enter164(object, entry + 0x14u, false);
        if (state.guard == 0u)
        {
            auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
            R5900Context &first = *::ga2::g_env.ctx;
            putScalar164(first, 31, entry + 0x24u);
            first.branch_pc = entry + 0x1cu;
            first.pc = kAddr_Common_DerivedTypeInfo_C06427;
            uint64_t epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u);
            (void)Common_DerivedTypeInfo_C06427();
            R5900Context &between = *::ga2::g_env.ctx;
            putWord164(between, 2, parent);
            between.pc = entry + 0x24u;
            resume164(scheduler, epoch);

            R5900Context &second = *::ga2::g_env.ctx;
            putWord164(second, 5, name);
            putWord164(second, 6, parent);
            putScalar164(second, 31, entry + 0x3cu);
            delaySlot164(second, entry + 0x34u);
            putScalar164(second, 4, scalar164(second, 16));
            second.in_delay_slot = false;
            second.pc = kAddr_Abi_SiTypeInfoInitialize;
            epoch = scheduler.fiberEpoch();
            ::ga2::abi::spin(8u);
            R5900Context &callee = *::ga2::g_env.ctx;
            const int32_t result = Abi_SiTypeInfoInitialize(scalar164(callee, 4), low164(callee, 5), low164(callee, 6));
            R5900Context &after = *::ga2::g_env.ctx;
            putWord164(after, 2, static_cast<uint32_t>(result));
            after.branch_pc = kAddr_Abi_SiTypeInfoInitialize;
            after.pc = entry + 0x3cu;
            resume164(scheduler, epoch);
        }
        return leave164(object, state.frame, entry + 0x48u);
    }
}

// orig zettai 0x00290810, mugen-1 0x002a30a8, mugen-2 0x00292320, eigou-1 0x002b0018, eigou-2 0x002a4128; cluster C06315
// RTTI name hint __tf11CHGObjAnime: guarded user_type_info initialization through C05574; returns the object.
gptr<void> __tf11CHGObjAnime_C06315()
{
    return initializeUserType164(kData_Obj_C06315_t164, kData_Str_C06315_Name_t164, kAddr___tf11CHGObjAnime_C06315);
}

// orig zettai 0x002901d0, mugen-1 0x002ac708, mugen-2 0x00291ce0, eigou-1 0x002ba750, eigou-2 0x002ad788; cluster C06495
// RTTI name hint __tf14CMapViewCamera: parent C06427 (__tf10CSLGCamera), then si_type_info (C05573); returns the object.
gptr<void> __tf14CMapViewCamera_C06495()
{
    return initializeCameraType164(kData_Obj_C06495_t164, kData_Str_C06495_Name_t164, kAddr___tf14CMapViewCamera_C06495);
}

// orig zettai 0x00290618, mugen-1 0x002acb40, mugen-2 0x00292128, eigou-1 0x002bab88, eigou-2 0x002adbc0; cluster C06510
// RTTI name hint __tf18CHyperWeaponCamera: the same shape as C06495.
gptr<void> __tf18CHyperWeaponCamera_C06510()
{
    return initializeCameraType164(kData_Obj_C06510_t164, kData_Str_C06510_Name_t164, kAddr___tf18CHyperWeaponCamera_C06510);
}
GA2_END_DISC_NS
