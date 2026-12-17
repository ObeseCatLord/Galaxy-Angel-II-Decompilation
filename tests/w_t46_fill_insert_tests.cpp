// Art-free tests of Game_FlyerVecFillInsert_C06448 (vector<word>::insert(position, count, value) of RA:FlyerVec). The expected
// vector content is that of std::vector::insert on an independent copy; the heap effects of the growing path are those of one
// C00022 (new block of 4 * (size + max(size, count)) bytes) followed by one C00024 (old block), replayed on a snapshot of the heap.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t46.h"
#include "w_t36_support.h"

#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t self = 0x00900000u, valueSlot = 0x00920000u, block = 0x00a00000u, blockSize = 0x8000u, stack = 0x01fc0000u;
        constexpr uint32_t heapLow = kData_Heap_Default - 0xa0u; // the heap object and its debug words

        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        void freshHeap()
        {
            installArena();
            seedHeap(kData_Heap_Default, block, blockSize);
        }
        uint32_t allocate(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
        }
        // The vector triple: begin, end, capacity end.
        void setTriple(uint32_t begin, uint32_t end, uint32_t capacity)
        {
            put32(self + 4u, begin);
            put32(self + 8u, end);
            put32(self + 0xcu, capacity);
        }
        std::vector<uint32_t> content()
        {
            std::vector<uint32_t> v;
            for (uint32_t p = get32(self + 4u); p != get32(self + 8u); p += 4u)
                v.push_back(get32(p));
            return v;
        }
        // Builds a vector of `size` words (0x1000 + i) in a block with room for `capacity` words.
        uint32_t build(uint32_t size, uint32_t capacity)
        {
            const uint32_t buffer = capacity ? allocate(capacity * 4u) : 0u;
            for (uint32_t i = 0; i < size; ++i)
                put32(buffer + 4u * i, 0x1000u + i);
            setTriple(buffer, buffer + 4u * size, buffer + 4u * capacity);
            return buffer;
        }
        std::vector<uint32_t> inserted(std::vector<uint32_t> v, uint32_t index, uint32_t count, uint32_t word)
        {
            v.insert(v.begin() + index, count, word);
            return v;
        }
        void call(uint32_t position, uint64_t count, uint32_t valueAddr)
        {
            auto &ctx = installContext();
            ctx = R5900Context{};
            set(ctx, 29u, stack);
            ::ga2::g_env.ctx = &ctx;
            Game_FlyerVecFillInsert_C06448(gptr<void>(self), gptr<void>(position), count, gptr<const uint32_t>(valueAddr));
            GA2T_CHECK(get(ctx, 29u) == stack);
        }
    }

    int runWT46FillInsertTests()
    {
        std::fprintf(stderr, "[t46] runWT46FillInsertTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;

        // Count zero changes nothing (a zero test of the whole register; no heap or vector access).
        {
            freshHeap();
            const uint32_t buffer = build(6, 12);
            put32(valueSlot, 0xaabbccddu);
            const auto triple = snap(self, 0x10), data = snap(buffer, 48), heap = snap(heapLow, 0x100);
            call(buffer + 8u, 0u, valueSlot);
            GA2T_CHECK(snap(self, 0x10) == triple && snap(buffer, 48) == data && snap(heapLow, 0x100) == heap);
        }

        // In place: room for count words. (size, capacity, index, count)
        struct InPlace
        {
            uint32_t size, capacity, index, count;
        };
        const InPlace inPlace[] = {
            {6, 12, 2, 2}, // fewer than the words after the position: the tail is split
            {6, 12, 0, 1}, {6, 12, 3, 3}, // equal to the words after the position
            {6, 12, 4, 5}, {6, 12, 5, 6}, // more than the words after the position: copies appended
            {6, 12, 6, 3}, {6, 12, 6, 6}, // at the end
            {6, 12, 0, 6}, {6, 12, 0, 5}, // fills the whole room
            {6, 7, 1, 1}, {0, 4, 0, 4},
            {1, 9, 0, 8}, {8, 16, 1, 3},
        };
        for (const InPlace &c : inPlace)
        {
            freshHeap();
            const uint32_t buffer = build(c.size, c.capacity);
            const std::vector<uint32_t> old = content();
            put32(valueSlot, 0xaabbccddu);
            const uint32_t capacityEnd = get32(self + 0xcu);
            const auto heapObject = snap(heapLow, 0x100);
            call(buffer + 4u * c.index, c.count, valueSlot);
            GA2T_CHECK(content() == inserted(old, c.index, c.count, 0xaabbccddu));
            GA2T_CHECK(get32(self + 4u) == buffer && get32(self + 0xcu) == capacityEnd);
            GA2T_CHECK(snap(heapLow, 0x100) == heapObject); // no allocation, no release
        }
        // the value lives inside the vector: the word is saved before anything moves (position 0, value = element 1)
        {
            freshHeap();
            const uint32_t buffer = build(6, 12);
            const std::vector<uint32_t> before = content();
            call(buffer, 3u, buffer + 4u);
            GA2T_CHECK(content() == inserted(before, 0, 3, before[1]));
        }

        // Growing: a full vector, an empty one, and counts with bits above 31 (the low word is the number of copies).
        struct Grow
        {
            uint32_t size, capacity, index;
            uint64_t count;
            uint32_t copies, newWords; // words inserted, words in the new block
        };
        const Grow grow[] = {
            {6, 6, 0, 3, 3, 12},  {6, 6, 3, 3, 3, 12}, {6, 6, 6, 3, 3, 12}, // size above count: the block doubles
            {6, 6, 2, 9, 9, 15},  {6, 8, 2, 3, 3, 12}, // count above the free room
            {6, 12, 4, 13, 13, 19}, {0, 0, 0, 3, 3, 3}, {2, 2, 1, 1, 1, 4},
            {6, 6, 3, 0x100000002ull, 2, 8},  // the upper bit forces the growing path; two copies of the word
            {6, 12, 3, 0x100000003ull, 3, 9},
            {6, 6, 3, 0x100000000ull, 0, 6},  // upper bit only: the length is the size, no copy
            {0, 0, 0, 0x100000000ull, 0, 0},  // empty vector: no block at all, the vector stays empty
        };
        for (const Grow &c : grow)
        {
            freshHeap();
            const uint32_t buffer = build(c.size, c.capacity);
            const std::vector<uint32_t> beforeContent = content();
            put32(valueSlot, 0xaabbccddu);
            const auto heapBefore = snap(block, blockSize), heapObjectBefore = snap(heapLow, 0x100);
            call(buffer + 4u * c.index, c.count, valueSlot);
            const uint32_t newBegin = get32(self + 4u);
            GA2T_CHECK(content() == inserted(beforeContent, c.index, c.copies, 0xaabbccddu));
            if (c.newWords == 0)
            {
                GA2T_CHECK(newBegin == 0u && get32(self + 8u) == 0u && get32(self + 0xcu) == 0u);
            }
            else
            {
                GA2T_CHECK(get32(self + 0xcu) == newBegin + 4u * c.newWords);
                GA2T_CHECK(newBegin >= block && newBegin < block + blockSize);
            }
            // heap: one allocation of newWords * 4 bytes, then the release of the old block (when there was one)
            const auto heapAfter = snap(block, blockSize), heapObjectAfter = snap(heapLow, 0x100);
            std::memcpy(mem(block), heapBefore.data(), heapBefore.size());
            std::memcpy(mem(heapLow), heapObjectBefore.data(), heapObjectBefore.size());
            if (c.newWords)
            {
                const uint32_t again = allocate(4u * c.newWords);
                GA2T_CHECK(again == newBegin);
            }
            if (buffer)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(buffer), kData_File_Repalloc_2e0e78, 0x86u);
            // the replay wrote no vector words: put the new block's words back, then the whole block must be the same
            if (c.newWords)
                std::memcpy(mem(newBegin), heapAfter.data() + (newBegin - block), 4u * c.newWords);
            GA2T_CHECK(snap(heapLow, 0x100) == heapObjectAfter);
            GA2T_CHECK(snap(block, blockSize) == heapAfter);
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT46FillInsertTests);
}
GA2_END_DISC_NS
