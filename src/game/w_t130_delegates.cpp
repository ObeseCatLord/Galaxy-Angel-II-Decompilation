// t130, game: the member-function delegate trampolines. A delegate holds an object pointer, a signed halfword `this` adjustment,
// a signed halfword slot index and a halfword (or pointer) naming either a virtual-table offset or a plain function; calling it
// adjusts the object, picks the target (index >= 0: slot index - 1 of the object's virtual table, whose 8 byte entry holds the
// function in the upper word and a further halfword adjustment in the lower one; index < 0: the plain function) and runs it
// through a jalr with the adjusted object in a0. Shapes: C06151 (callback word + argument), C06281 / C06592 (delegate inside the
// task object at +0x48..+0x50, name from the vtable slot 2 hint CDelegateTask<..>::vfn_2) and C06314 / C06559 / C06560 (the same
// delegate in a static record, the object arriving in t0, the fifth integer argument register).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t130.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The delegate whose pieces sit in the task object (C06281, C06592): index +0x4e, `this` adjustment +0x4c, object +0x48,
    // function (index < 0) +0x50 or vtable offset (index >= 0) +0x50 (a halfword in that case). The original keeps ra at +0 of
    // a 0x10 byte frame around the jalr.
    uint64_t callMemberDelegate(gptr<void> self)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
        const int32_t index = field<int16_t>(self, 0x4eu);
        const uint32_t object = field<uint32_t>(self, 0x48u);
        const int32_t adjust = field<int16_t>(self, 0x4cu);
        uint32_t target;
        int32_t offset = adjust;
        if (index < 0)
        {
            target = field<uint32_t>(self, 0x50u);
        }
        else
        {
            const uint32_t vtable = at<uint32_t>(object + static_cast<uint32_t>(static_cast<int32_t>(field<int16_t>(self, 0x50u))));
            const uint64_t entry = at<uint64_t>(vtable + (static_cast<uint32_t>(index) << 3) - 8u);
            target = static_cast<uint32_t>(entry >> 32);
            offset = static_cast<int32_t>(static_cast<int16_t>(entry & 0xffffu)) + adjust;
        }
        return ::ga2::call<uint64_t(int32_t)>(target, static_cast<int32_t>(object + static_cast<uint32_t>(offset)));
    }

    // The static-record form (C06314, C06559, C06560): record +0 adjustment, +2 index, +4 vtable offset halfword; the object
    // is t0; index < 0 calls the fixed function `fallback`.
    uint64_t callRecordDelegate(uint32_t record, uint32_t fallback, uint32_t object)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00, w114::kRa);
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
        return ::ga2::call<uint64_t(int32_t)>(target, static_cast<int32_t>(object + static_cast<uint32_t>(offset)));
    }
}

// orig zettai 0x00281898, mugen-1 0x0029d3f8, mugen-2 0x00283358, eigou-1 0x002aa178, eigou-2 0x0029e478; cluster C06151
// CCallbackDrawObj vtable slot 2 (db/vtables.tsv): the callback word +0x20, when non-zero, is called (jalr) with the argument
// word +0x24 (lw, sign-extended) in a0; the result is the callback's v0 (whole register), 0 without a callback. The original
// keeps ra at +0 of a 0x10 byte frame.
uint64_t CCallbackDrawObj_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t callback = field<uint32_t>(self, 0x20u);
    if (callback == 0u)
        return 0u;
    return ::ga2::call<uint64_t(int32_t)>(callback, field<int32_t>(self, 0x24u));
}

// orig zettai 0x002865b0, mugen-1 0x002a2410, mugen-2 0x00288070, eigou-1 0x002af360, eigou-2 0x002a3490; cluster C06281
// descriptive name (vtable slot 2 hint CDelegateTask<CScene_Adv>::vfn_2): runs the delegate stored in the task object (see
// callMemberDelegate); the result is the target's v0.
uint64_t Game_CallMemberDelegate_C06281(gptr<void> self)
{
    return callMemberDelegate(self);
}

// orig zettai 0x00294898, mugen-1 0x002b0d48, mugen-2 0x002963a8, eigou-1 0x002bed90, eigou-2 0x002b1dc8; cluster C06592
// descriptive name (vtable slot 2 hint CDelegateTask<AdvMode::CEventMode>::vfn_2): the same body as C06281.
uint64_t Game_CallMemberDelegate_C06592(gptr<void> self)
{
    return callMemberDelegate(self);
}

// orig zettai 0x00287000, mugen-1 0x002a3030, mugen-2 0x00288b10, eigou-1 0x002affa0, eigou-2 0x002a40b0; cluster C06314
// descriptive name: the delegate record kData_Rec_2decc8_t130 applied to the object in t0 (the fifth integer argument; a0-a3 are
// overwritten); index < 0 calls C01542 (Game_EmptyFn1542). Returns the target's v0.
uint64_t Game_CallStaticDelegate_C06314(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
    return callRecordDelegate(kData_Rec_2decc8_t130, kAddr_Game_EmptyFn1542, t0.addr);
}

// orig zettai 0x002938a0, mugen-1 0x002afd50, mugen-2 0x002953b0, eigou-1 0x002bdd98, eigou-2 0x002b0dd0; cluster C06559
// descriptive name: as C06314 with the record kData_Rec_2e4d18_t130; index < 0 calls the function of cluster C03405 (zettai
// 0x1d5ff8: lui 0x1d / addiu 0x5ff8; mugen-1 0x1ee238, mugen-2 0x1d7aa0, eigou-1 0x1f82e8, eigou-2 0x1eee18).
uint64_t Game_CallStaticDelegate_C06559(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x001d5ff8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x001ee238u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x001d7aa0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x001f82e8u;
#else
    constexpr uint32_t kFallback = 0x001eee18u;
#endif
    return callRecordDelegate(kData_Rec_2e4d18_t130, kFallback, t0.addr);
}

// orig zettai 0x00293918, mugen-1 0x002afdc8, mugen-2 0x00295428, eigou-1 0x002bde10, eigou-2 0x002b0e48; cluster C06560
// descriptive name: as C06314 with the record kData_Rec_2e4d20_t130; index < 0 calls the function of cluster C03380 (zettai
// 0x1d5600: lui 0x1d / addiu 0x5600; mugen-1 0x1ed838, mugen-2 0x1d70a8, eigou-1 0x1f78e8, eigou-2 0x1ee418).
uint64_t Game_CallStaticDelegate_C06560(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x001d5600u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x001ed838u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x001d70a8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x001f78e8u;
#else
    constexpr uint32_t kFallback = 0x001ee418u;
#endif
    return callRecordDelegate(kData_Rec_2e4d20_t130, kFallback, t0.addr);
}
GA2_END_DISC_NS
