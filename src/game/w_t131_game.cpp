// Wave t131, game: three small wrappers that run a table native with fixed extra arguments (C01819, C01724) or ring room (C04021).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t131.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x169a08, mugen-1 0x174438, mugen-2 0x16b4a8, eigou-1 0x1780f8, eigou-2 0x174f58; cluster C01819
// Descriptive name: Game_ClaimPickedRecordByKey_C01811 with a0 .. a3 passed on as they are (whole registers) and t0 = -1, t1 = 0,
// t2 = 0 (the same three constants C01818 / C06828 give Game_ClaimTableEntry_C01810); v0 is the callee's. Frame 0x10: ra at +0.
uint64_t Game_ClaimPickedRecordNoExtras_C01819(uint64_t self, uint64_t key, uint64_t sel, uint64_t index)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(31u));
    return Game_ClaimPickedRecordByKey_C01811(self, key, sel, static_cast<int64_t>(index), 0xffffffffffffffffull, 0u, 0u);
}

// orig zettai 0x165968, mugen-1 0x16fe28, mugen-2 0x167408, eigou-1 0x173af8, eigou-2 0x170948; cluster C01724
// Descriptive name: claims an item of the keyed table object whose pointer is the global word kData_Ptr_C01724_Table_t131 (lw, sign-extended
// into a0): zettai and mugen-2 call Game_ClaimItemOfKeyedElement_C06828 with key 0xF, mugen-1 and eigou-2 the same with key 0, eigou-1
// Game_ClaimItemOfKeyedRecord_C01818 with key 0. idx = a1 and sub = a2 as whole registers; the low word of a1 is then stored at
// self + 0x6AC (zettai, mugen-2), + 0xB04 (mugen-1, eigou-2) or + 0xC70 (eigou-1). v0 is the callee's. Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t Game_ClaimKeyedItemAndStoreIndex_C01724(gptr<void> self, uint64_t idx, uint64_t sub)
{
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(31u));
    const uint64_t table = widen(at<uint32_t>(kData_Ptr_C01724_Table_t131));
#if GA2_DISC_IS(EIGOU_1)
    const uint64_t result = Game_ClaimItemOfKeyedRecord_C01818(table, 0u, static_cast<int64_t>(idx), static_cast<int64_t>(sub));
    at<uint32_t>(self.addr + 0xC70u) = static_cast<uint32_t>(idx);
#else
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kKey = 0xFu;
    constexpr uint32_t kStoreAt = 0x6ACu;
#else
    constexpr uint32_t kKey = 0u;
    constexpr uint32_t kStoreAt = 0xB04u;
#endif
    const uint64_t result = Game_ClaimItemOfKeyedElement_C06828(table, kKey, static_cast<int64_t>(idx), static_cast<int64_t>(sub));
    at<uint32_t>(self.addr + kStoreAt) = static_cast<uint32_t>(idx);
#endif
    return result;
}

// orig zettai 0x1fc4b8, mugen-1 0x215a68, mugen-2 0x1fdf60, eigou-1 0x2223e0, eigou-2 0x2167c8; cluster C04021
// Descriptive name: Axl_MakeRoomForWholeRing_C04530 on the ring object in the word +4 (lw, sign-extended), then +0x10 = 0. v0 is the
// callee's 32-bit result (the original leaves it in v0). Frame 0x10: s0 +0, ra +8.
int32_t Game_MakeRoomForWholeRingAndClear_C04021(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(31u));
    const int32_t result = Axl_MakeRoomForWholeRing_C04530(gptr<void>(at<uint32_t>(self.addr + 4u)));
    at<uint32_t>(self.addr + 0x10u) = 0u;
    return result;
}

GA2_END_DISC_NS
