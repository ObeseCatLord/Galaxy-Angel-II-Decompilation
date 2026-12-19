// Wave t133, static delegate thunks (the same record shape as C06314 / C06559 / C06560, src/game/w_t130_delegates.cpp): a record of three
// halfwords at a fixed address (+0 adjustment of the object, +2 slot index, negative: call a fixed function, +4 vtable offset in the
// object) applied to the object in t0 (the fifth integer argument). C06286 passes only the adjusted object; C06240, C06287 and C06297
// shift the four argument registers up by one (a1 = a0, a2 = a1, a3 = a2, t0 = a3) and put the adjusted object in a0.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t133.h"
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

    // Target and adjusted object of the record: index < 0 calls `fallback` with the object plus the adjustment; otherwise the
    // object's vtable (the word at object + the +4 halfword) entry index - 1 (8 bytes: function in the upper word, a further
    // halfword adjustment in the lower one) is the target. The original keeps ra at +0 of a 0x10 byte frame around the jalr.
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

    uint64_t callRecordDelegate(uint32_t record, uint32_t fallback, uint32_t object)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
        const Resolved r = resolve(record, fallback, object);
        return ::ga2::call<uint64_t(int32_t)>(r.target, r.object);
    }

    uint64_t callShiftedDelegate(uint32_t record, uint32_t fallback, uint32_t object, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
        const Resolved r = resolve(record, fallback, object);
        return ::ga2::call<uint64_t(int32_t, uint64_t, uint64_t, uint64_t, uint64_t)>(r.target, r.object, a0, a1, a2, a3);
    }
}

// orig zettai 0x00285ad0, mugen-1 0x002a18e0, mugen-2 0x00287590, eigou-1 0x002ae660, eigou-2 0x002a2960; cluster C06240
// descriptive name: the delegate record kData_Rec_C06240_t133 applied to the object in t0 with the arguments shifted up by one
// (the callee gets the adjusted object, a0, a1, a2, a3); index < 0 calls the function of cluster C01019 (zettai 0x13c5b0: lui
// 0x14 / addiu -0x3a50; mugen-1 0x13d708, mugen-2 0x13d0f8, eigou-1 0x13d388, eigou-2 0x13e4d0). Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06240(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06240_t133, perDisc(0x0013c5b0u, 0x0013d708u, 0x0013d0f8u, 0x0013d388u, 0x0013e4d0u), t0.addr,
                               a0, a1, a2, a3);
}

// orig zettai 0x00286758, mugen-1 0x002a25b8, mugen-2 0x00288218, eigou-1 0x002af508, eigou-2 0x002a3638; cluster C06286
// descriptive name: as C06314 (the object in t0, a0-a3 overwritten) with the record kData_Rec_C06286_t133; index < 0 calls the
// function of cluster C01283 (zettai 0x14be38: lui 0x15 / addiu -0x41c8; mugen-1 0x14f370, mugen-2 0x14c6a0, eigou-1 0x150bf8,
// eigou-2 0x14ff88).
uint64_t Game_CallStaticDelegate_C06286(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0; (void)a1; (void)a2; (void)a3;
    return callRecordDelegate(kData_Rec_C06286_t133, perDisc(0x0014be38u, 0x0014f370u, 0x0014c6a0u, 0x00150bf8u, 0x0014ff88u), t0.addr);
}

// orig zettai 0x002867d0, mugen-1 0x002a2630, mugen-2 0x00288290, eigou-1 0x002af580, eigou-2 0x002a36b0; cluster C06287
// descriptive name: as C06240 with the record kData_Rec_C06287_t133; index < 0 calls the function of cluster C01300: zettai 0x14d890
// (lui 0x15 / addiu -0x2770), mugen-1 0x150db8, mugen-2 0x14e0f8, eigou-1 0x152628, eigou-2 0x1519d0.
uint64_t Game_CallStaticDelegateShifted_C06287(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06287_t133, perDisc(0x0014d890u, 0x00150db8u, 0x0014e0f8u, 0x00152628u, 0x001519d0u), t0.addr,
                               a0, a1, a2, a3);
}

// orig zettai 0x00286b50, mugen-1 0x002a2ae0, mugen-2 0x00288610, eigou-1 0x002afa30, eigou-2 0x002a3b60; cluster C06297
// descriptive name: as C06240 with the record kData_Rec_C06297_t133; index < 0 calls the function of cluster C01352 at zettai 0x152b88 (lui 0x15 /
// addiu 0x2b88), mugen-1 0x156968, mugen-2 0x153470, eigou-1 0x158950 (lui 0x16), eigou-2 0x157800.
uint64_t Game_CallStaticDelegateShifted_C06297(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06297_t133, perDisc(0x00152b88u, 0x00156968u, 0x00153470u, 0x00158950u, 0x00157800u), t0.addr,
                               a0, a1, a2, a3);
}

GA2_END_DISC_NS
