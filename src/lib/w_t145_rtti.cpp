// t145, lib: the libstdc++ type-info virtuals __user_type_info::vfn_3 (C05578) and __si_type_info::vfn_4 (C05582). The names come from
// the vtable names (RTTI, db/vtables.tsv); every number that differs between the discs is a callee address, taken by the call.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x263190, mugen-1 0x27ed98, mugen-2 0x264c40, eigou-1 0x28bb18, eigou-2 0x27fe08; cluster C05578
// __user_type_info::vfn_3 (vtable slot 3, RTTI name). Eight register arguments (a0..a3, t0..t3); a1 is overwritten by t1 and never
// used. `self` (a0) is compared with C05571 against the slot t1 when the offsets t0 and t2 (whole registers) are equal: a match
// stores a2 at the result block t3 + 8 and returns 0. Otherwise, when C05571(self, a3) holds, t3 gets t0 at +0, a2 at +4 and 1 at
// +0xC. The result is always 0. The frame is 0x30 bytes (s0..s4, ra).
uint64_t __user_type_info_vfn_3(uint64_t self, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0, uint64_t t1, uint64_t t2, uint64_t t3)
{
    (void)a1;
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x28, w114::kRa);
    const uint32_t result = static_cast<uint32_t>(t3);
    if (t0 == t2)
    {
        if (Common_StringSlotsEqual_C05571(self, t1) != 0u)
        {
            at<uint32_t>(result + 8u) = static_cast<uint32_t>(a2);
            return 0u;
        }
    }
    if (Common_StringSlotsEqual_C05571(self, a3) != 0u)
    {
        at<uint32_t>(result) = static_cast<uint32_t>(t0);
        at<uint32_t>(result + 4u) = static_cast<uint32_t>(a2);
        at<uint32_t>(result + 0xCu) = 1u;
    }
    return 0u;
}

// orig zettai 0x263410, mugen-1 0x27f018, mugen-2 0x264ec0, eigou-1 0x28bd98, eigou-2 0x280088; cluster C05582
// __si_type_info::vfn_4 (vtable slot 4, RTTI name). Arguments self, a1, a2, a3, t0. When a3 and t0 (whole registers) are equal and
// C05571(a2, self) holds the result is 6. Otherwise the base class (word +8 of self; its vtable word +4, entry +0x20: halfword
// adjustment at +0, function at +4) is asked with (adjusted base, a1, a2, a3, t0) and its whole v0 is returned. The frame is 0x30
// bytes (s0..s4, ra).
uint64_t __si_type_info_vfn_4(uint64_t self, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0)
{
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x28, w114::kRa);
    if (t0 == a3)
    {
        if (Common_StringSlotsEqual_C05571(a2, self) != 0u)
            return 6u;
    }
    const uint32_t base = at<uint32_t>(static_cast<uint32_t>(self) + 8u); // t1
    const uint32_t entry = at<uint32_t>(base + 4u) + 0x20u;
    const int16_t adjust = at<int16_t>(entry);
    const uint32_t function = at<uint32_t>(entry + 4u);
    return ::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t, uint64_t, uint64_t)>(
        function, gptr<void>(base + static_cast<uint32_t>(static_cast<int32_t>(adjust))), a1, a2, a3, t0);
}
GA2_END_DISC_NS
