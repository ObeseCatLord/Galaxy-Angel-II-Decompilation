// Art-free tests of Game_TTItemFillInsert_C06629 (vector<record>::insert(position, count, value) of RA:TTItem, a record of three
// CFixString<30> members). The model is std::vector::insert written against the arena with the record operations of
// the stock copy constructor and assignment (the head, the words, each string by its length + 1 bytes; the constructor also
// stores the vtable word of the string members); the heap effects of the growing path are those of one C00022 and one C00024,
// served by the same heap callees on the same seeded heap. The whole 32 MB arena is compared, except the dead stack
// below the test sp (the native's frame and the callees' frames live there).
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t67.h"
#include "w_t36_support.h"

#include <cstdint>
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
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kF[3] = {0x60, 0x90, 0xbc}, kWs[5] = {0x88, 0x8c, 0xb8, 0xe4, 0xe8}, kStride = 0xec;
        constexpr uint32_t kNumWs = 5;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kF[3] = {0x60, 0x90, 0xb8}, kWs[5] = {0x88, 0x8c, 0xe0, 0xe4, 0}, kStride = 0xe8;
        constexpr uint32_t kNumWs = 4;
#else
        constexpr uint32_t kBlocks = 5, kW50 = 0x50, kF[3] = {0x54, 0x84, 0xac}, kWs[5] = {0x7c, 0x80, 0xd4, 0xd8, 0}, kStride = 0xdc;
        constexpr uint32_t kNumWs = 4;
