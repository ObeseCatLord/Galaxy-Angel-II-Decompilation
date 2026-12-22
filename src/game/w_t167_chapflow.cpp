// Wave t167, game: vector<ChapFlowData>::insert(position, count, value). A record is 0x38 bytes: two words and three
// sub-vectors {?, begin, end, cap} of 0x24 byte elements at +8, +0x18, +0x28; the vector is {?, begin, end, cap}.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t167.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint32_t load167(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    void store167(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }
    uint64_t sx167(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // (bytes >> 3) times the inverse of 7: the number of 0x38 byte records.
    uint32_t records167(uint32_t bytes)
    {
        return static_cast<uint32_t>(static_cast<int32_t>(bytes) >> 3) * 0xb6db6db7u;
    }

    void release167(uint32_t storage)
    {
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(storage), sx167(kData_Str_ChapFlowFile_t167), 0x86u);
    }

    uint32_t allocate167(uint32_t bytes, uint32_t label)
    {
        return C00022(gptr<void>(kData_Heap_Default), sx167(bytes), 0x10u, gptr<const char>(label),
                      gptr<const char>(kData_Str_ChapFlowFile_t167), 0x7bu)
            .addr;
    }

    // Releases the storage of the three sub-vectors of a record, the last one first. Each one's begin is also written to
    // sp +0x60, whether or not there is storage.
    void releaseRecord167(uint32_t record, uint32_t sp)
    {
        for (const uint32_t vector : {0x28u, 0x18u, 0x08u})
        {
            const uint32_t storage = load167(record + vector + 4u);
            store167(sp + 0x60u, storage);
            if (storage != 0u)
                release167(storage);
        }
    }

    // Builds at `to` a copy of the three sub-vectors of the record at `from` (allocate to size, copy the elements). The
    // bounds of the next source sub-vector are read before the previous copy's end is stored. Returns the address of the
    // end word of the last copy and the value to store there.
    struct PendingEnd
    {
        uint32_t address, value;
    };
    PendingEnd copySubVectors167(uint32_t to, uint32_t from, uint32_t sp)
    {
        PendingEnd pending{0u, 0u};
        for (uint32_t index = 0u; index < 3u; ++index)
        {
            const uint32_t source = from + 8u + 0x10u * index, target = to + 8u + 0x10u * index;
            uint32_t end = load167(source + 8u);
            uint32_t begin = load167(source + 4u);
            if (index != 0u)
            {
                store167(pending.address, pending.value);
                store167(target + 4u, 0u);
                store167(target + 8u, 0u);
                store167(target + 0xcu, 0u);
            }
            const uint32_t words = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2);
            const uint32_t count = words * 0x38e38e39u; // bytes / 0x24
            uint32_t block = 0u;
            if (count != 0u)
            {
                block = allocate167(words << 2, load167(kData_Ptr_ChapFlowTempTag_t167));
                end = load167(source + 8u);
                begin = load167(source + 4u);
            }
            store167(target + 4u, block);
            store167(target + 8u, block);
            store167(target + 0xcu, block + count * 0x24u);
            store167(sp + 0x60u, block);
            const gptr<void> copied = Game_UninitCopyRecords24_C06550(sx167(begin), sx167(end), sx167(block));
            pending = PendingEnd{target + 8u, copied.addr};
        }
        return pending;
    }
}

