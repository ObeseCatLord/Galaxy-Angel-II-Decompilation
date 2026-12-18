// vector<CTaskGroup record>::insert(position, count, value) (wave t90, C06112): the container of the 0x10 byte tree records of
// src/game/w_t66_task_group_trees.cpp (header node pointer +4, count +8, byte +0xc; allocation tag "RA:CTaskGroup", common/repalloc.h).
// The listing has the shape of C06563 / C06618 (src/game/w_t87_fill_insert.cpp, w_t90_fill_insert.cpp) with record callees that
// allocate and release (C06119 copy, C06120 fill-n, C06122 assign-range, C06113 assign) and a temporary copy of the value that is
// built in the frame (sp + 0x10) and destroyed again. Names are descriptive (no symbols).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/data_addr_wave_t90.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void put(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }

    // After a tree copy: the record's header node (+4) holds the root at +4. Its leftmost node (the +8 chain from the root) is stored at
    // header + 8; then the rightmost (the +0xc chain, from the root read again through the record) is found and returned with the slot
    // header + 0xc it belongs to (the caller stores it after its own load).
    uint32_t walkExtremes(uint32_t record, uint32_t &rightSlot)
    {
        {
            const uint32_t head = word(record, 4);
            uint32_t a0 = word(head, 4);
            uint32_t step = word(a0, 8);
            if (step != 0u)
            {
                do
                {
                    a0 = step;
                    step = word(a0, 8);
                } while (step != 0u);
            }
            put(head + 8u, 0, a0);
        }
        const uint32_t head = word(record, 4);
        rightSlot = head + 0xCu;
        uint32_t a0 = word(head, 4);
        uint32_t step = word(a0, 0xC);
        if (step != 0u)
        {
            do
            {
                a0 = step;
                step = word(a0, 0xC);
            } while (step != 0u);
        }
        return a0;
    }

    // The record copy of the listing (the same body as the callees C06119 / C06120): header node from C00022 (0x14 bytes, line 0x7b,
    // the word kData_Label_TaskGroupTag as name), the byte at +0xc, the tree copy (C06118) or an empty header, the count from +8.
    void copyRecord(uint32_t dst, uint32_t src)
    {
        put(dst, 4, 0u);
        const uint32_t label = at<uint32_t>(kData_Label_TaskGroupTag);
        const uint32_t node = C00022(gptr<void>(kData_Heap_Default), 0x14u, 0x10u, gptr<const char>(label),
                                     gptr<const char>(kData_File_Repalloc_2d8610), 0x7bu)
                                  .addr;
        put(dst, 8, 0u);
        put(dst, 4, node);
        field<uint8_t>(gptr<void>(dst), 0xC) = field<uint8_t>(gptr<void>(src), 0xC);
        const uint32_t root = word(word(src, 4), 4);
        if (root != 0u)
        {
            put(node, 0, 0u);
            const uint32_t copy = Game_CopyTaskGroupTree_C06118(widen(dst), gptr<void>(root), gptr<void>(node)).addr;
            put(word(dst, 4), 4, copy);
            uint32_t slot = 0u;
            const uint32_t rightmost = walkExtremes(dst, slot);
            put(slot, 0, rightmost);
        }
        else
        {
            put(node, 4, 0u);
            put(node, 0, 0u);
            put(word(dst, 4), 8, word(dst, 4));
            put(word(dst, 4), 0xC, word(dst, 4));
        }
        put(dst, 8, word(src, 8));
    }

    void releaseHeader(uint32_t header)
    {
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(header), kData_File_Repalloc_2d8610, 0x86u);
    }

    // Releases the nodes of the left chain below `root` (each node's right subtree through C06121(record, right) first, then the node
    // through C00024), `record` being the register the listing passes as the first argument.
    void releaseChain(uint32_t record, uint32_t root)
    {
        uint32_t node = root;
        do
        {
            const uint32_t right = word(node, 0xC);
            C06121(gptr<void>(record), gptr<void>(right));
            const uint32_t left = word(node, 8);
            (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(node), kData_File_Repalloc_2d8610, 0x86u);
            node = left;
        } while (node != 0u);
    }

    // The end of the insert with room: the temporary record in the frame is destroyed. A non-zero count at +8 releases the tree (when it
    // has a root) and resets the header node (+8 = +0xc = the header, +4 = 0, count 0); the header node is released.
    void destroyTemporary(uint32_t temp)
    {
        if (word(temp, 8) != 0u)
        {
            const uint32_t root = word(word(temp, 4), 4);
            if (root != 0u)
                releaseChain(temp, root);
            const uint32_t header = word(temp, 4);
            put(temp, 8, 0u);
            put(header, 8, header);
            put(word(temp, 4), 4, 0u);
            put(word(temp, 4), 0xC, word(temp, 4));
        }
        releaseHeader(word(temp, 4));
    }
}

