// t216: the start of one file load: a record of the free list is filled with the file's data (read at once) or with what
// the reader thread needs, and queued. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The record's flag word: bits 16..30 count the uses, the rest stays.
    void nextUseT216(uint32_t record)
    {
        const uint32_t word = load<uint32_t>(record);
        const uint32_t counted = (0x10000u + (word & 0x7fff0000u)) & 0x7fff0000u;
        store<uint32_t>(record, (word & 0x8000ffffu) | counted);
    }
}

// orig zettai 0x001093d8, mugen-1 0x00109438, mugen-2 0x00109458, eigou-1 0x00109438, eigou-2 0x00109438; cluster C00157
// Takes a record off the free list (address 0 when it is empty, as the original), normalises the name and, unless it ends
// in a separator: reads the file into `dst` through the optional loader, a named entry or the file cache (state 5); else
// queues it with its directory entry (state 1; a compressed file gets a work buffer), or, without an entry and with
// deferring on, by name alone. Appends the record to the queued list and returns its flag word; -1 on failure (the
// popped record is not put back). Frame 0x450: the entry at +0, the name at +0x10, s0..s6 +0x410..+0x440, ra +0x448.
int32_t Common_StartFileLoad_C00157(gptr<const char> name, uint32_t dst, int64_t capacity, uint32_t owner, uint32_t user)
{
    ::ga2::GuestFrame frame(0x450u);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 7u; ++i)
        w114::save(frame, 0x410u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x448u, w114::kRa);
    const uint32_t freeList = kData_List_FreeLoads_t216;
    uint32_t record = 0u;
    uint32_t free = load<uint32_t>(freeList);
    if (free != 0u)
    {
        free -= 1u;
        record = load<uint32_t>(freeList + 4u);
        store<uint32_t>(freeList, free);
        if (free == 0u)
        {
            store<uint32_t>(freeList + 8u, 0u);
            store<uint32_t>(freeList + 4u, 0u);
        }
        else
            store<uint32_t>(freeList + 4u, load<uint32_t>(record + 0xb8u));
    }
    const uint32_t path = sp + 0x10u;
    (void)Sjis_NormalizePath(gptr<char>(path), name, 0x400);
    if (Sjis_EndsWithPathSeparator(gptr<const char>(path)) != 0u)
        return -1;
    (void)Common_WriteTextAndSuffix_C00168(gptr<const char>(path));

    int64_t read = 0;
    const uint32_t hook = load<uint32_t>(kData_Hook_PathLoad_t216);
    if (hook != 0u)
    {
        const uint32_t word = load<uint32_t>(kData_Hook_PathLoad_t216 + 4u);
        read = static_cast<int64_t>(::ga2::call<uint64_t(uint32_t, uint32_t, uint64_t, uint32_t)>(
            hook, path, dst, static_cast<uint64_t>(capacity), word));
    }
    if (read <= 0)
        read = Common_ReadNamedEntry(gptr<const char>(path), gptr<uint8_t>(dst), static_cast<int32_t>(capacity));
    if (read <= 0)
        read = Common_FcacheRead(gptr<const char>(path), gptr<uint8_t>(dst), static_cast<int32_t>(capacity));

    const uint32_t doneList = kData_List_DoneLoads_t216;
    const auto append = [&](uint32_t count) {
        if (count != 0u)
            store<uint32_t>(load<uint32_t>(doneList + 8u) + 0xb8u, record);
        else
            store<uint32_t>(doneList + 4u, record);
        store<uint32_t>(doneList + 8u, record);
        store<uint32_t>(doneList, count + 1u);
        return load<int32_t>(record);
    };

    if (read > 0)
    {
        nextUseT216(record);
        const uint32_t done = static_cast<uint32_t>(read);
        store<uint32_t>(record + 4u, 5u);
        store<uint32_t>(record + 0xa0u, done);
        store<uint32_t>(record + 0xa8u, done);
        store<uint32_t>(record + 8u, owner);
        const uint32_t count = load<uint32_t>(doneList);
        store<uint32_t>(record + 0xcu, user);
        store<uint32_t>(record + 0xb8u, 0u);
        return append(count);
    }

    if (Common_GetPathEntryInfo(gptr<const char>(path), gptr<uint32_t>(sp)) != 0u)
    {
        const int32_t size = load<int32_t>(sp + 8u);
        if (capacity < static_cast<int64_t>(size))
            return -1;
        const int32_t packed = load<int32_t>(sp + 0xcu);
        const uint32_t source = load<uint32_t>(sp);
        if (packed == 0)
        {
            const uint32_t place = load<uint32_t>(sp + 4u);
            (void)Libc_strncpy(gptr<char>(record + 0x10u), gptr<const char>(source), 0x7fu);
            store<uint8_t>(record + 0x8fu, 0u);
            nextUseT216(record);
            store<uint32_t>(record + 0x98u, 0xffffffffu);
            store<uint32_t>(record + 0x9cu, place);
            store<uint32_t>(record + 0xa0u, static_cast<uint32_t>(size));
            store<uint32_t>(record + 4u, 1u);
            store<uint32_t>(record + 0x90u, 1u);
            store<uint32_t>(record + 0x94u, 1u);
            store<uint32_t>(record + 0xacu, 0u);
            store<uint32_t>(record + 0xa4u, 0u);
            store<uint32_t>(record + 0xa8u, 0u);
            store<uint32_t>(record + 0xb0u, dst);
            const uint32_t count = load<uint32_t>(doneList);
            store<uint32_t>(record + 8u, owner);
            store<uint32_t>(record + 0xcu, user);
            store<uint32_t>(record + 0xb4u, 0u);
            store<uint32_t>(record + 0xb8u, 0u);
            return append(count);
        }
        const uint32_t place = load<uint32_t>(sp + 4u);
        (void)Libc_strncpy(gptr<char>(record + 0x10u), gptr<const char>(source), 0x7fu);
        store<uint8_t>(record + 0x8fu, 0u);
        store<uint32_t>(record + 0x94u, 1u);
        store<uint32_t>(record + 0x98u, 0xffffffffu);
        store<uint32_t>(record + 0x9cu, place);
        store<uint32_t>(record + 0xa0u, static_cast<uint32_t>(size));
        store<uint32_t>(record + 0xb0u, dst);
        store<uint32_t>(record + 0x90u, 1u);
        store<uint32_t>(record + 0xacu, 0u);
        store<uint32_t>(record + 0xa4u, static_cast<uint32_t>(packed));
        if (packed > 0)
        {
            const uint32_t plus = static_cast<uint32_t>(packed) + 0x3fu;
            const uint32_t fix = static_cast<uint32_t>(packed) + 0x7eu;
            const int32_t biased = static_cast<int32_t>(static_cast<int32_t>(plus) < 0 ? fix : plus);
            const uint32_t bytes = static_cast<uint32_t>(biased >> 6) << 6;
            const gptr<void> buffer =
                C00023(gptr<void>(kData_Obj_LoadHeap_t216),
                       static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(bytes))), 0x40u,
                       gptr<const char>(kData_Str_LoadBufferName_t216), gptr<const char>(kData_Str_LoadBufferFile_t216), 0x69cu);
            store<uint32_t>(record + 0xb4u, buffer.addr);
        }
        else
            store<uint32_t>(record + 0xb4u, 0u);
        nextUseT216(record);
        store<uint32_t>(record + 4u, 1u);
        store<uint32_t>(record + 0xa8u, 0u);
        store<uint32_t>(record + 8u, owner);
        const uint32_t count = load<uint32_t>(doneList);
        store<uint32_t>(record + 0xcu, user);
        store<uint32_t>(record + 0xb8u, 0u);
        return append(count);
    }

    if (load<uint32_t>(kData_Word_DeferMissing_t216) == 0u)
        return -1;
    (void)Libc_strncpy(gptr<char>(record + 0x10u), gptr<const char>(path), 0x7fu);
    store<uint8_t>(record + 0x8fu, 0u);
    nextUseT216(record);
    store<uint32_t>(record + 4u, 1u);
    store<uint32_t>(record + 0x98u, 0xffffffffu);
    store<uint32_t>(record + 0x90u, 0u);
    store<uint32_t>(record + 0x94u, 0u);
    store<uint32_t>(record + 0xacu, 0u);
    store<uint32_t>(record + 0xa0u, 0u);
    store<uint32_t>(record + 0x9cu, 0u);
    store<uint32_t>(record + 0xa4u, 0u);
    store<uint32_t>(record + 0xa8u, 0u);
    store<uint32_t>(record + 0xb0u, dst);
    const uint32_t count = load<uint32_t>(doneList);
    store<uint32_t>(record + 8u, owner);
    store<uint32_t>(record + 0xcu, user);
    store<uint32_t>(record + 0xb4u, 0u);
    store<uint32_t>(record + 0xb8u, 0u);
    return append(count);
}
GA2_END_DISC_NS
