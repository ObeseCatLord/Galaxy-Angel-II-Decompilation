// The file cache of the common library (wave t9; string "common/fcache.c" of the program, db/functions-zettai.tsv): a doubly
// linked list of entries (name at +0, size at +0x80, packed size at +0x84, next at +0x88, previous at +0x8c, data at +0xc0)
// with a head and a tail word and an enabled flag. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The entry whose name equals `name` (strcmp of the name with the entry itself), or 0. The caller has tested the
    // enabled flag.
    uint32_t findEntry(gptr<const char> name)
    {
        uint32_t s0 = at<uint32_t>(kData_FcacheHead_4e90ec);
        if (s0 == 0u)
            return 0u;
        for (;;)
        {
            if (Libc_strcmp(name, gptr<const char>(s0)) == 0)
                return s0;
            s0 = field<uint32_t>(gptr<void>(s0), 0x88);
            if (s0 == 0u)
                return 0u;
        }
    }
}

// orig zettai 0x0010cf78, mugen-1 0x0010cfe0, mugen-2 0x0010cff8, eigou-1 0x0010cfe0, eigou-2 0x0010cfe0; cluster C00206
// Reads the cached file `name` into dst: -1 when the cache is disabled or has no such entry. The entry is moved to the head
// of the list. With a packed size (+0x84) above 0 the data (+0xc0) is Arz_Decompress-ed into dst with `capacity` as the
// in/out size (the result is the size the decompressor leaves); else its +0x80 bytes are copied and +0x80 is returned.
int32_t Common_FcacheRead(gptr<const char> name, gptr<uint8_t> dst, int32_t capacity)
{
    if (at<uint32_t>(kData_FcacheEnabled_4e90e8) == 0u)
        return -1;
    const uint32_t s1 = findEntry(name);
    if (s1 == 0u)
        return -1;
    const gptr<void> e(s1);
    // unlink
    const uint32_t next = field<uint32_t>(e, 0x88);
    uint32_t prev;
    if (next != 0u)
    {
        field<uint32_t>(gptr<void>(next), 0x8c) = field<uint32_t>(e, 0x8c);
        prev = field<uint32_t>(e, 0x8c);
    }
    else
        prev = field<uint32_t>(e, 0x8c);
    if (prev != 0u)
        field<uint32_t>(gptr<void>(prev), 0x88) = field<uint32_t>(e, 0x88);
    if (at<uint32_t>(kData_FcacheHead_4e90ec) == s1)
        at<uint32_t>(kData_FcacheHead_4e90ec) = field<uint32_t>(e, 0x88);
    if (at<uint32_t>(kData_FcacheTail_4e90f0) == s1)
        at<uint32_t>(kData_FcacheTail_4e90f0) = field<uint32_t>(e, 0x8c);
    field<uint32_t>(e, 0x88) = 0u;
    field<uint32_t>(e, 0x8c) = 0u;
    // link at the head
    const uint32_t head = at<uint32_t>(kData_FcacheHead_4e90ec);
    field<uint32_t>(e, 0x88) = head;
    if (head != 0u)
        field<uint32_t>(gptr<void>(head), 0x8c) = s1;
    field<uint32_t>(e, 0x8c) = 0u;
    at<uint32_t>(kData_FcacheHead_4e90ec) = s1;
    if (at<uint32_t>(kData_FcacheTail_4e90f0) == 0u)
        at<uint32_t>(kData_FcacheTail_4e90f0) = s1;
    const int32_t packed = field<int32_t>(e, 0x84);
    if (packed > 0)
    {
        ::ga2::GuestFrame frame(0x50); // the original's frame size; the in/out size is at sp + 0
        const gptr<int32_t> sizeSlot = frame.ptr<int32_t>(0);
        *sizeSlot = capacity;
        Arz_Decompress(dst, sizeSlot, gptr<const char>(s1 + 0xc0u), packed);
        return *sizeSlot;
    }
    Libc_memcpy(gptr<void>(dst.addr), gptr<const void>(s1 + 0xc0u), field<uint32_t>(e, 0x80));
    return field<int32_t>(e, 0x80);
}

// orig zettai 0x0010d1f8, mugen-1 0x0010d260, mugen-2 0x0010d278, eigou-1 0x0010d260, eigou-2 0x0010d260; cluster C00211
// The size (+0x80) of the cached file `name`; -1 when the cache is disabled or has no such entry.
int32_t Common_FcacheGetSize(gptr<const char> name)
{
    if (at<uint32_t>(kData_FcacheEnabled_4e90e8) == 0u)
        return -1;
    const uint32_t s = findEntry(name);
    if (s == 0u)
        return -1;
    return field<int32_t>(gptr<void>(s), 0x80);
}
GA2_END_DISC_NS
