// t63: file cache entry copy, a sorted name table search, name slot tables, the release of the three buffers of a
// CIdxRead-style object and the scene control's deleting destructor.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t63.h"
#include "ga2/field.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x12a0f8, mugen-1 0x12a970, mugen-2 0x12a7b8, eigou-1 0x12aad0, eigou-2 0x12a970; cluster C00732
// (entry routine only: the dossier size is 164 bytes, the listing ends after 100)
// descriptive name (file common/filecache.cpp by the link order): the data part of Common_ReadCacheEntry_C00726 for an entry
// that is already chosen (entry layout as there: size +0x80, packed size +0x84, data +0xc0). Returns 0 when the size
// (the word at +0x80 sign-extended to 64 bits) is above limit (unsigned 64 bit compare); else copies the data into dst
// (Libc_memcpy of size bytes when the packed size is 0, else Arz_Decompress with the low word of limit as the capacity,
// kept in a frame word at sp + 0) and returns 1. The first argument (a0) is not used.
uint32_t Common_ReadCacheEntryData_C00732(uint64_t unused, gptr<void> entry, gptr<void> dst, uint64_t limit)
{
    const uint32_t size = field<uint32_t>(entry, 0x80);
    if (limit < static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(size))))
        return 0u;
    const uint32_t packed = field<uint32_t>(entry, 0x84);
    if (packed == 0u)
    {
        Libc_memcpy(dst, gptr<const void>(entry.addr + 0xc0u), size);
        return 1u;
    }
    ::ga2::GuestFrame frame(0x20u); // the original's frame size; the capacity word is at its sp + 0
    const gptr<int32_t> capacity = frame.ptr<int32_t>(0);
    *capacity = static_cast<int32_t>(static_cast<uint32_t>(limit));
    Arz_Decompress(gptr<uint8_t>(dst.addr), capacity, gptr<const char>(entry.addr + 0xc0u), static_cast<int32_t>(packed));
    return 1u;
}

// orig zettai 0x10d9d8, mugen-1 0x10da40, mugen-2 0x10da58, eigou-1 0x10da40, eigou-2 0x10da40; cluster C00221
// descriptive name: binary search of the table of 0x10 byte entries (count at +4 of the object, first entry at +8; the
// first word of an entry is its name, sorted for Libc_strcmp) for name. Returns the entry whose name equals name, else 0.
// The bounds are the sign-extended registers of the listing compared with SLTU, which orders them as unsigned 32 bit
// values (a bound with bit 31 set is above every other without it). A distance of 2^31 bytes or more cannot be told apart
// from a negative one: the middle is taken from the signed distance as the listing does (srl 31 / sra 4 / sra 1).
gptr<void> Common_FindSortedNameEntry_C00221(gptr<void> table, gptr<const char> name)
{
    uint32_t lo = field<uint32_t>(table, 8);
    uint32_t hi = lo + (field<uint32_t>(table, 4) << 4);
    while (lo < hi)
    {
        const uint32_t distance = hi - lo;
        const int32_t half = (static_cast<int32_t>(distance) >> 4) + static_cast<int32_t>(distance >> 31);
        const uint32_t mid = (static_cast<uint32_t>(half >> 1) << 4) + lo;
        const int32_t c = Libc_strcmp(gptr<const char>(field<uint32_t>(gptr<void>(mid), 0)), name);
        if (c == 0)
            return gptr<void>(mid);
        if (c >= 0)
            hi = mid;
        else
            lo = mid + 0x10u;
    }
    return gptr<void>(0u);
}

