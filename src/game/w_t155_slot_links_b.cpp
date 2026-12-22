// Wave t155, game: reset of the slot objects' selection links (mugen-1, eigou-1, eigou-2), the sibling of C07149.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/field.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig mugen-1 0x001bebe0, eigou-1 0x001c4708, eigou-2 0x001bf778; cluster C02803
// descriptive name, as Game_ResetSlotSelections_C07149. Game word +0xb94 (eigou-1 +0xd80) = 0. For each of the 80 (100) entries
// of its table (C07294, eigou-1 C01689; the game pointer read again every time) that is non-zero, has the flag word +0x3bc
// (+0x3ec) set and a positive word +0x204 (+0x208): the words +0x378, +0x22c, +0x230 (+0x398, +0x238, +0x23c) are cleared;
// when C01931 is true the selection link (C07299 flag 0 target itself; eigou-1 C02147 propagate 1 recursed 1) is set only when
// the object is not the selected one (+0x168 != game +0x554 (+0x5fc)) and the words +0xa70, +0xa78 (+0xb70, +0xb78) are
// cleared; otherwise the link is set. Then the tail of C07149 with the per-disc game words. Returns 0.
// Frame 0x30: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra +0x20.
int32_t Game_ResetSlotSelections_C02803()
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kEntries = 0x64;
    constexpr uint32_t kStart = 0xD80u, kFlag = 0x3ECu, kLive = 0x208u, kClearA = 0x398u, kClearB = 0x238u, kClearC = 0x23Cu,
                       kSelected = 0x5FCu, kOptionA = 0xB70u, kOptionB = 0xB78u, kHolder = 0x5E0u, kSub = 0x5C4u, kDoor = 0xC6Cu,
                       kEnd = 0xD84u;
#else
    constexpr int32_t kEntries = 0x50;
    constexpr uint32_t kStart = 0xB94u, kFlag = 0x3BCu, kLive = 0x204u, kClearA = 0x378u, kClearB = 0x22Cu, kClearC = 0x230u,
                       kSelected = 0x554u, kOptionA = 0xA70u, kOptionB = 0xA78u, kHolder = 0x540u, kSub = 0x524u, kDoor = 0xB00u,
                       kEnd = 0xB98u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t global = kData_Ptr_C01669_Game_t146;
    at<uint32_t>(at<uint32_t>(global) + kStart) = 0u;
    for (int32_t i = 0; i < kEntries; ++i)
    {
        const gptr<void> game(at<uint32_t>(global));
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t item = Game_GetTableWord174(game, i);
#else
        const uint32_t item = Game_GetTableWord178(game, i);
#endif
        if (item == 0u || at<uint32_t>(item + kFlag) == 0u || static_cast<int32_t>(at<uint32_t>(item + kLive)) <= 0)
            continue;
        const gptr<void> object(item);
        const int64_t target = static_cast<int32_t>(item);
        at<uint32_t>(item + kClearA) = 0u;
        at<uint32_t>(item + kClearB) = 0u;
        at<uint32_t>(item + kClearC) = 0u;
        const uint32_t special = Game_IsWord16COneOrConst(object);
        if (special == 0u || at<uint32_t>(item + 0x168u) != at<uint32_t>(at<uint32_t>(global) + kSelected))
        {
#if GA2_DISC_IS(EIGOU_1)
            Game_SetSelectionLink_C02147(object, 0, target, 1, 1);
#else
            Game_SetSelectionLink_C07299(object, 0, target);
#endif
        }
        if (special != 0u)
        {
            at<uint32_t>(item + kOptionA) = 0u;
            at<uint32_t>(item + kOptionB) = 0u;
        }
    }
    Game_SetFlagBit1(gptr<void>(at<uint32_t>(at<uint32_t>(global) + kHolder)), 0);
    at<uint32_t>(at<uint32_t>(at<uint32_t>(global) + kSub) + 0x30u) = 0u;
    if (Game_GetFlagBit0(gptr<void>(at<uint32_t>(at<uint32_t>(global) + kHolder))) != 0u)
    {
        const uint32_t cgHolder = at<uint32_t>(at<uint32_t>(global) + kHolder);
        (void)Game_StartCgAndClearFlag_C01486(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(cgHolder))));
    }
    const uint32_t game = at<uint32_t>(global);
    Game_UpdateSlotObjectsAndQueueTrees_C01669(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(game))), 0u);
    (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(at<uint32_t>(global)), 0x100u);
    const uint32_t finalGame = at<uint32_t>(global);
    at<uint32_t>(at<uint32_t>(finalGame + kDoor) + 0x184u) = 1u;
    at<uint32_t>(finalGame + kEnd) = 0u;
    return 0;
}

GA2_END_DISC_NS
#endif
