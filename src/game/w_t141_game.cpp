// Wave t141, game: a table-entry wrapper around Game_QueueTreeIfGlobalWord_C01845, a state step that queues through
// Game_QueueTreeAt58AndClear_C03054, and the deleting destructor of AdvMode::CAdvHistoryMgr. Names are descriptive (no symbols)
// unless a RTTI/vtable row gives them; every number that differs between the discs is taken from that disc's listing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t141.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    int64_t widen141(uint32_t word) { return static_cast<int64_t>(static_cast<int32_t>(word)); }
}

// orig zettai 0x0016bb90, mugen-1 0x00176570, mugen-2 0x0016d630, eigou-1 0x0017a230, eigou-2 0x00177090; cluster C01856
// Descriptive name: the entry of the table at +0xc of the record kData_Ptr_C01856_Table_t141 holds, indexed by the state word of the
// game object kData_Ptr_C01856_Game_t141 holds (Game_GetWord448 on zettai and mugen-2; the word +0x450 / +0x4f0 loaded inline on
// mugen-1 / eigou-1 / eigou-2), goes to Game_QueueTreeIfGlobalWord_C01845(entry, target) with target the whole a0 register. Void.
// Frame: 0x20 (s0 +0, s1 +8, ra +0x10) on zettai and mugen-2, 0x10 (ra +0) elsewhere.
void Game_QueueTableEntryIfGlobalWord_C01856(int64_t target)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t game = at<uint32_t>(kData_Ptr_C01856_Game_t141);
    const uint32_t record = at<uint32_t>(kData_Ptr_C01856_Table_t141);
    const uint32_t table = at<uint32_t>(record + 0xCu);
    const uint32_t state = Game_GetWord448(gptr<void>(game));
    const uint32_t entry = at<uint32_t>(table + (state << 2));
    Game_QueueTreeIfGlobalWord_C01845(widen141(entry), target);
#else
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t game = at<uint32_t>(kData_Ptr_C01856_Game_t141);
    const uint32_t record = at<uint32_t>(kData_Ptr_C01856_Table_t141);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t state = at<uint32_t>(game + 0x4F0u);
#else
    const uint32_t state = at<uint32_t>(game + 0x450u);
#endif
    const uint32_t table = at<uint32_t>(record + 0xCu);
    const uint32_t entry = at<uint32_t>(table + (state << 2));
    Game_QueueTreeIfGlobalWord_C01845(widen141(entry), target);
#endif
}

// orig zettai 0x001c80a0, mugen-1 0x001cc748, mugen-2 0x001c9b40, eigou-1 0x001d3dc8, eigou-2 0x001cd2e0; cluster C03050
// Descriptive name: nothing when the state word +0xa0 is already 5, or when the word +0x48 (a record) is set and its flag word is
// non-zero and its count word is positive (signed). Otherwise the word +0xd0 of the object at +0x54 is cleared, the tree at +0x58
// is queued (Game_QueueTreeAt58AndClear_C03054(self)) and +0xa0 := 5. Void. Frame 0x10: s0 +0, ra +8.
// The record's words: flag +0x364 / count +0x1d0 (zettai, mugen-2), +0x3bc / +0x204 (mugen-1, eigou-2), +0x3ec / +0x208 (eigou-1).
void Game_QueueTreeAt58ThenState5_C03050(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlag = 0x3ECu, kCount = 0x208u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFlag = 0x3BCu, kCount = 0x204u;
#else
    constexpr uint32_t kFlag = 0x364u, kCount = 0x1D0u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    if (field<uint32_t>(self, 0xA0) == 5u)
        return;
    const uint32_t record = field<uint32_t>(self, 0x48);
    if (record != 0u && at<uint32_t>(record + kFlag) != 0u && static_cast<int32_t>(at<uint32_t>(record + kCount)) > 0)
        return;
    const uint32_t target = field<uint32_t>(self, 0x54);
    at<uint32_t>(target + 0xD0u) = 0u;
    Game_QueueTreeAt58AndClear_C03054(self);
    field<uint32_t>(self, 0xA0) = 5u;
}

// orig zettai 0x001fc328, mugen-1 0x002158d8, mugen-2 0x001fddd0, eigou-1 0x00222250, eigou-2 0x00216638; cluster C04017
// RTTI virtual slot 1 of AdvMode::CAdvHistoryMgr (db/vtables.tsv, name hint AdvMode::CAdvHistoryMgr::vfn_1): deleting destructor.
// Stores the class's vtable (db/classes.tsv) at +0, Game_ReleaseTwoHeapBlocksAfterRing_C04019(self), and when bit 0 of flags is set
// tail-jumps to C00060(self) (frame popped first). Void: v0 is the callee's leftover when the bit is clear. Frame 0x20: s0 +0,
// s1 +8, ra +0x10.
void AdvMode_CAdvHistoryMgr_vfn_1(gptr<void> self, uint32_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        field<uint32_t>(self, 0) = kData_Vtbl_CAdvHistoryMgr_t141;
        Game_ReleaseTwoHeapBlocksAfterRing_C04019(self);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

GA2_END_DISC_NS
