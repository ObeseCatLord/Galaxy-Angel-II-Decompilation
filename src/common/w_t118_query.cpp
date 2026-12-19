// t118: a two-step virtual query that fills a four word result record on its own frame (C05576).
#include "ga2gen.h"

#include "w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00262fe8, mugen-1 0x0027ebf0, mugen-2 0x00264a98, eigou-1 0x0028b970, eigou-2 0x0027fc60; cluster C05576
// Descriptive name; no string or SDK evidence for the owner. Zeroes the four words at the frame base and calls the object's
// slot 0x18 of the vtable at +4 (function at +0x1c) with (this adjusted, a1, 6, a2, a3, t0, t1, frame base), which fills the
// record: w0 result, w1/w2 masks, w3 status. The call's own v0 is ignored. Returns 0 when w0 is zero; w0 when w3 >= 6, or
// (w1 & w2) >= 6 (signed, on the sign-extended words); 0 when (w2 & 5) == 4. For w3 == 0 the status is recomputed:
// a1 >= 0 -> 1 when (low32(t1 - a3) sign-extended ^ a1) != 0 else 6; a1 == -2 -> 1; else the status is the whole v0 of slot
// 0x20 (function at +0x24) of the object a2 points to, called with (a2 adjusted, a1, t0, w0, t1), stored back into w3.
// Then w0 is returned when that status >= 6 (signed, whole register) and 0 otherwise. w3 != 0 and < 6 returns 0.
// a1 is a whole register (bltz, xor, beq with -2; passed on whole); a2, a3, t0, t1 are passed on whole.
int32_t Common_QueryRecord_C05576(gptr<void> self, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t t0, uint64_t t1)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t base = frame.addr();
    t115::spill(frame, 0x10u, 16u);
    t115::spill(frame, 0x18u, 17u);
    t115::spill(frame, 0x20u, 18u);
    t115::spill(frame, 0x28u, 19u);
    t115::spill(frame, 0x30u, 31u);
    ::ga2::at<uint32_t>(base + 0x0u) = 0u;
    ::ga2::at<uint32_t>(base + 0x4u) = 0u;
    ::ga2::at<uint32_t>(base + 0x8u) = 0u;
    ::ga2::at<uint32_t>(base + 0xcu) = 0u;
    const t115::Slot first = t115::slotIn(self.addr, ::ga2::at<uint32_t>(self.addr + 4u) + 0x18u);
    (void)::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
        first.function, gptr<void>(first.self), a1, 6u, a2, a3, t0, t1, static_cast<uint64_t>(base));
    const uint64_t w0 = t115::word(::ga2::at<uint32_t>(base + 0x0u));
    if (w0 == 0u)
        return 0;
    const int64_t status = static_cast<int64_t>(t115::word(::ga2::at<uint32_t>(base + 0xcu)));
    if (status >= 6)
        return static_cast<int32_t>(w0);
    const uint64_t w2 = t115::word(::ga2::at<uint32_t>(base + 0x8u));
    const uint64_t w1 = t115::word(::ga2::at<uint32_t>(base + 0x4u));
    if (static_cast<int64_t>(w2 & w1) >= 6)
        return static_cast<int32_t>(w0);
    if (((w2 & 5u) ^ 4u) == 0u)
        return 0;
    if (status != 0)
        return 0;
    int64_t result;
    if (static_cast<int64_t>(a1) >= 0)
    {
        const uint64_t diff = t115::word(static_cast<uint32_t>(t1) - static_cast<uint32_t>(w0));
        result = (diff ^ a1) != 0u ? 1 : 6;
    }
    else if (static_cast<int64_t>(a1) == -2)
        result = 1;
    else
    {
        const uint32_t other = static_cast<uint32_t>(a2);
        const t115::Slot second = t115::slotIn(other, ::ga2::at<uint32_t>(other + 4u) + 0x20u);
        result = static_cast<int64_t>(::ga2::call<uint64_t(gptr<void>, uint64_t, uint64_t, uint64_t, uint64_t)>(
            second.function, gptr<void>(second.self), a1, t0, w0, t1));
    }
    ::ga2::at<uint32_t>(base + 0xcu) = static_cast<uint32_t>(result);
    return result >= 6 ? static_cast<int32_t>(::ga2::at<uint32_t>(base + 0x0u)) : 0;
}
GA2_END_DISC_NS
