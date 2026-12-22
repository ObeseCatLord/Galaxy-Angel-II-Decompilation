// Wave t142, common: C00292, the reader of a ring buffer of fixed-size items that hands the items to callbacks. No symbols: the name
// is descriptive. The cluster's address range also holds the routine that follows it (the initialiser, from entry + 0x160); only
// the code from the entry to its JR (entry + 0x15c) is this function.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
    uint64_t gpr(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }
    uint64_t widen(int32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(word)); }
    // div / mfhi with the divisor test of the listing (beql divisor, zero; break 0, 7): the remainder (HI); a zero divisor leaves the
    // dividend in HI after the trap (UNVERIFIED: not exercised by the tests, they run without a trap handler)
    int32_t remainderChecked(int32_t dividend, int32_t divisor, uint32_t trapBranch)
    {
        if (divisor == 0)
        {
            if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
                ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
                const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
                ctx->branch_pc = trapBranch;
                ctx->pc = trapBranch + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = savedPc;
            }
            return dividend;
        }
        if (divisor == -1)
            return 0;
        return dividend % divisor;
    }
}

// orig zettai 0x1127a8, mugen-1 0x112810, mugen-2 0x112828, eigou-1 0x112810, eigou-2 0x112810; cluster C00292
// descriptive name: the reader object a0 has a ring of items at +0x14 (item size +0xC, count +0x1c, start +0x20), a fill count at +0x24
// and a read count at +0x28, a word +0 (enable), +0x10 (limit), +4 / +8 (callback arguments), +0x3c (step) and two callbacks, +0x34
// (called once with the whole range) and +0x30 (called per item). n = min(limit, [+0x24] - [+0x28]). With the callback at +0x34 set
// it is called as (+4 - 4, +8 - 4, +0xc * +0x38 + 8, n * step + 8, a1) with the second argument register a1 of this function in t0.
// With the callback at +0x30 set, the n items from the ring index (start + read) mod count are copied (Libc_memcpy) to a 0x440 byte
// frame buffer, terminated with a zero byte, and passed as (+4, running +8 value, buffer), the running value rising by the step
// per item; the index wraps with a modulo of the count (divide trap when the count is 0). Void. Frame 0x440, s0 +0x400 ..
// s5 +0x428, ra +0x430.
void Common_DrainRing_C00292(gptr<void> self, uint64_t a1)
{
    constexpr uint32_t kTrapFirst = 0xB0u, kTrapSecond = 0x114u; // the BEQLs of the two divides, from the entry
    ::ga2::GuestFrame frame(0x440u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x400u, gpr(16u));
    ::ga2::store<uint64_t>(sp + 0x408u, gpr(17u));
    ::ga2::store<uint64_t>(sp + 0x410u, gpr(18u));
    ::ga2::store<uint64_t>(sp + 0x418u, gpr(19u));
    ::ga2::store<uint64_t>(sp + 0x420u, gpr(20u));
    ::ga2::store<uint64_t>(sp + 0x428u, gpr(21u));
    ::ga2::store<uint64_t>(sp + 0x430u, gpr(31u));
    const uint32_t s0 = self.addr;
    if (at<int32_t>(s0 + 0x14u) == 0)
        return;
    const int32_t step = at<int32_t>(s0 + 0x3Cu); // s5
    if (at<int32_t>(s0) == 0)
        return;
    int32_t s2 = at<int32_t>(s0 + 0x24u) - at<int32_t>(s0 + 0x28u);
    const int32_t limit = at<int32_t>(s0 + 0x10u);
    const uint32_t first = at<uint32_t>(s0 + 0x34u);
    const int32_t s4 = at<int32_t>(s0 + 4u);
    if (limit < s2)
        s2 = limit;
    int32_t s3 = at<int32_t>(s0 + 8u);
    if (first != 0u)
    {
        const int32_t a2 = at<int32_t>(s0 + 0xCu);
        const int32_t a0 = static_cast<int32_t>(static_cast<uint32_t>(s2) * static_cast<uint32_t>(step));
        const int32_t v0 = at<int32_t>(s0 + 0x38u);
        const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(a2) * static_cast<uint32_t>(v0));
        ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t, uint64_t)>(
            first, widen(s4 - 4), widen(s3 - 4), widen(product + 8), widen(a0 + 8), a1);
    }
    const uint32_t each = at<uint32_t>(s0 + 0x30u);
    if (each != 0u)
    {
        int32_t s1 = remainderChecked(at<int32_t>(s0 + 0x20u) + at<int32_t>(s0 + 0x28u), at<int32_t>(s0 + 0x1Cu),
                                      kAddr_Common_DrainRing_C00292 + kTrapFirst);
        if (s2 > 0)
        {
            do
            {
                const int32_t size = at<int32_t>(s0 + 0xCu);
                const uint32_t source = at<uint32_t>(s0 + 0x14u) + static_cast<uint32_t>(s1) * static_cast<uint32_t>(size);
                s2 -= 1;
                Libc_memcpy(gptr<void>(sp), gptr<const void>(source), static_cast<uint32_t>(size));
                const int32_t length = at<int32_t>(s0 + 0xCu);
                const uint32_t callback = at<uint32_t>(s0 + 0x30u);
                at<uint8_t>(sp + static_cast<uint32_t>(length)) = 0;
                const int32_t shown = s3;
                s3 += step;
                ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(callback, widen(s4), widen(shown), widen(static_cast<int32_t>(sp)));
                s1 = remainderChecked(s1 + 1, at<int32_t>(s0 + 0x1Cu), kAddr_Common_DrainRing_C00292 + kTrapSecond);
            } while (s2 != 0);
        }
    }
}
GA2_END_DISC_NS
