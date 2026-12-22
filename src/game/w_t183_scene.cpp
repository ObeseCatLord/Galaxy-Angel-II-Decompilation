// Wave t183, game: the release of everything a scene object holds (three layouts).
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "common/w_t183_sx.h"
#include "ga2/data_addr_wave_t183.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using t183::sx;

namespace
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFirstBuffer = 0xe38u, kPairOwner = 0xe34u, kTreeWords = 0x64u, kWordsA = 0x5cu, kWordsB = 0x4cu,
                       kGridPairs = 0x190u, kGridSingles = 0x2b0u;
#else // mugen-1, eigou-2 (eigou-1 takes of these only the three word arrays)
    constexpr uint32_t kFirstBuffer = GA2_DISC_IS(EIGOU_1) ? 0x970u : 0xe6cu, kPairOwner = GA2_DISC_IS(EIGOU_1) ? 0x96cu : 0xe68u,
                       kTreeWords = GA2_DISC_IS(EIGOU_1) ? 0x7cu : 0x78u, kWordsA = GA2_DISC_IS(EIGOU_1) ? 0x74u : 0x70u,
                       kWordsB = 0x4cu, kGridPairs = GA2_DISC_IS(EIGOU_1) ? 0x1d4u : 0x1c0u,
                       kGridSingles = GA2_DISC_IS(EIGOU_1) ? 0x264u : 0x2e0u;
#endif
}

// orig zettai 0x0014aed0, mugen-1 0x0014e250, mugen-2 0x0014b738, eigou-1 0x0014f8c0, eigou-2 0x0014ee68; cluster C01277
// Descriptive name: releases the scene object's buffers, CG nodes, tree entries and pool nodes (6 x 2 x 3 grid), resets
// the slot object of the global and the record. eigou-1 has its own layout and first deletes an object at +0x1d0.
void Game_ReleaseSceneHoldings_C01277(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned r = 16u; r <= 23u; ++r)
        t115::spill(frame, 8u * (r - 16u), r);
    t115::spill(frame, 0x40u, 30);
    t115::spill(frame, 0x48u, 31);
    const uint32_t child = at<uint32_t>(self.addr + 0x1d0u);
    if (child != 0u)
    {
        const uint32_t object = child + 0x1cu;
        const t115::Slot slot = t115::slotIn(object, at<uint32_t>(child + 0x24u) + 8u);
        ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(slot.function, sx(slot.self), 3u, sx(object));
        at<uint32_t>(self.addr + 0x1d0u) = 0u;
    }
#else
    ::ga2::GuestFrame frame(0x60u);
    for (unsigned r = 16u; r <= 23u; ++r)
        t115::spill(frame, 0x10u + 8u * (r - 16u), r);
    t115::spill(frame, 0x50u, 30);
    t115::spill(frame, 0x58u, 31);
#endif
    const uint32_t buffer = at<uint32_t>(self.addr + kFirstBuffer);
    if (buffer != 0u)
    {
        (void)C00060(gptr<void>(buffer));
        at<uint32_t>(self.addr + kFirstBuffer) = 0u;
    }
    const uint32_t pair = at<uint32_t>(self.addr + kPairOwner);
    if (pair != 0u)
    {
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t node = at<uint32_t>(pair + 4u + 4u * i);
            if (node == 0u)
                continue;
            Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(pair)), gptr<void>(node));
            at<uint32_t>(pair + 4u + 4u * i) = 0u;
        }
        (void)C00060(gptr<void>(pair));
        at<uint32_t>(self.addr + kPairOwner) = 0u;
    }
    for (uint32_t i = 0; i < 6u; ++i)
    {
        const uint32_t address = self.addr + kTreeWords + 4u * i;
        const uint32_t value = at<uint32_t>(address);
        if (value == 0u)
            continue;
        const uint32_t tree = at<uint32_t>(at<uint32_t>(kData_Ptr_SceneGlobal_t183) + 4u);
        Common_RemoveTreeEntryByObjectWrapper_C00431(gptr<void>(tree), sx(value));
        at<uint32_t>(address) = 0u;
    }
    for (const uint32_t first : {kWordsA, kWordsB})
        for (uint32_t i = 0; i < 2u; ++i)
        {
            const uint32_t address = self.addr + first + 4u * i;
            const uint32_t value = at<uint32_t>(address);
            if (value == 0u)
                continue;
            Common_ReleaseCgNode_C00549(gptr<void>(at<uint32_t>(self.addr + 0x48u)), gptr<void>(value));
            at<uint32_t>(address) = 0u;
        }
    for (uint32_t j = 0; j < 6u; ++j)
    {
#if !GA2_DISC_IS(EIGOU_1)
        ::ga2::store<uint32_t>(frame.addr(), j * 2u);
#endif
        for (uint32_t k = 0; k < 2u; ++k)
        {
#if GA2_DISC_IS(EIGOU_1)
            // three single words per (j, k)
            for (uint32_t m = 0; m < 3u; ++m)
            {
                const uint32_t value = at<uint32_t>(self.addr + kGridPairs + 24u * j + 12u * k + 4u * m);
                if (value != 0u)
                    Common_ReleasePoolNode_C00195(sx(value)); // the word is not cleared
            }
#else
            // three pairs of words per (j, k)
            for (uint32_t m = 0; m < 3u; ++m)
                for (uint32_t n = 0; n < 2u; ++n)
                {
                    const uint32_t value = at<uint32_t>(self.addr + kGridPairs + 48u * j + 24u * k + 8u * m + 4u * n);
                    if (value != 0u)
                        Common_ReleasePoolNode_C00195(sx(value)); // the word is not cleared
                }
#endif
            const uint32_t single = self.addr + kGridSingles + 8u * j + 4u * k;
            const uint32_t value = at<uint32_t>(single);
            if (value != 0u)
            {
                Common_ReleasePoolNode_C00195(sx(value));
                at<uint32_t>(single) = 0u;
            }
        }
    }
    const uint32_t slots = at<uint32_t>(at<uint32_t>(kData_Ptr_SceneGlobal_t183) + 0xcu);
    Common_ReplaceSlotObject_C00464(gptr<void>(slots), 0, gptr<void>(0u));
    (void)C00662(gptr<void>(at<uint32_t>(kData_Ptr_SceneRecord_t183)));
}
GA2_END_DISC_NS
