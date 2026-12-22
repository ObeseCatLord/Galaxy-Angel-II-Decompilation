// Wave t155, game: the slot handler call of the second table word, and the reset of the slot object links.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/data_addr_wave_t155.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00194d20, mugen-1 0x001a2bb8, mugen-2 0x001967c0, eigou-1 0x001a8110, eigou-2 0x001a3740; cluster C02380
// descriptive name: as Game_CallSlotHandler_C02379 with the second handler word of the table and no float: asks
// Game_GetSlotResult for the word at self + 0xb0 (+0xf0 on mugen-1 / eigou-1 / eigou-2) and calls (jalr) the handler at
// table + (index << 4, elsewhere 3) with self in a0; the index is the word 0xC bytes into the descriptor at the word
// self + 0x64 + 8 (+0x28 when the result is not 0; mugen-1 / eigou-2 +0xC / +0x30, eigou-1 +0xC / +0x34). v0 is the
// handler's. Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t Game_CallSlotHandler_C02380(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSlotObject = 0x50u, kDescNone = 0x8u, kDescSome = 0x28u, kShift = 4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlotObject = 0x90u, kDescNone = 0xCu, kDescSome = 0x34u, kShift = 3u;
#else
    constexpr uint32_t kSlotObject = 0x90u, kDescNone = 0xCu, kDescSome = 0x30u, kShift = 3u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t s1 = self.addr + 0x60u;
    const uint32_t result = Game_GetSlotResult(gptr<void>(at<uint32_t>(s1 + kSlotObject)));
    const uint32_t descriptor = at<uint32_t>(s1 + 4u) + (result != 0u ? kDescSome : kDescNone);
    const uint32_t index = at<uint32_t>(descriptor + 0xCu);
    const uint32_t handler = at<uint32_t>(kData_Table_C02380_t155 + (index << kShift));
    return ::ga2::call<uint64_t(gptr<void>)>(handler, self);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001c1c28, eigou-1 0x001c8ea0, eigou-2 0x001c27c0; cluster C02927
// descriptive name: for every slot object of the game object's table (79 entries, 99 on eigou-1; the game pointer is read
// again for every entry) that is non-zero and has its flag word (+0x3bc; eigou-1 +0x3ec) set: the words +0x22c, +0x230 and
// +0x378 (eigou-1 +0x238, +0x23c, +0x398) are cleared and its selection link is set to itself with flag 0 (C07299; eigou-1
// C02147 with propagate 1 and recursed 1). Then C01669 with the whole a1 0. Returns 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_ResetSlotObjectLinks_C02927()
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kEntries = 0x63;
    constexpr uint32_t kFlag = 0x3ECu, kClearA = 0x238u, kClearB = 0x23Cu, kClearC = 0x398u;
#else
    constexpr int32_t kEntries = 0x4F;
    constexpr uint32_t kFlag = 0x3BCu, kClearA = 0x22Cu, kClearB = 0x230u, kClearC = 0x378u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10, w114::kRa);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    for (int32_t i = 0; i < kEntries; ++i)
    {
        const gptr<void> game(at<uint32_t>(kData_Ptr_C01669_Game_t146));
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t item = Game_GetTableWord174(game, i);
#else
        const uint32_t item = Game_GetTableWord178(game, i);
#endif
        if (item == 0u || at<uint32_t>(item + kFlag) == 0u)
            continue;
        at<uint32_t>(item + kClearA) = 0u;
        at<uint32_t>(item + kClearB) = 0u;
        at<uint32_t>(item + kClearC) = 0u;
        const int64_t target = static_cast<int32_t>(item);
#if GA2_DISC_IS(EIGOU_1)
        Game_SetSelectionLink_C02147(gptr<void>(item), 0, target, 1, 1);
#else
        Game_SetSelectionLink_C07299(gptr<void>(item), 0, target);
#endif
    }
    const uint32_t game = at<uint32_t>(kData_Ptr_C01669_Game_t146);
    Game_UpdateSlotObjectsAndQueueTrees_C01669(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(game))), 0u);
    return 0;
}
#endif

GA2_END_DISC_NS
