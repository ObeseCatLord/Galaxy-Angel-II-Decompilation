// Wave t126, game: the keyed weighted record pick that claims a table entry (C01811).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x1691d8, mugen-1 0x173bc0, mugen-2 0x16ac78, eigou-1 0x177858, eigou-2 0x1746e0; cluster C01811
// Descriptive name. Game_FindKeyIndexSorted(self, key) gives the index of a 0x14 byte element of the vector at +4 (a negative result
// is returned as it is). That element's own vector of 0x18 byte records (begin +8, end +0xc, count = (end - begin) >> 3 times
// 0xAAAAAAAB) is asked for the record `index` (whole register, signed; out of range gives 0 and no pick): the weighted pick
// (Game_PickWeightedRecord6826, Game_PickWeightedPostEffectEntry_C01800 on eigou-1) on (record, sel, &local word, self + 0xbc). A
// found record is claimed with Game_ClaimTableEntry_C01810(self, record, key, local word (signed), t0, t1, t2) and its result is the
// result; no record gives 0. Frame 0x50: the pick's out word +0, s0 .. s6 at +0x10 .., ra +0x48.
uint64_t Game_ClaimPickedRecordByKey_C01811(uint64_t self, uint64_t key, uint64_t sel, int64_t index, uint64_t t0, uint64_t t1,
                                            uint64_t t2)
{
    const auto reg = [](unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(n))); };
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned n = 0; n < 7u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 0x10u + 8u * n, reg(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x48u, reg(31u));
    const uint32_t selfAddr = static_cast<uint32_t>(self);
    const int32_t found = Game_FindKeyIndexSorted(::ga2::gptr<void>(selfAddr), static_cast<int32_t>(key));
    if (found < 0)
        return static_cast<uint64_t>(static_cast<int64_t>(found));
    const uint32_t element = ::ga2::at<uint32_t>(selfAddr + 4u) + static_cast<uint32_t>(found) * 0x14u + 4u;
    const uint32_t begin = ::ga2::at<uint32_t>(element + 4u);
    const uint32_t end = ::ga2::at<uint32_t>(element + 8u);
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3) * 0xAAAAAAABu);
    if (index < 0 || !(index < static_cast<int64_t>(count)))
        return 0u;
    const uint32_t record = begin + (((static_cast<uint32_t>(index) << 1) + static_cast<uint32_t>(index)) << 3);
    const ::ga2::gptr<uint32_t> out(frame.addr());
    const uint32_t ring = selfAddr + 0xbcu;
#if GA2_DISC_IS(EIGOU_1)
    const ::ga2::gptr<void> picked = Game_PickWeightedPostEffectEntry_C01800(::ga2::gptr<void>(record), sel, out, ring);
#else
    const ::ga2::gptr<void> picked = Game_PickWeightedRecord6826(::ga2::gptr<void>(record), sel, out, ring);
#endif
    const int32_t priority = ::ga2::at<int32_t>(frame.addr()); // a3: lw in the beqz delay slot, whether or not a record came back
    if (picked.addr == 0u)
        return 0u;
    return Game_ClaimTableEntry_C01810(self, picked.addr, static_cast<uint32_t>(key),
                                       static_cast<int64_t>(priority), static_cast<uint32_t>(t0), static_cast<uint32_t>(t1),
                                       static_cast<uint32_t>(t2));
}

GA2_END_DISC_NS
