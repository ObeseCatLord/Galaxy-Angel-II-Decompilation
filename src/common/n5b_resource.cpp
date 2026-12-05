// Named resource lookup of the common library (N5, group B): a table of eight records, each pointing at a header and
// a name-sorted array of 16 byte entries, searched by name (binary search with strcmp), and the reader that copies or
// decompresses the entry's data. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x0010d2e0, mugen-1 0x0010d348, mugen-2 0x0010d360, eigou-1 0x0010d348, eigou-2 0x0010d348; cluster 213
// Searches the eight records (0x28 bytes each, from kData_NamedTables) in order. A record is searched when its words
// +4 (header) and +0x24 are not zero: the header's word +4 is the number of entries, the word +8 of the record points at
// the entries (0x10 bytes each, the first word is the name, sorted for strcmp). Returns the entry whose name equals
// name (and stores the record's word +0xc through out when out is not null), else 0.
gptr<void> Common_FindNamedEntry(gptr<const char> name, gptr<uint32_t> out)
{
    uint32_t found = 0;
    int32_t i = 0;
    for (;;)
    {
        const uint32_t rec = kData_NamedTables + static_cast<uint32_t>(i) * 0x28u;
        const uint32_t header = at<uint32_t>(rec + 4u);
        if (header != 0u && at<uint32_t>(rec + 0x24u) != 0u)
        {
            uint32_t lo = at<uint32_t>(rec + 8u);
            uint32_t hi = lo + (at<uint32_t>(header + 4u) << 4);
            if (lo < hi)
            {
                for (;;)
                {
                    const int32_t d = static_cast<int32_t>(hi - lo);
                    const uint32_t sign = static_cast<uint32_t>(d) >> 31;
                    const int32_t half = ((d >> 4) + static_cast<int32_t>(sign)) >> 1;
                    const uint32_t mid = (static_cast<uint32_t>(half) << 4) + lo;
                    const int32_t c = Libc_strcmp(gptr<const char>(at<uint32_t>(mid)), name);
                    found = mid;
                    if (c == 0)
                        break;
                    if (c >= 0)
                        hi = mid;
                    else
                        lo = mid + 0x10u;
                    if (!(lo < hi))
                    {
                        found = 0;
                        break;
                    }
                }
            }
            else
                found = 0;
        }
        ++i;
        if (found != 0u)
        {
            if (out.addr != 0u)
                *out = at<uint32_t>(rec + 0xcu);
            return gptr<void>(found);
        }
        if (!(i < 8))
            return gptr<void>(0u);
    }
}

// orig zettai 0x0010d798, mugen-1 0x0010d800, mugen-2 0x0010d818, eigou-1 0x0010d800, eigou-2 0x0010d800; cluster 216
// The entry's word +8 (the size Common_ReadNamedEntry compares with its capacity and copies) of the entry named name,
// or -1 when there is none.
int32_t Common_GetNamedEntrySize(gptr<const char> name)
{
    const gptr<void> entry = Common_FindNamedEntry(name, gptr<uint32_t>(0u));
    if (entry.addr == 0u)
        return -1;
    return field<int32_t>(entry, 8);
}

// orig zettai 0x0010d7c8, mugen-1 0x0010d830, mugen-2 0x0010d848, eigou-1 0x0010d830, eigou-2 0x0010d830; cluster 217
// Reads the entry named name into dst. Returns -1 when there is no such entry or capacity is less than its size (+8).
// The data lies at the found record's word +0xc plus the entry's word +4: with a positive entry word +0xc it is an ARZ
// block of that many bytes (Arz_Decompress into dst, with the capacity as the in/out size); else it is copied as
// size bytes. Returns the entry's size (+8).
int32_t Common_ReadNamedEntry(gptr<const char> name, gptr<uint8_t> dst, int32_t capacity)
{
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the locals are at its sp + 0 and + 4
    const gptr<uint32_t> base = frame.ptr<uint32_t>(0);
    const gptr<int32_t> sizeSlot = frame.ptr<int32_t>(4);
    *sizeSlot = capacity;
    const gptr<void> entry = Common_FindNamedEntry(name, base);
    if (entry.addr == 0u)
        return -1;
    const int32_t size = field<int32_t>(entry, 8);
    if (capacity < size)
        return -1;
    const int32_t packed = field<int32_t>(entry, 0xc);
    if (packed > 0)
    {
        Arz_Decompress(dst, sizeSlot, gptr<const char>(*base + field<uint32_t>(entry, 4)), packed);
        return field<int32_t>(entry, 8);
    }
    Libc_memcpy(gptr<void>(dst.addr), gptr<const void>(*base + field<uint32_t>(entry, 4)), static_cast<uint32_t>(size));
    return field<int32_t>(entry, 8);
}
GA2_END_DISC_NS
