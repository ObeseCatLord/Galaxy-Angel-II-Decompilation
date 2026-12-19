// Wave t127, common: C00423 (the destructor body of an object with a list of owned objects) and C05610 (a guarded call of
// C05612 through a record's table). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x00117b28, mugen-1 0x00117c00, mugen-2 0x00117ba8, eigou-1 0x00117c00, eigou-2 0x00117c00; cluster C00423
// Descriptive name. The ring at self + 0x28 (sentinel word +4 of that address; a node is {next, prev?, object at +8}) is walked
// from the node after the first word to the sentinel; every node with a nonzero object at +8 gets the call
// object->vtable(+0x1c)[slot at +8]: halfword adjust at +8 (signed, added to the object), function word at +0xc, a1 = 3
// (ga2::call). The cursor and the sentinel are kept in the frame (+0, +0x10) and re-read from the ring after every call (the node's
// next word, the sentinel word +4 again). Then Common_ReleaseRingNodes_C06155(self + 0x28), Common_DestroyTreePayloads_C06147(self)
// and Common_ClearTreeOfObjects_C06148(self + 0x14). The callees are void: so is the function. Frame 0x40: cursor +0, sentinel
// +0x10, s0 +0x20, s1 +0x28, s2 +0x30, ra +0x38.
void Common_DestroyOwnedObjectRing_C00423(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint64_t>(sp + 0x20u, gpr(16u));
    ::ga2::store<uint64_t>(sp + 0x28u, gpr(17u));
    ::ga2::store<uint64_t>(sp + 0x30u, gpr(18u));
    ::ga2::store<uint64_t>(sp + 0x38u, gpr(31u));
    const gptr<void> ring(self.addr + 0x28u);
    uint32_t sentinel = field<uint32_t>(ring, 4u);
    uint32_t cursor = field<uint32_t>(gptr<void>(sentinel), 0u);
    ::ga2::store<uint32_t>(sp, cursor);
    ::ga2::store<uint32_t>(sp + 0x10u, sentinel);
    if (cursor != sentinel)
    {
        do
        {
            const uint32_t object = field<uint32_t>(gptr<void>(cursor), 8u);
            if (object != 0u)
            {
                const uint32_t slot = field<uint32_t>(gptr<void>(object), 0x1cu) + 8u;
                const int16_t adjust = static_cast<int16_t>(field<uint16_t>(gptr<void>(slot), 0u));
                const uint32_t function = field<uint32_t>(gptr<void>(slot), 4u);
                (void)::ga2::call<uint64_t(uint64_t, uint64_t)>(function, widen(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 3u);
            }
            cursor = field<uint32_t>(gptr<void>(cursor), 0u);
            sentinel = field<uint32_t>(ring, 4u);
            ::ga2::store<uint32_t>(sp, cursor);
            ::ga2::store<uint32_t>(sp + 0x10u, sentinel);
        } while (cursor != sentinel);
    }
    Common_ReleaseRingNodes_C06155(ring);
    Common_DestroyTreePayloads_C06147(self);
    Common_ClearTreeOfObjects_C06148(gptr<void>(self.addr + 0x14u));
}

// orig zettai 0x00264bb0, mugen-1 0x002807b8, mugen-2 0x00266660, eigou-1 0x0028d538, eigou-2 0x00281828; cluster C05610
// Descriptive name: a whole-register null test of self (0: result 0); otherwise the record's table word +4 gives the table: its word
// +4 (first), the table's halfword at +0 added to self (a3, the adjusted object) and two code addresses of the program (a1 and
// t0, the listing's lui / addiu pairs per disc) are passed to Common_RunThreeThunksAndQuery_C05612(first, a1, 0, a3, t0, self); the
// result is 1 when the call's v0 is nonzero, else 0 (sltu). Only the entry's own code is translated: the 272 byte cluster also
// spans small leaf routines after the jr ra that this entry never reaches. Frame 0x10: ra at +0.
uint32_t Common_QueryThroughTable_C05610(uint64_t self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSecond = 0x2a0000u - 0x7638u, kThird = 0x2a0000u - 0x7ca0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSecond = 0x2b0000u + 0x4e80u, kThird = 0x2b0000u + 0x4818u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSecond = 0x2a0000u - 0x5b28u, kThird = 0x2a0000u - 0x6190u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSecond = 0x2c0000u + 0x2ef0u, kThird = 0x2c0000u + 0x2888u;
#else
    constexpr uint32_t kSecond = 0x2b0000u + 0x5f00u, kThird = 0x2b0000u + 0x5898u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    if (self == 0u)
        return 0u;
    const uint32_t base = static_cast<uint32_t>(self);
    const uint32_t table = field<uint32_t>(gptr<void>(base), 4u);
    const int16_t adjust = static_cast<int16_t>(field<uint16_t>(gptr<void>(table), 0u));
    const uint32_t first = field<uint32_t>(gptr<void>(table), 4u);
    const uint32_t object = base + static_cast<uint32_t>(static_cast<int32_t>(adjust));
    const int32_t result = Common_RunThreeThunksAndQuery_C05612(widen(first), kSecond, 0u, widen(object), kThird, self);
    return result != 0 ? 1u : 0u;
}

GA2_END_DISC_NS
