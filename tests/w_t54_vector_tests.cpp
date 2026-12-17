// Art-free tests of Common_VectorInsertAux8_C06064 (vector of 8 byte elements, insert(position, value) slow path). The expected
// content is that of std::vector::insert on an independent copy; the heap effects of the growing path are those of one C00022 (new
// block of 8 * max(1, 2 * size) bytes) followed by one C00024 (old block, when there was one), replayed on a snapshot of the heap.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t54.h"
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
        constexpr uint32_t self = 0x00900000u, valueSlot = 0x00920001u /* unaligned on purpose */, block = 0x00a00000u,
                           blockSize = 0x8000u, stack = 0x01fc0000u;
        constexpr uint32_t heapLow = kData_Heap_Default - 0xa0u; // the heap object and its debug words
        constexpr uint64_t newValue = 0x1122334455667788ull;

        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint64_t get64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void put64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }

        void freshHeap()
        {
            installArena();
            seedHeap(kData_Heap_Default, block, blockSize);
            put32(kData_Label_VecAux8, 0u); // the label word the allocator is given (diagnostics are off)
        }
        uint32_t allocate(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
        }
        void setTriple(uint32_t start, uint32_t finish, uint32_t capacity)
        {
            put32(self + 4u, start);
            put32(self + 8u, finish);
            put32(self + 0xcu, capacity);
        }
        std::vector<uint64_t> content()
        {
            std::vector<uint64_t> v;
            for (uint32_t p = get32(self + 4u); p != get32(self + 8u); p += 8u)
                v.push_back(get64(p));
            return v;
        }
        // A vector of `size` elements (0x1111000000000000 + i * 0x10001 + 1) in a block with room for `capacity` elements.
        uint32_t build(uint32_t size, uint32_t capacity)
        {
            const uint32_t buffer = capacity ? allocate(capacity * 8u) : 0u;
            for (uint32_t i = 0; i < size; ++i)
                put64(buffer + 8u * i, 0x1111000000000000ull + i * 0x10001ull + 1u);
            setTriple(buffer, buffer ? buffer + 8u * size : 0u, buffer ? buffer + 8u * capacity : 0u);
            return buffer;
        }
        std::vector<uint64_t> inserted(std::vector<uint64_t> v, uint32_t index, uint64_t value)
        {
            v.insert(v.begin() + index, value);
            return v;
        }
        void call(uint64_t position, uint32_t valueAddr)
        {
            auto &ctx = installContext();
            ctx = R5900Context{};
            set(ctx, 29u, stack);
            ::ga2::g_env.ctx = &ctx;
            Common_VectorInsertAux8_C06064(gptr<void>(self), position, gptr<const void>(valueAddr));
            GA2T_CHECK(get(ctx, 29u) == stack);
        }
    }

    int runWT54VectorTests()
    {
        std::fprintf(stderr, "[t54] runWT54VectorTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        auto &ctx = installContext();
        RuntimeScope scope(ctx);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;

        // In place: room for one more element; every position from the first to the end; nothing is allocated or released.
        struct InPlace
        {
            uint32_t size, capacity;
        };
        const InPlace inPlace[] = {{6, 12}, {1, 2}, {5, 6}, {0, 4}, {16, 17}};
        for (const InPlace &c : inPlace)
            for (uint32_t index = 0; index <= c.size; ++index)
                for (uint64_t upper : {0ull, 0x00000007'00000000ull}) // the upper half of the position register is not used
                {
                    freshHeap();
                    const uint32_t buffer = build(c.size, c.capacity);
                    const std::vector<uint64_t> old = content();
                    put64(valueSlot, newValue);
                    const uint32_t capacityEnd = get32(self + 0xcu);
                    const auto heapObject = snap(heapLow, 0x100);
                    call(upper | (buffer + 8u * index), valueSlot);
                    GA2T_CHECK(content() == inserted(old, index, newValue));
                    GA2T_CHECK(get32(self + 4u) == buffer && get32(self + 0xcu) == capacityEnd);
                    GA2T_CHECK(snap(heapLow, 0x100) == heapObject); // no allocation, no release
                }
        // the value lives inside the vector (saved before the elements move): the first, a middle and the last element
        for (uint32_t valueIndex : {0u, 3u, 5u})
            for (uint32_t index : {0u, 2u, 6u})
            {
                freshHeap();
                const uint32_t buffer = build(6, 12);
                const std::vector<uint64_t> old = content();
                call(buffer + 8u * index, buffer + 8u * valueIndex);
                GA2T_CHECK(content() == inserted(old, index, old[valueIndex]));
            }
        // a finish of zero (not a real vector, but the listing skips the construction): the value lands at the position
        {
            freshHeap();
            put64(0x1000u, 0x7777ull);
            setTriple(0u, 0u, 0x4000u);
            put64(valueSlot, newValue);
            call(0x1000u, valueSlot);
            GA2T_CHECK(get32(self + 8u) == 8u && get64(0x1000u) == newValue && get64(0u) == 0u);
        }

        // Growing: a full vector at every position, an empty one without a block, a block of one element.
        struct Grow
        {
            uint32_t size, capacity;
        };
        const Grow grow[] = {{6, 6}, {1, 1}, {2, 2}, {9, 9}, {0, 0}};
        for (const Grow &c : grow)
            for (uint32_t index = 0; index <= c.size; ++index)
            {
                freshHeap();
                const uint32_t buffer = build(c.size, c.capacity);
                const std::vector<uint64_t> beforeContent = content();
                put64(valueSlot, newValue);
                const auto heapBefore = snap(block, blockSize), heapObjectBefore = snap(heapLow, 0x100);
                call(buffer + 8u * index, valueSlot);
                const uint32_t newStart = get32(self + 4u);
                const uint32_t newWords = c.size ? 2u * c.size : 1u;
                GA2T_CHECK(content() == inserted(beforeContent, index, newValue));
                GA2T_CHECK(get32(self + 0xcu) == newStart + 8u * newWords);
                GA2T_CHECK(newStart >= block && newStart < block + blockSize);
                // heap: one allocation of newWords * 8 bytes, then the release of the old block (when there was one)
                const auto heapAfter = snap(block, blockSize), heapObjectAfter = snap(heapLow, 0x100);
                std::memcpy(mem(block), heapBefore.data(), heapBefore.size());
                std::memcpy(mem(heapLow), heapObjectBefore.data(), heapObjectBefore.size());
                const uint32_t again = allocate(8u * newWords);
                GA2T_CHECK(again == newStart);
                if (buffer)
                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(buffer), kData_File_Repalloc_2d7478, 0x86u);
                // the replay wrote no vector words: put the new block's words back, then the whole block must be the same
                std::memcpy(mem(newStart), heapAfter.data() + (newStart - block), (c.size + 1u) * 8u);
                GA2T_CHECK(snap(heapLow, 0x100) == heapObjectAfter);
                GA2T_CHECK(snap(block, blockSize) == heapAfter);
            }
        // the value lives in the old block and the vector grows: the value is copied before the old block is released
        {
            freshHeap();
            const uint32_t buffer = build(4, 4);
            const std::vector<uint64_t> old = content();
            call(buffer + 8u, buffer + 24u);
            GA2T_CHECK(content() == inserted(old, 1, old[3]));
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT54VectorTests);
}
GA2_END_DISC_NS
