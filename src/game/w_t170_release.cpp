// t170: release of the objects, buffers and pool nodes held in fixed arrays (game/adv/ramblingrender.cpp by the clusters' source
// string). Descriptive names.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t170.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    inline uint64_t sext170(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

    // if the word names a node, it goes back to the node pool
    inline void releaseNode170(uint32_t slot)
    {
        const uint32_t node = at<uint32_t>(slot);
        if (node != 0u)
            Common_ReleasePoolNode_C00195(sext170(node));
    }
}

// orig zettai 0x1f3958, mugen-1 0x20cd80, mugen-2 0x1f5410, eigou-1 0x2193a8, eigou-2 0x20dae0; cluster C03910
// Twelve objects are removed from the holder's tree (C00431) and their buffers released to the default heap; then the pool
// nodes of the pair table (6 entries of 2 x 6 pairs; 7 entries on mugen-1, eigou-1 and eigou-2) and of the six-word list go
// back to the node pool. Every slot read is cleared. v0 = 0 (the last loop's sltiu).
int32_t Game_ReleaseRenderArrays_C03910()
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEntries = 6u;
#else
    constexpr uint32_t kEntries = 7u;
#endif
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 12u; ++i)
    {
        const uint32_t object = kData_Arr_Object_C03910 + i * 4u;
        const uint32_t buffer = kData_Arr_Buffer_C03910 + i * 4u;
        const uint32_t holder = at<uint32_t>(kData_Ptr_Holder_C03910);
        const uint32_t owner = at<uint32_t>(holder + 4u);
        Common_RemoveTreeEntryByObjectWrapper_C00431(gptr<void>(owner), sext170(at<uint32_t>(object)));
        at<uint32_t>(object) = 0u;
        (void)C00024(gptr<void>(kData_Heap_C03910), gptr<void>(at<uint32_t>(buffer)), kData_Str_File_C03910, 0x13cu);
        at<uint32_t>(buffer) = 0u;
    }
    for (uint32_t entry = 0; entry < kEntries; ++entry)
    {
        for (uint32_t side = 0; side < 2u; ++side)
        {
            uint32_t pair = kData_Arr_Pair_C03910 + (entry * 6u + side * 3u) * 16u;
            for (uint32_t i = 0; i < 6u; ++i, pair += 8u)
            {
                releaseNode170(pair);
                releaseNode170(pair + 4u);
                at<uint32_t>(pair + 4u) = 0u;
                at<uint32_t>(pair) = 0u;
            }
        }
    }
    for (uint32_t i = 0; i < 6u; ++i)
    {
        const uint32_t slot = kData_Arr_Node_C03910 + i * 4u;
        releaseNode170(slot);
        at<uint32_t>(slot) = 0u;
    }
    return 0;
}
GA2_END_DISC_NS