#endif
        constexpr uint32_t kSelf = 0x00900000u, kValue = 0x00920000u, kBlock = 0x00a00000u, kBlockSize = 0x10000u;
        constexpr uint32_t kHeapLow = kData_Heap_Default - 0xa0u;
        constexpr uint32_t kStack = 0x00f00000u, kDeadLow = kStack - 0x1000u, kModelTemp = kStack - 0x800u;
        constexpr size_t kArena = 0x2000000;

        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        uint64_t widen64(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        // a record of the vector: random bytes, string lengths 0..30 (the vtable words stay random: only the constructor writes them)
        void randomRecord(uint32_t at, Rng &rng)
        {
            for (uint32_t b = 0; b < kStride; ++b)
                *mem(at + b) = static_cast<uint8_t>(rng.next());
            for (uint32_t f : kF)
                W16(at + f + 0x20, static_cast<uint16_t>(rng.below(31)));
        }
        // the copy constructor (construct) or the assignment (!construct) of a record
        void modelRecord(uint32_t d, uint32_t s, bool construct)
        {
            std::memmove(mem(d), mem(s), 0x14u + 12u * kBlocks);
            std::memmove(mem(d + kW50), mem(s + kW50), 4);
            for (uint32_t f : kF)
            {
                const uint16_t len = R16(s + f + 0x20);
                std::memmove(mem(d + f), mem(s + f), len + 1u);
                W16(d + f + 0x20, len);
                if (construct)
                    put32(d + f + 0x24, kData_VtblFixString30);
            }
            for (uint32_t i = 0; i < kNumWs; ++i)
                std::memmove(mem(d + kWs[i]), mem(s + kWs[i]), 4);
        }
        void modelDestroy(uint32_t at)
        {
            for (uint32_t f : kF)
            {
                W16(at + f + 0x20, 0);
                *mem(at + f) = 0;
            }
        }
        uint32_t allocate(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(get32(kData_Label_TTItem)),
                          gptr<const char>(kData_File_Repalloc_2e6290), 0x7bu)
                .addr;
        }
        void freshWorld(uint32_t seed)
        {
            installArena();
            seedHeap(kData_Heap_Default, kBlock, kBlockSize);
            // the allocation tag word the program keeps: a pointer to a string
            put32(kData_Label_TTItem, 0x00940000u);
            std::memcpy(mem(0x00940000u), "RA:TTItem", 10);
            std::memcpy(mem(kData_File_Repalloc_2e6290), "common/repalloc.h", 18);
            Rng rng(seed);
            randomRecord(kValue, rng);
            // the heap callees (also the model's) run inside a native call
            auto &ctx = installContext();
            set(ctx, 29u, kStack);
        }
        // a vector of `size` random records in a block with room for `capacity`; the room behind the end holds junk
        void buildVector(uint32_t size, uint32_t capacity, Rng &rng)
        {
            const uint32_t buffer = capacity ? allocate(capacity * kStride) : 0u;
            for (uint32_t i = 0; i < capacity; ++i)
            {
                randomRecord(buffer + i * kStride, rng);
            }
            put32(kSelf + 4u, buffer);
            put32(kSelf + 8u, buffer + size * kStride);
            put32(kSelf + 0xcu, buffer + capacity * kStride);
        }

        // std::vector::insert(position, n, value) on the arena
        void modelInsert(uint32_t pos, uint64_t count, uint32_t value)
        {
            if (count == 0)
                return;
            const uint32_t n = static_cast<uint32_t>(count);
            const uint32_t begin = get32(kSelf + 4u), end = get32(kSelf + 8u), cap = get32(kSelf + 0xcu);
            const uint32_t size = (end - begin) / kStride;
            const int32_t roomRecords = static_cast<int32_t>(cap - end) / static_cast<int32_t>(kStride);
            const uint64_t room = static_cast<uint64_t>(static_cast<int64_t>(roomRecords));
            if (!(room < count))
            {
                const uint32_t x = kModelTemp;
                modelRecord(x, value, true);
                const uint32_t after = (end - pos) / kStride;
                const uint32_t nn = static_cast<uint32_t>(static_cast<int32_t>(n)); // the stored low word, compared as signed
                if (nn < after)
                {
                    for (uint32_t i = 0; i < nn; ++i)
                        modelRecord(end + i * kStride, end - nn * kStride + i * kStride, true);
                    put32(kSelf + 8u, end + nn * kStride);
                    for (uint32_t r = end - nn * kStride; r > pos;)
                    {
                        r -= kStride;
                        modelRecord(r + nn * kStride, r, false);
                    }
                    for (uint32_t i = 0; i < nn; ++i)
                        modelRecord(pos + i * kStride, x, false);
                }
                else
                {
                    for (uint32_t i = 0; i < nn - after; ++i)
                        modelRecord(end + i * kStride, x, true);
                    const uint32_t mid = end + (nn - after) * kStride;
                    for (uint32_t i = 0; i < after; ++i)
                        modelRecord(mid + i * kStride, pos + i * kStride, true);
                    put32(kSelf + 8u, mid + after * kStride);
                    for (uint32_t i = 0; i < after; ++i)
                        modelRecord(pos + i * kStride, x, false);
                }
                modelDestroy(x);
                return;
            }
            const uint64_t sizeRegister = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(size)));
            const uint32_t length = size + (sizeRegister < count ? n : size);
            const uint32_t block = length ? allocate(length * kStride) : 0u;
            uint32_t p = block;
            for (uint32_t r = begin; r != pos; r += kStride, p += kStride)
                modelRecord(p, r, true);
            for (uint32_t i = 0; i < n; ++i, p += kStride)
                modelRecord(p, value, true);
            for (uint32_t r = pos; r != end; r += kStride, p += kStride)
                modelRecord(p, r, true);
            for (uint32_t r = begin; r != end; r += kStride)
                modelDestroy(r);
            if (begin)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(begin), kData_File_Repalloc_2e6290, 0x86u);
            put32(kSelf + 4u, block);
            put32(kSelf + 8u, p);
            put32(kSelf + 0xcu, block + length * kStride);
        }

        std::vector<uint8_t> g_start, g_expected;
        void snapshot(std::vector<uint8_t> &into) { into.assign(mem(0), mem(0) + kArena); }
        void restoreFrom(const std::vector<uint8_t> &from) { std::memcpy(mem(0), from.data(), kArena); }
        bool sameOutsideStack(const std::vector<uint8_t> &expected)
        {
            return std::memcmp(mem(0), expected.data(), kDeadLow) == 0 &&
                   std::memcmp(mem(kStack), expected.data() + kStack, kArena - kStack) == 0;
        }

        // One call. `inside` are the callee-saved register lanes the native must leave alone.
        void runCase(uint32_t size, uint32_t capacity, uint32_t index, uint64_t count, int aliasIndex, uint32_t seed, const char *what)
        {
            freshWorld(seed);
            Rng rng(seed * 31u + 7u);
            buildVector(size, capacity, rng);
            const uint32_t buffer = get32(kSelf + 4u);
            const uint32_t position = buffer + index * kStride;
            const uint32_t value = aliasIndex >= 0 ? buffer + static_cast<uint32_t>(aliasIndex) * kStride : kValue;
            snapshot(g_start);
            modelInsert(position, count, value);
            snapshot(g_expected);
            restoreFrom(g_start);

            auto &ctx = installContext();
            set(ctx, 29u, kStack);
            for (unsigned r : {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 28u, 30u, 31u})
                set(ctx, r, 0x1111000000000000ull + r * 0x01010101u);
            ::ga2::g_env.ctx = &ctx;
            Game_TTItemFillInsert_C06629(gptr<void>(kSelf), gptr<void>(position), count, gptr<const void>(value));
            const bool same = sameOutsideStack(g_expected);
            if (!same)
                std::fprintf(stderr, "[t67] %s %s: size %u capacity %u index %u count %llx alias %d differs\n", GA2_DISC_NAME, what, size,
                             capacity, index, static_cast<unsigned long long>(count), aliasIndex);
            GA2T_CHECK(same);
            GA2T_CHECK(get(ctx, 29u) == kStack);
            for (unsigned r : {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 28u, 30u, 31u})
                GA2T_CHECK(get(ctx, r) == 0x1111000000000000ull + r * 0x01010101u);
            ::ga2::g_env.ctx = nullptr;
        }
    } // namespace

    int runWT67FillInsertTests()
    {
        std::fprintf(stderr, "[t67] runWT67FillInsertTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        auto &scopeContext = installContext();
        RuntimeScope scope(scopeContext);
        GA2T_CHECK(scope.ready);
        if (!scope.ready)
            return counters().failures - before;
        struct Case
        {
            uint32_t size, capacity, index;
            uint64_t count;
            int alias; // element index the value points at, or -1: the separate value record
        };
        const Case cases[] = {
            // count 0: nothing happens (also with an empty vector)
            {6, 12, 2, 0, -1}, {0, 0, 0, 0, -1}, {6, 6, 3, 0, -1},
            // in place, fewer than the records after the position (the tail is split: constructed behind the end, moved by assignment)
            {6, 12, 2, 2, -1}, {6, 12, 0, 1, -1}, {6, 12, 1, 4, -1}, {8, 16, 1, 3, -1}, {3, 5, 0, 2, -1}, {6, 7, 1, 1, -1},
            // in place, count equal to the records after the position
            {6, 12, 3, 3, -1}, {6, 12, 1, 5, -1}, {6, 12, 0, 6, -1}, {6, 12, 6, 0x0, -1},
            // in place, more than the records after the position (copies constructed at the end, the old tail constructed behind)
            {6, 12, 4, 5, -1}, {6, 12, 5, 6, -1}, {6, 12, 6, 3, -1}, {6, 12, 6, 6, -1}, {6, 12, 0, 5, -1}, {0, 4, 0, 4, -1}, {1, 9, 0, 8, -1},
            {6, 12, 3, 6, -1},
            // in place, the value is a record of the vector (copied to the temporary first)
            {6, 12, 0, 3, 1}, {6, 12, 2, 2, 2}, {6, 12, 3, 5, 3}, {6, 12, 1, 4, 4}, {6, 12, 4, 2, 5}, {6, 12, 6, 2, 0},
            // in place with a negative free room (capacity below end): the room compare is unsigned over the sign-extended room
            // (handled below)
            // growing: size above count (the block doubles), count above size, empty vector, count exactly the room plus one
            {6, 6, 0, 3, -1}, {6, 6, 3, 3, -1}, {6, 6, 6, 3, -1}, {6, 6, 2, 9, -1}, {6, 8, 2, 3, -1}, {6, 12, 4, 13, -1}, {0, 0, 0, 3, -1},
            {2, 2, 1, 1, -1}, {6, 7, 1, 2, -1}, {5, 6, 5, 2, -1}, {1, 1, 0, 1, -1}, {4, 4, 4, 5, -1},
            // growing with the value inside the old block
            {6, 6, 1, 2, 4}, {6, 6, 0, 3, 0}, {4, 4, 4, 1, 3},
            // a count with bits above 31 forces the growing path; the low word is the number of copies
            {6, 6, 3, 0x100000002ull, -1}, {6, 12, 3, 0x100000003ull, -1}, {6, 6, 3, 0x100000000ull, -1}, {0, 0, 0, 0x100000000ull, -1},
            {6, 12, 3, 0x300000000ull, -1}, {2, 4, 1, 0x500000002ull, -1}};
        uint32_t seed = 100;
        for (const Case &c : cases)
            runCase(c.size, c.capacity, c.index, c.count, c.alias, ++seed, "case");
        // capacity below end (an inconsistent vector): the negative room is a huge unsigned value, so a count above 31 bits still
        // takes the in-place path with the low word as the number of copies
        {
            freshWorld(900);
            Rng rng(901);
            buildVector(6, 12, rng);
            const uint32_t buffer = get32(kSelf + 4u);
            put32(kSelf + 0xcu, buffer + 5u * kStride); // capacity end one record below the end
            const uint32_t position = buffer + 2u * kStride;
            snapshot(g_start);
            modelInsert(position, 0x100000002ull, kValue);
            snapshot(g_expected);
            restoreFrom(g_start);
            auto &ctx = installContext();
            set(ctx, 29u, kStack);
            ::ga2::g_env.ctx = &ctx;
            Game_TTItemFillInsert_C06629(gptr<void>(kSelf), gptr<void>(position), 0x100000002ull, gptr<const void>(kValue));
            GA2T_CHECK(sameOutsideStack(g_expected));
            GA2T_CHECK(get32(kSelf + 8u) == buffer + 8u * kStride);
            ::ga2::g_env.ctx = nullptr;
        }
        // a few more random shapes
        {
            Rng pick(4242);
            for (unsigned i = 0; i < 24; ++i)
            {
                const uint32_t size = pick.below(9), spare = pick.below(7);
                const uint32_t index = pick.below(size + 1), n = 1 + pick.below(9);
                runCase(size, size + spare, index, n, size && (i & 3u) == 3u ? static_cast<int>(pick.below(size)) : -1, 5000 + i, "random");
            }
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT67FillInsertTests);
}
GA2_END_DISC_NS
