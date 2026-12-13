#include "ga2gen.h"

#include "ga2/field.h"

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00168180, mugen-1 0x00172b68, mugen-2 0x00169c20, eigou-2 0x00173688; cluster C06827
// Selects the entry range, then counts entries whose flags have bit 2 clear after the selector's bit-3 cleanup.
int32_t Game_CountSelectedRangeEntries_C06827(gptr<void> self, uint64_t selection, uint64_t ring)
{
    ::ga2::GuestFrame frame(0x30);
    const gptr<uint32_t> local = frame.ptr<uint32_t>(0);
    if (Game_SelectEntryRangeByThreshold(self, selection, local, gptr<uint32_t>(local.addr + 4u),
                                         gptr<int32_t>(local.addr + 8u), ring) == 0)
        return 0;

    const uint32_t first = local[0];
    const uint32_t end = local[1];
    uint32_t counted = 0;
    uint32_t index = first;
    uint32_t remaining = end - first;
    uint32_t flags = field<uint8_t>(gptr<void>(field<uint32_t>(self, 0xC) + index * 0x20u), 0xF);
    while (remaining != 0u)
    {
        if ((flags & 1u) == 0u || (flags & 4u) == 0u)
        {
            if ((flags & 8u) == 0u)
                ++counted;
        }
        --remaining;
        ++index;
        if (remaining != 0u)
            flags = field<uint8_t>(gptr<void>(field<uint32_t>(self, 0xC) + index * 0x20u), 0xF);
    }
    return static_cast<int32_t>(counted);
}

GA2_END_DISC_NS
#endif
