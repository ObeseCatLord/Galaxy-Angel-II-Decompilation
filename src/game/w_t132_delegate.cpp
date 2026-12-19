// Wave t132, game: the member-function delegate trampoline of CDelegateTask<CScene_AngelSelect> (C06289). Same shape as
// C06281 / C06592 (src/game/w_t130_delegates.cpp): the delegate sits in the task object at +0x48 (object), +0x4c (this
// adjustment halfword), +0x4e (slot index halfword) and +0x50 (function when the index is negative, else the vtable offset halfword).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t132.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // The static-record form (C06580, C06640, C06653; as C06314 in src/game/w_t130_delegates.cpp): record +0 adjustment halfword, +2
    // slot index halfword, +4 vtable offset halfword; the object is t0 (the fifth integer argument; a0-a3 are overwritten). Index < 0
    // calls the fixed function `fallback` with the object + adjustment; index >= 0 takes the entry (index * 8 - 8) of the vtable
    // whose pointer is the word at object + the record's offset: upper word the function, low halfword added to the adjustment.
    uint64_t callRecordDelegate(uint32_t record, uint32_t fallback, uint32_t object)
    {
        using ::ga2::at;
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

// orig zettai 0x002868c0, mugen-1 0x002a2720, mugen-2 0x00288380, eigou-1 0x002af670, eigou-2 0x002a37a0; cluster C06289
// descriptive name (vtable slot 2 hint CDelegateTask<CScene_AngelSelect>::vfn_2): index < 0 calls the function word +0x50 with the
// object +0x48 plus the adjustment +0x4c; index >= 0 takes the entry (index * 8 - 8) of the object's vtable (word at object + the
// halfword +0x50), whose upper word is the function and whose low halfword is added to the adjustment. The call is a jalr with the
// adjusted object in a0; the result is the callee's whole v0. The original keeps ra at +0 of a 0x10 byte frame.
uint64_t Game_CallMemberDelegate_C06289(::ga2::gptr<void> self)
{
    using ::ga2::at;
    using ::ga2::field;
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

// orig zettai 0x00294468, mugen-1 0x002b0918, mugen-2 0x00295f78, eigou-1 0x002be960, eigou-2 0x002b1998; cluster C06580
// descriptive name: the static delegate record Rec_2e5088_t132 (data_addr_wave_t132) applied to the object in t0 (the fifth integer argument; a0-a3
// are overwritten); index < 0 calls the function of cluster C03567 (zettai 0x001dd5c8, mugen-1 0x001f5c50, mugen-2 0x001df070, eigou-1 0x002000a0, eigou-2 0x001f6830). Returns the
// target's v0. As C06314 (src/game/w_t130_delegates.cpp).
uint64_t Game_CallStaticDelegate_C06580(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, ::ga2::gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x001dd5c8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x001f5c50u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x001df070u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x002000a0u;
#else
    constexpr uint32_t kFallback = 0x001f6830u;
#endif
    return callRecordDelegate(kData_Rec_2e5088_t132, kFallback, t0.addr);
}

// orig zettai 0x00297168, mugen-1 0x002b3620, mugen-2 0x00298c78, eigou-1 0x002c1690, eigou-2 0x002b46a0; cluster C06640
// descriptive name: the static delegate record Rec_2e6570_t132 (data_addr_wave_t132) applied to the object in t0 (the fifth integer argument; a0-a3
// are overwritten); index < 0 calls the function of cluster C04175 (zettai 0x00204288, mugen-1 0x0021d9b8, mugen-2 0x00205d30, eigou-1 0x0022a670, eigou-2 0x0021ea28). Returns the
// target's v0. As C06314 (src/game/w_t130_delegates.cpp).
uint64_t Game_CallStaticDelegate_C06640(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, ::ga2::gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x00204288u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x0021d9b8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x00205d30u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x0022a670u;
#else
    constexpr uint32_t kFallback = 0x0021ea28u;
#endif
    return callRecordDelegate(kData_Rec_2e6570_t132, kFallback, t0.addr);
}

// orig zettai 0x002982e8, mugen-1 0x002b47a0, mugen-2 0x00299df8, eigou-1 0x002c2810, eigou-2 0x002b5820; cluster C06653
// descriptive name: the static delegate record Rec_2e6960_t132 (data_addr_wave_t132) applied to the object in t0 (the fifth integer argument; a0-a3
// are overwritten); index < 0 calls the function of cluster C04206 (zettai 0x00206cc8, mugen-1 0x00220470, mugen-2 0x00208778, eigou-1 0x0022d150, eigou-2 0x002214e0). Returns the
// target's v0. As C06314 (src/game/w_t130_delegates.cpp).
uint64_t Game_CallStaticDelegate_C06653(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, ::ga2::gptr<void> t0)
{
    (void)a0;
    (void)a1;
    (void)a2;
    (void)a3;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFallback = 0x00206cc8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFallback = 0x00220470u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFallback = 0x00208778u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFallback = 0x0022d150u;
#else
    constexpr uint32_t kFallback = 0x002214e0u;
#endif
    return callRecordDelegate(kData_Rec_2e6960_t132, kFallback, t0.addr);
}

GA2_END_DISC_NS
