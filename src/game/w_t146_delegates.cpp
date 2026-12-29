// Wave t146, static delegate thunks C06267, C06292 .. C06295 and C06298: the shape of C06262 .. C06265 (src/game/w_t145_delegates.cpp), a record of
// three halfwords at a fixed address (+0 adjustment, +2 slot index (negative: call a fixed function), +4 vtable offset in the object) applied to
// the object in t0 (the fifth integer argument); the argument registers are shifted up by one and the adjusted object goes to a0.
// C06293 and C06294 exist on mugen-1, eigou-1 and eigou-2 only.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    constexpr uint32_t perDisc(uint32_t zettai, uint32_t mugen1, uint32_t mugen2, uint32_t eigou1, uint32_t eigou2)
    {
#if GA2_DISC_IS(ZETTAI)
        (void)mugen1; (void)mugen2; (void)eigou1; (void)eigou2;
        return zettai;
#elif GA2_DISC_IS(MUGEN_1)
        (void)zettai; (void)mugen2; (void)eigou1; (void)eigou2;
        return mugen1;
#elif GA2_DISC_IS(MUGEN_2)
        (void)zettai; (void)mugen1; (void)eigou1; (void)eigou2;
        return mugen2;
#elif GA2_DISC_IS(EIGOU_1)
        (void)zettai; (void)mugen1; (void)mugen2; (void)eigou2;
        return eigou1;
#else
        (void)zettai; (void)mugen1; (void)mugen2; (void)eigou1;
        return eigou2;
#endif
    }

    // Target and adjusted object of the record: index < 0 calls `fallback` with the object plus the adjustment; otherwise the object's
    // vtable (the word at object + the +4 halfword) entry index - 1 (8 bytes: function in the upper word, a further halfword
    // adjustment in the lower one) is the target. The original keeps ra at +0 of a 0x10 byte frame around the jalr.
    struct Resolved
    {
        uint32_t target;
        int32_t object; // object + offset (addu: wraps at 32 bits, sign-extended into a0)
    };
    Resolved resolve(uint32_t record, uint32_t fallback, uint32_t object)
    {
        const int32_t index = at<int16_t>(record + 2u);
        const int32_t adjust = at<int16_t>(record + 0u);
        uint32_t target;
        int32_t offset = adjust;
        if (index < 0)
        {
            target = fallback;
        }
        else
        {
            const uint32_t vtable = at<uint32_t>(object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(record + 4u))));
            const uint64_t entry = at<uint64_t>(vtable + (static_cast<uint32_t>(index) << 3) - 8u);
            target = static_cast<uint32_t>(entry >> 32);
            offset = static_cast<int32_t>(static_cast<int16_t>(entry & 0xffffu)) + adjust;
        }
        return {target, static_cast<int32_t>(object + static_cast<uint32_t>(offset))};
    }

    uint64_t callShiftedDelegate(uint32_t record, uint32_t fallback, uint32_t object, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
        const Resolved r = resolve(record, fallback, object);
        // C06267 uses jalr v0. A floating-point callback can leave v0 untouched.
        if (record == kData_Rec_C06267_t146)
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[2], static_cast<int32_t>(r.target));
        return ::ga2::call<uint64_t(int32_t, uint64_t, uint64_t, uint64_t, uint64_t)>(r.target, r.object, a0, a1, a2, a3);
    }
}

// orig zettai 0x002861f0, mugen-1 0x002a2050, mugen-2 0x00287cb0, eigou-1 0x002aefa0, eigou-2 0x002a30d0; cluster C06267
// descriptive name: the delegate record kData_Rec_C06267_t146 applied to the object in t0 with the arguments shifted up by one (the callee
// gets the adjusted object, a0, a1, a2, a3); index < 0 calls the fixed function (lui / addiu pair): zettai 0x147418, mugen-1 0x14a250, mugen-2 0x147cc0, eigou-1 0x146978, eigou-2 0x14ae18. Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06267(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06267_t146, perDisc(0x00147418u, 0x0014a250u, 0x00147cc0u, 0x00146978u, 0x0014ae18u), t0.addr, a0, a1, a2, a3);
}

