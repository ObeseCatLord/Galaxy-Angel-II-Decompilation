// Wave t155, game: reset of the slot objects' selection links (zettai and mugen-2 only).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t146.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bc8e8, mugen-2 0x001be388; cluster C07149
// descriptive name. Word +0x6f0 of the game object = 0. For each of the 80 entries of its table (C01689, the game pointer read
// again every time) that is non-zero, has the flag word +0x364 set and a positive word +0x1d0: the words +0x338, +0x1f4 and
// +0x1f8 are cleared and C06846 maps the range word; for range 1 or 0x33 the selection link (C06890 with flag 0, target itself)
// is set only when the object is not the selected one (+0x168 != game +0x544), and +0x990, +0x998 are cleared; any other range
// sets the link. Then: C01498(game +0x530, 0); word +0x30 of the object at game +0x514 = 0; when C01487(game +0x530) is
// non-zero, C01486(game +0x530); C01669(game, 0); C01664(game, 0x100); word +0x184 of the object at game +0x660 = 1; game word
// +0x6f4 = 0. Returns 0. Frame 0x40: s0 +0 .. s5 +0x28, ra +0x30.
int32_t Game_ResetSlotSelections_C07149()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x30, w114::kRa);
    const uint32_t global = kData_Ptr_C01669_Game_t146;
    at<uint32_t>(at<uint32_t>(global) + 0x6F0u) = 0u;
    for (int32_t i = 0; i < 0x50; ++i)
    {
        const uint32_t item = Game_GetTableWord174(gptr<void>(at<uint32_t>(global)), i);
        if (item == 0u || at<uint32_t>(item + 0x364u) == 0u || static_cast<int32_t>(at<uint32_t>(item + 0x1D0u)) <= 0)
            continue;
        const gptr<void> object(item);
        const int64_t target = static_cast<int32_t>(item);
        at<uint32_t>(item + 0x338u) = 0u;
        at<uint32_t>(item + 0x1F4u) = 0u;
        at<uint32_t>(item + 0x1F8u) = 0u;
        const int32_t range = Game_RangeBaseOfWord168(object);
        if (range == 1 || range == 0x33)
        {
            if (at<uint32_t>(item + 0x168u) != at<uint32_t>(at<uint32_t>(global) + 0x544u))
                Game_SetSelectionLink_C06890(object, 0, target);
            at<uint32_t>(item + 0x990u) = 0u;
            at<uint32_t>(item + 0x998u) = 0u;
        }
        else
            Game_SetSelectionLink_C06890(object, 0, target);
    }
    Game_SetFlagBit1(gptr<void>(at<uint32_t>(at<uint32_t>(global) + 0x530u)), 0);
    at<uint32_t>(at<uint32_t>(at<uint32_t>(global) + 0x514u) + 0x30u) = 0u;
    if (Game_GetFlagBit0(gptr<void>(at<uint32_t>(at<uint32_t>(global) + 0x530u))) != 0u)
    {
        const uint32_t cgHolder = at<uint32_t>(at<uint32_t>(global) + 0x530u);
        (void)Game_StartCgAndClearFlag_C01486(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(cgHolder))));
    }
    const uint32_t game = at<uint32_t>(global);
    Game_UpdateSlotObjectsAndQueueTrees_C01669(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(game))), 0u);
    (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(at<uint32_t>(global)), 0x100u);
    const uint32_t finalGame = at<uint32_t>(global);
    at<uint32_t>(at<uint32_t>(finalGame + 0x660u) + 0x184u) = 1u;
    at<uint32_t>(finalGame + 0x6F4u) = 0u;
    return 0;
}
#endif

GA2_END_DISC_NS
