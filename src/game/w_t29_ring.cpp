#include "ga2gen.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/field.h"

#if GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig eigou-1 0x00176488; cluster C01799
// Selects the highest entry score not above the selected threshold, looking no further than the first score above it (the
// range ends there), then folds the selected range with flag/ring filtering.
int64_t Game_SelectPostEffectEntryRange_C01799(gptr<void> self,
                                               uint64_t selection,
                                               gptr<uint32_t> outFirst,
                                               gptr<uint32_t> outEnd,
                                               gptr<int32_t> outSum,
                                               uint64_t ring)
{
    if (!(selection < 6u))
        return 0;

    const uint32_t begin = field<uint32_t>(self, 0xC);
    const uint32_t end = field<uint32_t>(self, 0x10);
    const int32_t deltaWords = static_cast<int32_t>(end - begin) >> 2;
    const uint32_t count = static_cast<uint32_t>(deltaWords) * 0x38E38E39u;
    if (count == 0u)
        return 0;

    const int32_t threshold = at<int32_t>(kData_Thresholds_C01799 + static_cast<uint32_t>(selection) * 4u);
    int32_t bestScore = -1;
    int32_t bestIndex = -1;
    uint32_t last = count;
    for (uint32_t i = 0; i < count; ++i)
    {
        const int32_t score = field<uint8_t>(gptr<void>(begin + i * 0x24u), 0x1F);
        if (score > threshold)
        {
            last = i;
            break;
        }
        if (bestScore < score)
        {
            bestScore = score;
            bestIndex = static_cast<int32_t>(i);
        }
    }
    if (bestIndex < 0)
        return 0;

    field<uint32_t>(outFirst, 0) = static_cast<uint32_t>(bestIndex);
    field<uint32_t>(outEnd, 0) = last;
    uint32_t sumAll = 0;
    uint32_t sumKept = 0;
    uint32_t hasBit1 = 0;
    for (uint32_t i = static_cast<uint32_t>(bestIndex); i < last; ++i)
    {
        const uint32_t record = field<uint32_t>(self, 0xC) + i * 0x24u;
        uint8_t flags = field<uint8_t>(gptr<void>(record), 0x20);
        flags = static_cast<uint8_t>(flags & 0xF7u);
        field<uint8_t>(gptr<void>(record), 0x20) = flags;
        const uint32_t weight = field<uint16_t>(gptr<void>(record), 0x1C);
        sumAll += weight;

        uint32_t keep = 1u;
        if ((flags & 1u) != 0u && (flags & 4u) != 0u)
        {
            keep = 0u;
        }
        else if (ring != 0u)
        {
            const uint32_t word0 = field<uint32_t>(gptr<void>(record), 0);
            const gptr<void> found = Game_FindRingEntry(gptr<void>(static_cast<uint32_t>(ring)),
                                                       field<int32_t>(gptr<void>(record), 4));
            if (found.addr != 0u && field<uint32_t>(found, 4) == word0)
            {
                keep = 0u;
                flags = static_cast<uint8_t>(field<uint8_t>(gptr<void>(record), 0x20) | 8u);
                field<uint8_t>(gptr<void>(record), 0x20) = flags;
            }
        }
        if (keep != 0u)
        {
            if ((flags & 2u) != 0u)
                hasBit1 = 1u;
            sumKept += weight;
        }
    }
    if (outSum.addr != 0u)
        field<int32_t>(outSum, 0) = static_cast<int32_t>(sumAll);
    if (hasBit1 != 0u)
        return -1;
    return static_cast<int64_t>(static_cast<int32_t>(sumKept));
}

GA2_END_DISC_NS
#endif