// orig zettai 0x292198, mugen-1 0x2ae648, mugen-2 0x293ca8, eigou-1 0x2bc690, eigou-2 0x2af6c8; cluster C06545
// descriptive name (RA_ChapFlowData): inserts `count` copies of *value before `position`. count is tested as a whole
// register; the free capacity and the size are compared with it unsigned.
void Game_ChapFlowVectorInsertFill_C06545(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0xf0u);
    w114::save(frame, 0xb8, w114::kS3);
    w114::save(frame, 0xc0, w114::kS4);
    w114::save(frame, 0xd8, 23u);
    w114::save(frame, 0xa0, w114::kS0);
    w114::save(frame, 0xa8, w114::kS1);
    w114::save(frame, 0xb0, w114::kS2);
    w114::save(frame, 0xc8, w114::kS5);
    w114::save(frame, 0xd0, 22u);
    w114::save(frame, 0xe0, 30u);
    w114::save(frame, 0xe8, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t vector = self.addr;
    const uint32_t at = static_cast<uint32_t>(position);
    store167(sp, static_cast<uint32_t>(count));
    if (count == 0u)
        return;

    const uint32_t capacityEnd = load167(vector + 0xcu);
    const uint32_t finish = load167(vector + 8u);
    const uint32_t spare = records167(capacityEnd - finish);
    if (sx167(spare) < count)
    {
        // no room: a new block of size + max(size, count) records
        const uint32_t begin = load167(vector + 4u);
        const uint32_t size = records167(load167(vector + 8u) - begin);
        store167(sp + 0x94u, size);
        const uint32_t grow = sx167(size) < count ? load167(sp) : load167(sp + 0x94u);
        const uint32_t capacity = size + grow;
        uint32_t block = 0u;
        uint32_t first = begin;
        if (capacity != 0u)
        {
            block = allocate167(capacity * 0x38u, load167(kData_Ptr_ChapFlowTag_t167));
            first = load167(vector + 4u);
        }
        store167(sp + 0x90u, block);
        uint32_t end = Game_ChapFlowDataUninitCopy_C06544(sx167(first), position, sx167(block)).addr;
        store167(sp + 0x90u, end);
        end = Game_ChapFlowDataUninitFill_C06548(sx167(end), static_cast<int32_t>(load167(sp)), value).addr;
        store167(sp + 0x90u, end);
        const uint32_t newEnd =
            Game_ChapFlowDataUninitCopy_C06544(position, sx167(load167(vector + 8u)), sx167(end)).addr;
        const uint32_t oldEnd = load167(vector + 8u);
        const uint32_t oldFirst = load167(vector + 4u);
        store167(sp + 0x90u, oldFirst);
        for (uint32_t record = oldFirst; record != oldEnd; record += 0x38u)
            releaseRecord167(record, sp);
        const uint32_t oldBegin = load167(vector + 4u);
        if (oldBegin != 0u)
            release167(oldBegin);
        store167(vector + 8u, newEnd);
        store167(vector + 4u, block);
        store167(vector + 0xcu, block + capacity * 0x38u);
        return;
    }

    // room: copy the value first (it may lie in the range that moves)
    const uint32_t source = value.addr;
    const uint32_t temporary = sp + 0x10u;
    const uint32_t word1 = load167(source + 4u);
    const uint32_t word0 = load167(source);
    store167(temporary + 0xcu, 0u);
    store167(temporary, word0);
    store167(temporary + 0x10u, 0u);
    store167(temporary + 4u, word1);
    store167(temporary + 0x14u, 0u);
    const PendingEnd pending = copySubVectors167(temporary, source, sp);
    const uint32_t end = load167(vector + 8u);
    store167(pending.address, pending.value);
    const uint32_t eighths = static_cast<uint32_t>(static_cast<int32_t>(end - at) >> 3);
    const uint32_t after = eighths * 0xb6db6db7u; // records from position to the end
    const uint32_t wanted = load167(sp);
    if (wanted < after)
    {
        const uint32_t moved = wanted * 0x38u;
        store167(sp + 0x90u, end);
        (void)Game_ChapFlowDataUninitCopy_C06544(sx167(end - moved), sx167(end), sx167(end));
        const uint32_t finishNow = load167(vector + 8u);
        const uint32_t bytes = load167(sp) * 0x38u;
        uint32_t from = end - bytes, to = end;
        int32_t left = static_cast<int32_t>(records167(from - at));
        store167(vector + 8u, finishNow + bytes);
        for (; left > 0; --left)
        {
            // backwards assignment
            from -= 0x38u;
            to -= 0x38u;
            store167(to, load167(from));
            store167(to + 4u, load167(from + 4u));
            (void)Common_AssignRecordVector36_C06546(sx167(to + 8u), sx167(from + 8u));
            (void)Common_AssignRecordVector36_C06546(sx167(to + 0x18u), sx167(from + 0x18u));
            (void)Common_AssignRecordVector36_C06546(sx167(to + 0x28u), sx167(from + 0x28u));
        }
        Game_FillRecords38_C06551(position, sx167(at + load167(sp) * 0x38u), sx167(temporary));
    }
    else
    {
        store167(sp + 0x90u, end);
        (void)Game_ChapFlowDataUninitFill_C06548(sx167(end), static_cast<int32_t>(wanted - after),
                                                 gptr<const void>(temporary));
        const uint32_t middle = load167(vector + 8u) + (load167(sp) - after) * 0x38u;
        store167(vector + 8u, middle);
        store167(sp + 0x90u, middle);
        (void)Game_ChapFlowDataUninitCopy_C06544(position, sx167(end), sx167(middle));
        store167(vector + 8u, load167(vector + 8u) + (eighths << 3));
        Game_FillRecords38_C06551(position, sx167(end), sx167(temporary));
    }
    releaseRecord167(temporary, sp);
}
GA2_END_DISC_NS
