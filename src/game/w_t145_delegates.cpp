// Wave t145, static delegate thunks C06262 .. C06265 (the shape of C06240 / C06287 / C06297, src/game/w_t133_delegates.cpp): a record of
// three halfwords at a fixed address (+0 adjustment of the object, +2 slot index, negative: call a fixed function, +4 vtable offset in
// the object) applied to the object in t0 (the fifth integer argument). The four argument registers are shifted up by one (a1 = a0,
// a2 = a1, a3 = a2, t0 = a3) and the adjusted object goes to a0. C06262 and C06263 exist on eigou-1 only.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t145.h"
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
        return ::ga2::call<uint64_t(int32_t, uint64_t, uint64_t, uint64_t, uint64_t)>(r.target, r.object, a0, a1, a2, a3);
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x002aecc8; cluster C06262
// descriptive name: the delegate record kData_Rec_C06262_t145 applied to the object in t0 with the arguments shifted up by one (the
// callee gets the adjusted object, a0, a1, a2, a3); index < 0 calls the function of cluster C01169 (eigou-1 0x14a730: lui 0x15 /
// addiu -0x58d0). Returns the target's v0.
uint64_t Game_CallStaticDelegateShifted_C06262(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06262_t145, 0x0014a730u, t0.addr, a0, a1, a2, a3);
}

// orig eigou-1 0x002aed60; cluster C06263
// descriptive name: as C06262 with the record kData_Rec_C06263_t145; index < 0 calls the function of cluster C01110 (eigou-1 0x142e30:
// lui 0x14 / addiu 0x2e30).
uint64_t Game_CallStaticDelegateShifted_C06263(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06263_t145, 0x00142e30u, t0.addr, a0, a1, a2, a3);
}
#endif

// orig zettai 0x00286048, mugen-1 0x002a1ea8, mugen-2 0x00287b08, eigou-1 0x002aedf8, eigou-2 0x002a2f28; cluster C06264
// descriptive name: as C06262 with the record kData_Rec_C06264_t145; index < 0 calls the function of cluster C01198: zettai 0x1470f8
// (lui 0x14 / addiu 0x70f8), mugen-1 0x149f30, mugen-2 0x1479a0, eigou-1 0x14b3d8, eigou-2 0x14aaf8.
uint64_t Game_CallStaticDelegateShifted_C06264(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06264_t145, perDisc(0x001470f8u, 0x00149f30u, 0x001479a0u, 0x0014b3d8u, 0x0014aaf8u), t0.addr,
                               a0, a1, a2, a3);
}

// orig zettai 0x002860e0, mugen-1 0x002a1f40, mugen-2 0x00287ba0, eigou-1 0x002aee90, eigou-2 0x002a2fc0; cluster C06265
// descriptive name: as C06262 with the record kData_Rec_C06265_t145; index < 0 calls the function of cluster C01129: zettai 0x1427b0
// (lui 0x14 / addiu 0x27b0), mugen-1 0x144ad8, mugen-2 0x1430f0, eigou-1 0x145b78, eigou-2 0x145620.
uint64_t Game_CallStaticDelegateShifted_C06265(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    return callShiftedDelegate(kData_Rec_C06265_t145, perDisc(0x001427b0u, 0x00144ad8u, 0x001430f0u, 0x00145b78u, 0x00145620u), t0.addr,
                               a0, a1, a2, a3);
}
GA2_END_DISC_NS