// orig zettai 0x10fb88, mugen-1 0x10fbf0, mugen-2 0x10fc08, eigou-1 0x10fbf0, eigou-2 0x10fbf0; cluster C00249
// descriptive name (source string common/cidxread.cpp): when the word at +4 of self is not null, releases it through C00024 on
// the default heap (file string kData_File_C00249, line 0x11c) and clears it; then the same for the word at +8 (line 0x120)
// when it is not null and for the word at +0xc (line 0x125) when it is not null. Nothing happens when the word at +4 is null.
void Common_ReleaseThreeBuffers_C00249(gptr<void> self)
{
    const uint32_t first = field<uint32_t>(self, 4);
    if (first == 0u)
        return;
    const gptr<void> heap(kData_Heap_C00249);
    const gptr<const char> file(kData_File_C00249);
    C00024(heap, gptr<void>(first), file.addr, 0x11cu);
    const uint32_t second = field<uint32_t>(self, 8);
    field<uint32_t>(self, 4) = 0u;
    if (second != 0u)
    {
        C00024(heap, gptr<void>(second), file.addr, 0x120u);
        field<uint32_t>(self, 8) = 0u;
    }
    const uint32_t third = field<uint32_t>(self, 0xc);
    if (third != 0u)
    {
        C00024(heap, gptr<void>(third), file.addr, 0x125u);
        field<uint32_t>(self, 0xc) = 0u;
    }
}

// orig zettai 0x27da98, mugen-1 0x2995f8, mugen-2 0x27f558, eigou-1 0x2a6378, eigou-2 0x29a678; cluster C06073
// CSceneControl virtual slot 1 (db/classes.tsv, vtable name from the dossier): the deleting destructor. Stores the class vtable
// (kData_Vtbl_CSceneControl) at +0x34, walks the 8 byte elements of the vector at +0x18..+0x1c (nothing is done per element:
// the walk is a register only loop and is not carried out), releases the vector buffer (+0x18) through C00024 on the default
// heap when it is not null (file common/repalloc.h, line 0x86), then returns C00060(self) when bit 0 of flags is set and 0
// otherwise (v0 is the `andi` of the flag test). The original also saves the buffer pointer in its dead frame word.
uint64_t CSceneControl_vfn_1(gptr<void> self, uint32_t flags)
{
    const uint32_t buffer = field<uint32_t>(self, 0x18);
    field<uint32_t>(self, 0x34) = kData_Vtbl_CSceneControl;
    if (buffer != 0u)
        C00024(gptr<void>(kData_Heap_C06073), gptr<void>(buffer), kData_File_C06073, 0x86u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x138290, mugen-1 0x138e08, mugen-2 0x138ab8, eigou-1 0x138f68, eigou-2 0x139b20; cluster C00967
// descriptive name: searches the slots of 0x40 bytes (kData_Table_C00967, count word kData_Count_C00967, signed, read again
// after every miss) for one whose text equals name (Libc_strcmp). The first byte of the slot found is cleared and its index
// returned; -1 when there is none.
int32_t Common_ClearNamedSlot_C00967(gptr<const char> name)
{
    int32_t index = 0;
    if (at<int32_t>(kData_Count_C00967) > 0)
    {
        uint32_t slot = kData_Table_C00967;
        for (;;)
        {
            if (Libc_strcmp(gptr<const char>(slot), name) == 0)
            {
                at<uint8_t>(slot) = 0;
                return index;
            }
            ++index;
            slot += 0x40u;
            if (!(index < at<int32_t>(kData_Count_C00967)))
                break;
        }
    }
    return -1;
}

// orig zettai 0x1384a8, mugen-1 0x139020, mugen-2 0x138cd0, eigou-1 0x139180, eigou-2 0x139d38; cluster C00970
// descriptive name: searches the 0x30 byte entries (table pointer word kData_Ptr_C00970, read again for every entry; count
// word kData_Count_C00970, signed) for one whose text equals name (Libc_strcmp). Returns 1 when the entry's word at +0x2c is
// 4, 0 when it is another value or no entry matches.
uint32_t Common_IsNamedEntryKind4_C00970(gptr<const char> name)
{
    int32_t index = 0;
    uint32_t offset = 0u;
    if (at<int32_t>(kData_Count_C00970) > 0)
    {
        for (;;)
        {
            const uint32_t entry = at<uint32_t>(kData_Ptr_C00970) + offset;
            if (Libc_strcmp(gptr<const char>(entry), name) == 0)
            {
                const uint32_t base = at<uint32_t>(kData_Ptr_C00970) + offset;
                return at<uint32_t>(base + 0x2cu) == 4u ? 1u : 0u;
            }
            ++index;
            offset += 0x30u;
            if (!(index < at<int32_t>(kData_Count_C00970)))
                break;
        }
    }
    return 0u;
}
GA2_END_DISC_NS
