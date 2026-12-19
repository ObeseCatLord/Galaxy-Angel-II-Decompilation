// t135, lib: the libstdc++ type-info virtuals __si_type_info::vfn_3 (C05581) and __class_type_info::vfn_4 (C05585), type-info
// virtuals. The names come from the vtable names (RTTI, db/vtables.tsv); every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t135.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The sign-extended 64-bit register an `lw` / `addu` / `addiu` leaves.
    inline uint64_t sext(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    inline uint32_t adjusted(uint32_t object, uint32_t entry)
    {
        const int16_t adjust = at<int16_t>(entry);
        return object + static_cast<uint32_t>(static_cast<int32_t>(adjust));
    }
}

// orig zettai 0x2632f0, mugen-1 0x27eef8, mugen-2 0x264da0, eigou-1 0x28bc78, eigou-2 0x27ff68; cluster C05581
// __si_type_info::vfn_3 (vtable slot 3, RTTI name). Eight register arguments (a0..a3, t0..t3): `self`, a1 a signed offset (-2 and
// -1 are the special values), a2 the pointer stored to the result, a3 / t1 two type slots compared with C05571 against `self`,
// t0 / t2 two offsets, t3 the result block. With t0 == t2 and self equal to the slot t1 the result's word +8 gets a2; else with
// self equal to the slot a3 the words +4 / +0 get a2 / t0 and +0xC gets 1 (a1 < 0: only for -2), or, for a1 >= 0, 6 when the low
// word of t2 - t0 sign-extended is a1 else 1; the result is 0. When neither matches the base class (word +8 of self, its vtable
// word +4 entry +0x18) is asked with the same eight arguments (a0 adjusted) and its whole v0 is returned. The frame is 0x50 bytes
// (s0..s7, ra).
uint64_t __si_type_info_vfn_3(uint64_t self, int64_t a1, uint64_t a2, uint64_t a3, uint64_t t0, uint64_t t1, uint64_t t2,
                              uint64_t t3)
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x40, w114::kRa);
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
        at<uint32_t>(result + 4u) = static_cast<uint32_t>(a2);
        at<uint32_t>(result) = static_cast<uint32_t>(t0);
        if (a1 >= 0)
        {
            const int64_t difference = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(t2) - static_cast<uint32_t>(t0)));
            at<uint32_t>(result + 0xCu) = ((difference ^ a1) != 0) ? 1u : 6u;
        }
        else if (a1 == -2)
        {
            at<uint32_t>(result + 0xCu) = 1u;
        }
        return 0u;
    }
    const uint32_t base = at<uint32_t>(static_cast<uint32_t>(self) + 8u); // t4
    const uint32_t entry = at<uint32_t>(base + 4u) + 0x18u;
    const uint32_t function = at<uint32_t>(entry + 4u);
    return ::ga2::call<uint64_t(gptr<void>, int64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        function, gptr<void>(adjusted(base, entry)), a1, a2, a3, t0, t1, t2, t3);
}

// orig zettai 0x263b28, mugen-1 0x27f730, mugen-2 0x2655d8, eigou-1 0x28c4b0, eigou-2 0x2807a0; cluster C05585
// __class_type_info::vfn_4 (vtable slot 4, RTTI name). Arguments: self, a1 (-3 is special), a2, a3 and t0 (offsets / pointers
// passed on). With a3 == t0 and C05571(a2, self) true the result is 6. Else the base entries (count = word +0xC, array word +8,
// 8 bytes each: type pointer, flags) are visited from the last to the first: an entry whose flags have bits 31..30 = 01 (and, with
// bit 29 set, a1 != -3) gets the pointer offset a3 + (signed 29 bit flags << 3 >> 3) (a3 itself when zero; with bit 29 the word read
// there) and its type's vtable entry +0x20 (adjusted this) is called with (a1, a2, that offset, t0); an answer >= 4 (64 bit signed)
// ends the walk with answer | bit 29 of the entry's flags (the array word read again). The result is 1 when no entry answered. The
// frame is 0x50 bytes (s0..s7, fp, ra).
uint64_t __class_type_info_vfn_4(uint64_t self, int64_t a1, uint64_t a2, uint64_t a3, uint64_t t0)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x40, 30u);
    w114::save(frame, 0x48, w114::kRa);
    if (a3 == t0)
    {
        if (Common_StringSlotsEqual_C05571(a2, self) != 0u)
            return 6u;
    }
    const uint32_t object = static_cast<uint32_t>(self);
    int32_t index = static_cast<int32_t>(at<uint32_t>(object + 0xCu)) - 1; // s0
    if (index == -1)
        return 1u;
    while (true)
    {
        const uint32_t base = at<uint32_t>(object + 8u);                    // a1
        const uint32_t offset8 = static_cast<uint32_t>(index) << 3;         // s2
        index = index - 1;
        const uint32_t flags = at<uint32_t>(offset8 + base + 4u);           // a0
        const uint32_t bit29 = (flags >> 29) & 1u;                          // v1
        if ((flags >> 30) == 1u && (bit29 == 0u || a1 != -3))
        {
            uint64_t pointer = 0u; // a3 of the call
            const int32_t displacement = static_cast<int32_t>(flags << 3) >> 3;
            if (a3 != 0u)
            {
                const uint32_t sum = static_cast<uint32_t>(a3) + static_cast<uint32_t>(displacement);
                pointer = (bit29 != 0u) ? sext(at<uint32_t>(sum)) : sext(sum);
            }
            const uint32_t type = at<uint32_t>(offset8 + base);              // t1
            const uint32_t entry = at<uint32_t>(type + 4u) + 0x20u;
            const uint32_t function = at<uint32_t>(entry + 4u);
            const uint64_t answer = ::ga2::call<uint64_t(gptr<void>, int64_t, uint64_t, uint64_t, uint64_t)>(
                function, gptr<void>(adjusted(type, entry)), a1, a2, pointer, t0);
            if (!(static_cast<int64_t>(answer) < 4))
            {
                const uint32_t again = at<uint32_t>(object + 8u);
                return answer | ((at<uint32_t>(offset8 + again + 4u) >> 29) & 1u);
            }
        }
        if (index == -1)
            break;
    }
    return 1u;
}
GA2_END_DISC_NS