// orig zettai 0x002869d0, mugen-1 0x002a2830, mugen-2 0x00288490, eigou-1 0x002af780, eigou-2 0x002a38b0; cluster C06292
// descriptive name: the delegate record kData_Rec_C06292_t146 applied to the object in t0 with the arguments shifted up by one (the callee
// gets the adjusted object, a0, a1, a2, a3); index < 0 calls the fixed function (lui / addiu pair): zettai 0x14f870, mugen-1 0x1531b8, mugen-2 0x1500d8, eigou-1 0x154d10, eigou-2 0x153dd0. Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06292(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06292_t146, perDisc(0x0014f870u, 0x001531b8u, 0x001500d8u, 0x00154d10u, 0x00153dd0u), t0.addr, a0, a1, a2, a3);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002a28c8, eigou-1 0x002af818, eigou-2 0x002a3948; cluster C06293
// descriptive name: the delegate record kData_Rec_C06293_t146 applied to the object in t0 with the arguments shifted up by one (the callee
// gets the adjusted object, a0, a1, a2, a3); index < 0 calls the fixed function (lui / addiu pair): mugen-1 0x153230, eigou-1 0x154d88, eigou-2 0x153e48. Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06293(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06293_t146, perDisc(0x00000000u, 0x00153230u, 0x00000000u, 0x00154d88u, 0x00153e48u), t0.addr, a0, a1, a2, a3);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002a2960, eigou-1 0x002af8b0, eigou-2 0x002a39e0; cluster C06294
// descriptive name: the delegate record kData_Rec_C06294_t146 applied to the object in t0 with the arguments shifted up by one (the callee
// gets the adjusted object, a0, a1, a2, a3); index < 0 calls the fixed function (lui / addiu pair): mugen-1 0x1533d0, eigou-1 0x154f28, eigou-2 0x153fe8. Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06294(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06294_t146, perDisc(0x00000000u, 0x001533d0u, 0x00000000u, 0x00154f28u, 0x00153fe8u), t0.addr, a0, a1, a2, a3);
}
#endif

// orig zettai 0x00286a68, mugen-1 0x002a29f8, mugen-2 0x00288528, eigou-1 0x002af948, eigou-2 0x002a3a78; cluster C06295
// descriptive name: the delegate record kData_Rec_C06295_t146 applied to the object in t0 with the arguments shifted up by one (the callee
// gets the adjusted object, a0, a1, a2, a3); index < 0 calls the fixed function (lui / addiu pair): zettai 0x14ebd0, mugen-1 0x153480, mugen-2 0x14f438, eigou-1 0x154fd8, eigou-2 0x154098. Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06295(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06295_t146, perDisc(0x0014ebd0u, 0x00153480u, 0x0014f438u, 0x00154fd8u, 0x00154098u), t0.addr, a0, a1, a2, a3);
}

// orig zettai 0x00286be8, mugen-1 0x002a2b78, mugen-2 0x002886a8, eigou-1 0x002afac8, eigou-2 0x002a3bf8; cluster C06298
// descriptive name: the delegate record kData_Rec_C06298_t146 applied to the object in t0 with the arguments shifted up by one (the callee
// gets the adjusted object, a0, a1, a2, a3); index < 0 calls the fixed function (lui / addiu pair): zettai 0x153e08, mugen-1 0x157d88, mugen-2 0x154700, eigou-1 0x159d38, eigou-2 0x158bf8. Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06298(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06298_t146, perDisc(0x00153e08u, 0x00157d88u, 0x00154700u, 0x00159d38u, 0x00158bf8u), t0.addr, a0, a1, a2, a3);
}
GA2_END_DISC_NS
