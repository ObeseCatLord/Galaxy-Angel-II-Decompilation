// t144, lib: __si_type_info::vfn_2 (vtable slot 2 of the single-inheritance type_info class, name hint of the cluster). Sibling of
// __class_type_info::vfn_2 (C05583, src/lib/w_t134_rtti.cpp) and __si_type_info::vfn_3 (C05581, src/lib/w_t135_lib.cpp).
#include "ga2gen.h"

#include "ga2/field.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x00263240, mugen-1 0x0027ee48, mugen-2 0x00264cf0, eigou-1 0x0028bbc8, eigou-2 0x0027feb8; cluster C05580
// __si_type_info::vfn_2 (vtable slot 2). Arguments a0 self, a1 flags, a2 the searched type slot, a3 the object pointer, t0 the result
// structure (+0 offset, +4 bits, +8 type; as C05583). When self equals the type (Common_StringSlotsEqual_C05571(self, type)) the result
// gets offset = a3, type 8 and bits = a1 (low words) and the return value is ((a1 & 6) == 4). Otherwise the base class (word +8 of self,
// its vtable word +4, entry +0x10: adjust halfword, function at +0x14) is asked with (a0 adjusted, a1, a2, a3, t0) and its whole v0 is
// returned. The frame is 0x30 bytes (s0 .. s4 at 0 .. 0x20, ra at 0x28).
uint64_t __si_type_info_vfn_2(uint64_t self, uint64_t flags, uint64_t type, uint64_t object, uint64_t result)
{
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x28, w114::kRa);
    if (Common_StringSlotsEqual_C05571(self, type) == 0u)
    {
        const uint32_t base = at<uint32_t>(static_cast<uint32_t>(self) + 8u); // t1
        const uint32_t entry = at<uint32_t>(base + 4u) + 0x10u;
        const int16_t adjust = at<int16_t>(entry);
        const uint32_t function = at<uint32_t>(entry + 4u);
        return ::ga2::call<uint64_t(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            function, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(base + static_cast<uint32_t>(static_cast<int32_t>(adjust))))),
            flags, type, object, result);
    }
    const uint32_t out = static_cast<uint32_t>(result);
    at<uint32_t>(out) = static_cast<uint32_t>(object);
    at<uint32_t>(out + 8u) = 8u;
    at<uint32_t>(out + 4u) = static_cast<uint32_t>(flags);
    return (flags & 6u) == 4u ? 1u : 0u;
}
GA2_END_DISC_NS
