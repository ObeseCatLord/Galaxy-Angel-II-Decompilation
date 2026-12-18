// Container releases of the game area (wave t87): the destruction of the two pointer tables of an object, C01764 (every disc; zettai
// and mugen-2 have one form, mugen-1, eigou-1 and eigou-2 another). Names are descriptive (no symbols); every number that differs
// between the discs is taken from that disc's instruction listing. The heap and the file string are the repalloc objects of
// db/wave/t87.data.tsv.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t87.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The element chain of one bucket array of C01764: the block at `array - 8` holds the element count (8 byte elements follow
    // at `array`). The elements are taken from the last to the first (a list release through C06382 on the element, then the
    // payload pointer at element +4 to the default heap through C00024, line 0x86); `table` is the word of the object that holds the
    // table of arrays, `slot` the byte offset of this bucket's array in it, which is read again after every element (the loop ends
    // when the first element has been handled). The block of the array (array - 8) is released at the end through C00062.
    void releaseBucketArray(gptr<void> self, uint32_t tableOffset, uint32_t slotOffset, uint32_t array)
    {
        uint32_t last = array + (field<uint32_t>(gptr<void>(array), 0u - 8u) << 3);
        if (array != last)
        {
            uint32_t element = last - 8u;
            for (;;)
            {
                Game_ReleaseListNodes_C06382(gptr<void>(element));
                (void)C00024(gptr<void>(kData_Heap_2b6420), gptr<void>(field<uint32_t>(gptr<void>(element), 4)), kData_File_2e0140, 0x86u);
                const uint32_t table = field<uint32_t>(self, tableOffset);
                const uint32_t first = at<uint32_t>(table + slotOffset);
                if (first == element)
                    break;
                element -= 8u;
            }
        }
        const uint32_t table = field<uint32_t>(self, tableOffset);
        (void)C00062(gptr<void>(at<uint32_t>(table + slotOffset) - 8u));
    }
}

// orig zettai 0x001664a8, mugen-1 0x00170de8, mugen-2 0x00167f48, eigou-1 0x00174ab8, eigou-2 0x00171908; cluster C01764
// descriptive name: destroys the two pointer tables of an object and, with bit 0 of flags, the object itself.
// zettai and mugen-2 form: the number of buckets is ((word +4 + 7, or + 14 when that is negative) >> 3) + 1 (signed 32 bit); the
// table at the word +0x24 holds one block per bucket (released through C00062 when not null, the table itself too), the table at the
// word +0x14 one bucket array per bucket (see releaseBucketArray), and then the table +0x14 and the block at word +0 follow (C00062
// when not null).
// mugen-1, eigou-1 and eigou-2 form: the bucket count is the (signed) word +0xc, read again after every release; the first table
// is the word +0x2c, the second the word +0x1c.
// Returns C00060(self) (a tail call) with bit 0 of flags set, else 0 (the listing's andi).
uint64_t Game_ReleaseBucketTables_C01764(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFirstTable = 0x24u, kSecondTable = 0x14u;
    const auto bucketCount = [&]() {
        const uint32_t n = field<uint32_t>(self, 4);
        uint32_t shifted = n + 7u;
        if (static_cast<int32_t>(shifted) < 0)
            shifted = n + 14u;
        return static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(shifted) >> 3) + 1u);
    };
    int32_t count = bucketCount();
    if (count > 0)
    {
        uint32_t first = field<uint32_t>(self, kFirstTable);
        uint32_t index = 0;
        uint32_t offset = 0;
        do
        {
            ++index;
            const uint32_t block = at<uint32_t>(first + offset);
            if (block != 0u)
            {
                (void)C00062(gptr<void>(block));
                first = field<uint32_t>(self, kFirstTable);
            }
            offset = index << 2;
        } while (static_cast<int32_t>(index) < count);
    }
#else
    constexpr uint32_t kFirstTable = 0x2Cu, kSecondTable = 0x1Cu;
    int32_t count = field<int32_t>(self, 0xC);
    if (count > 0)
    {
        uint32_t first = field<uint32_t>(self, kFirstTable);
        uint32_t index = 0;
        uint32_t offset = 0;
        do
        {
            ++index;
            const uint32_t block = at<uint32_t>(first + offset);
            if (block != 0u)
            {
                (void)C00062(gptr<void>(block));
                count = field<int32_t>(self, 0xC);
                first = field<uint32_t>(self, kFirstTable);
            }
            offset = index << 2;
        } while (static_cast<int32_t>(index) < count);
    }
#endif
    {
        const uint32_t first = field<uint32_t>(self, kFirstTable);
        if (first != 0u)
            (void)C00062(gptr<void>(first));
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    count = bucketCount();
#else
    count = field<int32_t>(self, 0xC);
#endif
    if (count > 0)
    {
        uint32_t bucket = 0;
        do
        {
            const uint32_t slot = bucket << 2;
            const uint32_t table = field<uint32_t>(self, kSecondTable);
            const uint32_t array = at<uint32_t>(table + slot);
            ++bucket;
            if (array != 0u)
            {
                releaseBucketArray(self, kSecondTable, slot, array);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
                count = field<int32_t>(self, 0xC);
#endif
            }
        } while (static_cast<int32_t>(bucket) < count);
    }
    {
        const uint32_t second = field<uint32_t>(self, kSecondTable);
        if (second != 0u)
            (void)C00062(gptr<void>(second));
        const uint32_t object = field<uint32_t>(self, 0);
        if (object != 0u)
            (void)C00062(gptr<void>(object));
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}
GA2_END_DISC_NS