// orig zettai 0x0027edf8, mugen-1 0x0029a958, mugen-2 0x002808b8, eigou-1 0x002a76d8, eigou-2 0x0029b9d8; cluster C06112
// descriptive name: vector::insert(position, count, value) of a container of CTaskGroup tree records (0x10 bytes; begin +4, end +8,
// capacity +0xc). count is a whole register (zero ends the function; the room test is an unsigned compare of the sign-extended room
// against it). With room a temporary copy of the value is made in the frame, then either the last count records are copied up
// (C06119), the middle assigned back record by record (C06113) and the range assigned the value (C06122), or the range past the end is
// filled (C06120), the tail copied behind it and the old tail range assigned; the temporary is destroyed. Without room a buffer of
// size + max(size, count) records is allocated (C00022, the word kData_Label_2b64cc_t90 as name, line 0x7b), the head copied, count
// copies of the value (the original, not the temporary) and the tail copied into it, every old record destroyed (its tree released
// when its count is not 0, its header node released) and the old block released (C00024, line 0x86).
void Game_VectorFillInsertTaskGroup_C06112(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    if (count == 0u)
        return;
    const uint32_t n = static_cast<uint32_t>(count);              // sw a2, 0(sp)
    const uint32_t pos = static_cast<uint32_t>(position);
    const uint32_t finish0 = word(self.addr, 8);
    const uint32_t room = static_cast<uint32_t>(static_cast<int32_t>(word(self.addr, 0xC) - finish0) >> 4);
    if (!(widen(room) < count))
    {
        ::ga2::GuestFrame frame(0x90u);
        const uint32_t temp = frame.addr() + 0x10u;
        copyRecord(temp, value.addr);
        const uint32_t finish = word(self.addr, 8);
        const uint32_t after = static_cast<uint32_t>(static_cast<int32_t>(finish - pos) >> 4);
        if (widen(n) < widen(after))
        {
            (void)Game_CopyTaskGroupRecords_C06119(widen(finish - (n << 4)), widen(finish), widen(finish));
            const uint32_t newFinish = word(self.addr, 8) + (n << 4);
            uint32_t destination = finish;
            uint32_t source = finish - (n << 4);
            int32_t moves = static_cast<int32_t>(source - pos) >> 4;
            put(self.addr, 8, newFinish);
            if (moves > 0)
            {
                do
                {
                    destination -= 0x10u;
                    source -= 0x10u;
                    --moves;
                    (void)Game_AssignTaskGroupTree_C06113(widen(destination), widen(source));
                } while (moves > 0);
            }
            Game_AssignTaskGroupRecords_C06122(position, widen(pos + (n << 4)), widen(temp));
        }
        else
        {
            (void)Game_FillTaskGroupRecords_C06120(widen(finish), widen(n - after), gptr<const void>(temp));
            const uint32_t advanced = word(self.addr, 8) + ((n - after) << 4);
            put(self.addr, 8, advanced);
            (void)Game_CopyTaskGroupRecords_C06119(position, widen(finish), widen(advanced));
            put(self.addr, 8, word(self.addr, 8) + (after << 4));
            Game_AssignTaskGroupRecords_C06122(position, widen(finish), widen(temp));
        }
        destroyTemporary(temp);
        return;
    }
    // not enough room: a new buffer of size + max(size, n) records
    uint32_t start = word(self.addr, 4);
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(finish0 - start) >> 4);
    const uint32_t larger = widen(size) < count ? n : size;
    const uint32_t total = size + larger;
    uint32_t buffer = 0;
    uint32_t bytes = 0;
    if (total != 0u)
    {
        bytes = total << 4;
        buffer = C00022(gptr<void>(kData_Heap_Default), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(kData_Label_2b64cc_t90)),
                        gptr<const char>(kData_File_Repalloc_2d8610), 0x7Bu)
                     .addr;
        start = word(self.addr, 4);
    }
    const uint64_t firstEnd = Game_CopyTaskGroupRecords_C06119(widen(start), position, widen(buffer));
    const uint64_t secondEnd = Game_FillTaskGroupRecords_C06120(firstEnd, widen(n), value);
    const uint64_t lastEnd = Game_CopyTaskGroupRecords_C06119(position, widen(word(self.addr, 8)), secondEnd);
    const uint32_t oldStart = word(self.addr, 4);
    const uint32_t oldEnd = word(self.addr, 8);
    if (oldStart != oldEnd)
    {
        uint32_t element = oldStart;
        do
        {
            if (word(element, 8) != 0u)
            {
                const uint32_t header = word(element, 4);
                const uint32_t root = word(header, 4);
                if (root == 0u)
                {
                    put(header, 8, header);
                }
                else
                {
                    releaseChain(element, root);
                    put(word(element, 4), 8, word(element, 4));
                    put(element, 8, 0u);
                }
                put(word(element, 4), 4, 0u);
                put(word(element, 4), 0xC, word(element, 4));
            }
            const uint32_t header = word(element, 4);
            element += 0x10u;
            releaseHeader(header);
        } while (element != oldEnd);
    }
    const uint32_t releaseStart = word(self.addr, 4);
    if (releaseStart != 0u)
        releaseHeader(releaseStart);
    put(self.addr, 8, static_cast<uint32_t>(lastEnd));
    put(self.addr, 0xC, buffer + bytes);
    put(self.addr, 4, buffer);
}
GA2_END_DISC_NS
