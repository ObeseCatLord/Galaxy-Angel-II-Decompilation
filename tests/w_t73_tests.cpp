// Art-free tests of the wave t73 natives (compiled once per disc): the record key comparison (C00985), the exception table
// lookup (C05531), the list removal (C06160), the slot hand-over (C04218) and the prime table constructors (C04463..C04468).
// Expected values come from the instruction listings, with models written in a different shape from the natives.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t39.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t73.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <tuple>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t57env;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        uint64_t widen64(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float floatOf(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        struct Xs
        {
            uint64_t s = 0x9e3779b97f4a7c15ull;
            uint32_t next()
            {
                s ^= s << 13;
                s ^= s >> 7;
                s ^= s << 17;
                return static_cast<uint32_t>(s >> 11);
            }
        };
    }

    // ---------------------------------------------------------------------------------------------------- C00985
    int runW73Compare()
    {
        installArena();
        const int before = counters().failures;
        constexpr uint32_t kA = 0x00c00000u, kB = 0x00c00100u;
        const int32_t values[] = {INT32_MIN, -70000, -5, -1, 0, 1, 7, 70000, INT32_MAX};
        for (int32_t a4 : values)
            for (int32_t b4 : values)
                for (int32_t a8 : values)
                    for (int32_t b8 : values)
                    {
                        std::memset(mem(kA), 0x5a, 0x20);
                        std::memset(mem(kB), 0x6b, 0x20);
                        W32(kA + 4, static_cast<uint32_t>(a4));
                        W32(kA + 8, static_cast<uint32_t>(a8));
                        W32(kB + 4, static_cast<uint32_t>(b4));
                        W32(kB + 8, static_cast<uint32_t>(b8));
                        const auto ka = std::make_tuple(static_cast<int64_t>(a4), static_cast<int64_t>(a8));
                        const auto kb = std::make_tuple(static_cast<int64_t>(b4), static_cast<int64_t>(b8));
                        const int32_t expected = ka < kb ? -1 : (kb < ka ? 1 : 0);
                        const auto beforeA = snap(kA, 0x20), beforeB = snap(kB, 0x20);
                        GA2T_CHECK(Common_CompareRecordWords_C00985(gptr<void>(kA), gptr<void>(kB)) == expected);
                        GA2T_CHECK(snap(kA, 0x20) == beforeA && snap(kB, 0x20) == beforeB);
                    }
        // a record compared with itself
        W32(kA + 4, 9u);
        W32(kA + 8, 0x80000000u);
        GA2T_CHECK(Common_CompareRecordWords_C00985(gptr<void>(kA), gptr<void>(kA)) == 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73Compare);

    // ---------------------------------------------------------------------------------------------------- C05531
    namespace
    {
        struct Entry
        {
            uint32_t start, end, handler;
        };
        constexpr uint32_t kTable = 0x00c10000u;

        void putTable(const std::vector<Entry> &entries)
        {
            std::memset(mem(kTable), 0x3c, 0x400);
            for (size_t i = 0; i < entries.size(); ++i)
            {
                W32(kTable + 12 * i, entries[i].start);
                W32(kTable + 12 * i + 4, entries[i].end);
                W32(kTable + 12 * i + 8, entries[i].handler);
            }
            W32(kTable + 12 * entries.size(), 0xffffffffu);
        }
        // the innermost containing entry, scanning in order and stopping at the first entry that starts above pc once one has
        // been found
        uint32_t modelFind(uint64_t pc, const std::vector<Entry> &entries)
        {
            int best = -1;
            for (size_t i = 0; i < entries.size(); ++i)
            {
                const uint64_t start = widen64(entries[i].start), end = widen64(entries[i].end);
                if (start <= pc && pc < end)
                {
                    if (best < 0)
                        best = static_cast<int>(i);
                    else
                    {
                        const uint64_t bestStart = widen64(entries[best].start), bestEnd = widen64(entries[best].end);
                        if (!(bestEnd < end) && !(start < bestStart))
                            best = static_cast<int>(i);
                    }
                }
                else if (best >= 0 && pc < start)
                    break;
            }
            return best < 0 ? 0u : entries[best].handler;
        }
    }

    int runW73ExceptionTable()
    {
        installArena();
        const int before = counters().failures;
        // hand cases
        {
            const std::vector<Entry> entries = {{0x1000, 0x2000, 0xa1}, {0x1100, 0x1200, 0xa2}, {0x1100, 0x1180, 0xa3}, {0x1500, 0x1600, 0xa4}, {0x3000, 0x3100, 0xa5}};
            putTable(entries);
            const auto image = snap(kTable, 0x400);
            const struct { uint64_t pc; uint32_t expected; } cases[] = {
                {0x0fff, 0}, {0x1000, 0xa1}, {0x10ff, 0xa1}, {0x1100, 0xa3}, {0x117f, 0xa3}, {0x1180, 0xa2}, {0x11ff, 0xa2}, {0x1200, 0xa1},
                {0x1500, 0xa4}, {0x15ff, 0xa4}, {0x1600, 0xa1}, {0x1fff, 0xa1}, {0x2000, 0}, {0x3000, 0xa5}, {0x30ff, 0xa5}, {0x3100, 0},
                {0x100000000ull + 0x1100, 0}, {0xffffffff00001100ull, 0}};
            for (const auto &c : cases)
            {
                GA2T_CHECK(Libgcc_old_find_exception_handler(c.pc, kTable) == c.expected);
                GA2T_CHECK(modelFind(c.pc, entries) == c.expected);
            }
            GA2T_CHECK(snap(kTable, 0x400) == image);
            // a null table and an empty table
            GA2T_CHECK(Libgcc_old_find_exception_handler(0x1100, 0) == 0u);
            putTable({});
            GA2T_CHECK(Libgcc_old_find_exception_handler(0x1100, kTable) == 0u);
            // the table pointer is tested as a whole register; the entries are read at its low word
            putTable(entries);
            GA2T_CHECK(Libgcc_old_find_exception_handler(0x1100, kTable | (1ull << 32)) == 0xa3u);
        }
        // entries above 0x80000000 (sign extended words) with a sign extended pc, an unsorted table, and a scan that stops early
        {
            const std::vector<Entry> entries = {{0x80000000u, 0x80001000u, 0xb1}, {0x80000100u, 0x80000200u, 0xb2}, {0x7ffff000u, 0x80000800u, 0xb3},
                                                {0x00400000u, 0x00500000u, 0xb4}, {0x00450000u, 0x00460000u, 0xb5}};
            putTable(entries);
            const uint64_t pcs[] = {0xffffffff80000000ull, 0xffffffff80000100ull, 0xffffffff800001ffull, 0xffffffff80000200ull, 0xffffffff80000fffull,
                                    0xffffffff80001000ull, 0x0000000080000100ull, 0x7ffff800ull, 0x7ffffff0ull, 0x450000ull, 0x45ffffull, 0x460000ull, 0x4fffffull, 0x500000ull};
            for (uint64_t pc : pcs)
                GA2T_CHECK(Libgcc_old_find_exception_handler(pc, kTable) == modelFind(pc, entries));
        }
        // random tables
        Xs rng;
        for (int round = 0; round < 400; ++round)
        {
            std::vector<Entry> entries;
            const uint32_t n = rng.next() % 9u;
            const bool high = (rng.next() & 3u) == 0u;
            uint32_t at = high ? 0x7fffff00u : 0x1000u;
            for (uint32_t i = 0; i < n; ++i)
            {
                at += rng.next() % 0x40u;
                const uint32_t length = 1u + rng.next() % 0x180u;
                entries.push_back({at, at + length, 0xc000u + i});
                if ((rng.next() & 3u) == 0u)
                    at -= rng.next() % 0x20u; // overlap / nesting; the table stays roughly sorted
            }
            putTable(entries);
            for (int k = 0; k < 40; ++k)
            {
                uint32_t word = (high ? 0x7fffff00u : 0x1000u) + rng.next() % 0x500u;
                uint64_t pc = widen64(word);
                if ((rng.next() & 7u) == 0u)
                    pc ^= 0x100000000ull; // a register with an upper half other than the sign
                GA2T_CHECK(Libgcc_old_find_exception_handler(pc, kTable) == modelFind(pc, entries));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73ExceptionTable);

    // ---------------------------------------------------------------------------------------------------- C06160
    int runW73ListRemove()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t kList = 0x00c20000u, kSentinel = 0x00c20100u, kKey = 0x00c20200u;
        constexpr uint32_t kCount = 6;
        // values: matching nodes carry 7 (also with the upper half of a register meaning nothing: the words are compared)
        for (uint32_t mask = 0; mask < (1u << kCount); ++mask)
        {
            uint32_t nodes[kCount];
            auto build = [&]() {
                env.reseed();
                std::memset(mem(kList), 0x44, 0x300);
                for (uint32_t i = 0; i < kCount; ++i)
                    nodes[i] = allocate57(0x20u + 0x10u * i).addr;
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    W32(nodes[i] + 0, i + 1 < kCount ? nodes[i + 1] : kSentinel);
                    W32(nodes[i] + 4, i > 0 ? nodes[i - 1] : kSentinel);
                    W32(nodes[i] + 8, (mask >> i & 1u) ? 7u : 0x100u + i);
                }
                W32(kSentinel + 0, nodes[0]);
                W32(kSentinel + 4, nodes[kCount - 1]);
                W32(kList + 4, kSentinel);
                W32(kKey, 7u);
            };
            build();
            Common_ListRemoveEqualWord_C06160(gptr<void>(kList), gptr<const uint32_t>(kKey));
            const auto gotHeap = heapImage57();
            const auto gotList = snap(kList, 0x300);
            // the survivors in order, linked both ways through the sentinel
            std::vector<uint32_t> survivors;
            for (uint32_t i = 0; i < kCount; ++i)
                if (!(mask >> i & 1u))
                    survivors.push_back(nodes[i]);
            uint32_t cursor = kSentinel;
            bool linked = true;
            for (uint32_t s : survivors)
            {
                linked = linked && R32(cursor + 0) == s && R32(s + 4) == cursor;
                cursor = s;
            }
            linked = linked && R32(cursor + 0) == kSentinel && R32(kSentinel + 4) == cursor;
            GA2T_CHECK(linked);
            GA2T_CHECK(R32(kList + 4) == kSentinel && R32(kKey) == 7u);
            // the oracle: the unlink writes and the releases made by hand, in list order, on an identical build
            build();
            for (uint32_t i = 0; i < kCount; ++i)
                if (mask >> i & 1u)
                {
                    const uint32_t previous = R32(nodes[i] + 4), following = R32(nodes[i] + 0);
                    W32(previous + 0, following);
                    W32(following + 4, previous);
                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(nodes[i]), kData_File_Repalloc_2d9ed0, 0x86u);
                }
            GA2T_CHECK(heapImage57() == gotHeap);
            GA2T_CHECK(snap(kList, 0x300) == gotList);
        }
        // an empty list (the sentinel points at itself) releases nothing
        {
            env.reseed();
            W32(kSentinel + 0, kSentinel);
            W32(kSentinel + 4, kSentinel);
            W32(kList + 4, kSentinel);
            W32(kKey, 7u);
            const auto image = heapImage57();
            Common_ListRemoveEqualWord_C06160(gptr<void>(kList), gptr<const uint32_t>(kKey));
            GA2T_CHECK(heapImage57() == image && R32(kSentinel) == kSentinel && R32(kSentinel + 4) == kSentinel);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73ListRemove);

    // ---------------------------------------------------------------------------------------------------- C04218
    namespace
    {
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kNodes = 0x00c02000u; // free pool entries, 0x100 apart
        constexpr uint32_t kReleased = 0x00c03000u;
        constexpr uint32_t kPool = kData_Obj_NodePool_C00038;
        uint32_t entry(uint32_t i) { return kNodes + 0x100u * i; }
        // The owner tag the release routine passes to the pool (the address 0x20 before C00195 on that disc) and the layout of
        // the object on that disc (first slot at +0x74; second slot, record size, and the three words behind it).
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag = 0x10b888u;
        constexpr uint32_t kSecond = 0x88u, kSize = 0x14u, kClear = 0x9Cu, kTwice = 0xA0u, kValue = 0xA4u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag = 0x10b908u;
        constexpr uint32_t kSecond = 0x88u, kSize = 0x14u, kClear = 0x9Cu, kTwice = 0xA0u, kValue = 0xA4u;
#else
        constexpr uint32_t kTag = 0x10b8f0u;
        constexpr uint32_t kSecond = 0x90u, kSize = 0x1Cu, kClear = 0xACu, kTwice = 0xB0u, kValue = 0xB4u;
#endif
        void beginPool()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00f00000));
            for (uint32_t i = 0; i < 4; ++i)
                W32(entry(i) + 0x10, i < 3 ? entry(i + 1) : 0u);
            W32(kPool + 8, entry(0));
            W32(kPool + 0xC, 0x5555u);
            W32(kPool + 0x10, 1u);
            W32(kPool + 0x14, 1u);
        }
        bool poolPushedOnce()
        {
            return R32(kPool + 8) == entry(1) && R32(kPool + 0x10) == 2u && R32(kPool + 0x14) == 2u && R32(kPool + 0xC) == entry(0) &&
                   R32(entry(0)) == 0u && R32(entry(0) + 4) == kTag && R32(entry(0) + 8) == kReleased && R32(entry(0) + 0xC) == 2u &&
                   R32(entry(0) + 0x10) == 0x5555u;
        }
        bool poolUntouched(const std::vector<uint8_t> &before) { return snap(kPool, 0x20) == std::vector<uint8_t>(before.begin(), before.begin() + 0x20); }
    }

    int runW73ShiftSlot()
    {
        const int before = counters().failures;
        const uint32_t seconds[] = {0x3fc00000u, 0xc0500000u, 0x3dcccccdu, 0x00000000u, 0x80000000u, 0x2edbe6ffu, 0x40490fdbu, 0x4b189680u};
        for (uint32_t bits : seconds)
        {
            const float dt = floatOf(bits);
            const uint32_t twiceBits = bitsOf(dt + dt);
            for (int mode = 0; mode < 3; ++mode)
            {
                beginPool();
                std::memset(mem(kSelf), 0x11, 0x200);
                std::memset(mem(kReleased), 0x22, 0x40);
                // the record at +0x74: first word is a node (or zero in mode 0), the rest a pattern
                std::vector<uint8_t> record(kSize);
                for (uint32_t i = 0; i < kSize; ++i)
                    record[i] = static_cast<uint8_t>(0xa0 + i);
                const uint32_t first = mode == 0 ? 0u : 0x00c10000u;
                std::memcpy(&record[0], &first, 4);
                std::memcpy(mem(kSelf + 0x74), record.data(), kSize);
                // the second record: node word zero (mode 1) or a node to release (mode 2)
                const uint32_t secondNode = mode == 2 ? kReleased : 0u;
                W32(kSelf + kSecond, secondNode);
                const auto selfBefore = snap(kSelf, 0x200);
                const auto poolBefore = snap(kPool, 0x20);
                const auto nodesBefore = snap(kNodes, 0x400);
                const uint32_t value = 0x80000001u + (bits & 0xffu);
                Game_ShiftSlotAndRestart_C04218(dt, gptr<void>(kSelf), value);
                if (mode == 0)
                {
                    GA2T_CHECK(snap(kSelf, 0x200) == selfBefore && poolUntouched(poolBefore) && snap(kNodes, 0x400) == nodesBefore);
                    continue;
                }
                auto expected = selfBefore;
                std::memcpy(&expected[kSecond], record.data(), kSize);
                std::memcpy(&expected[kValue], &value, 4);
                std::memset(&expected[0x74], 0, 4);
                std::memset(&expected[kClear], 0, 4);
                std::memcpy(&expected[kTwice], &twiceBits, 4);
                GA2T_CHECK(snap(kSelf, 0x200) == expected);
                if (mode == 1)
                    GA2T_CHECK(poolUntouched(poolBefore) && snap(kNodes, 0x400) == nodesBefore);
                else
                    GA2T_CHECK(poolPushedOnce());
            }
        }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73ShiftSlot);

    // ------------------------------------------------------------------------------------------ C04463 .. C04468
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kPrimes = 0x2f0000u - 0x4d38u, kFile = 0x300000u + 0x6a88u;
        constexpr uint32_t kV65 = 0x2f0000u - 0x4d48u, kV67 = 0x2f0000u - 0x4d40u, kV68 = 0x2f0000u - 0x4d40u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kPrimes = 0x300000u - 0x6c38u, kFile = 0x310000u + 0x52f8u;
        constexpr uint32_t kV65 = 0x300000u - 0x6c48u, kV67 = 0x300000u - 0x6c40u, kV68 = 0x300000u - 0x6c40u;
#else
        constexpr uint32_t kPrimes = 0x2f0000u - 0x3c78u, kFile = 0x300000u + 0x7f18u;
        constexpr uint32_t kV65 = 0x2f0000u - 0x3c80u, kV67 = 0x2f0000u - 0x3c88u, kV68 = 0x2f0000u - 0x3c80u;
#endif
        static_assert(kData_Obj_C04466_primes == kPrimes && kData_Str_C04466_file == kFile);
        static_assert(kData_Vtbl_C04465 == kV65 && kData_Vtbl_C04467 == kV67 && kData_Vtbl_C04468 == kV68);

        uint32_t entryOf(int which)
        {
            const uint32_t entries[5] = {kAddr_Common_NewPrimeTable_C04463, kAddr_Common_NewPrimeTable_C04464, kAddr_Common_NewPrimeTable_C04465,
                                         kAddr_Common_NewPrimeTable_C04467, kAddr_Common_NewPrimeTable_C04468};
            return entries[which];
        }
    }

    int runW73PrimeTables()
    {
        const int before = counters().failures;
        Env57 env;
        // entry k is k + 3 in the low word; entries 5 and 9 carry garbage in the upper word (DSLL32/DSRA32 drops it)
        auto fillPrimes = [&]() {
            for (uint32_t k = 0; k < 29u; ++k)
            {
                W32(kPrimes + k * 8u, k + 3u);
                W32(kPrimes + k * 8u + 4u, (k == 5u || k == 9u) ? 0x12345678u : 0u);
            }
        };
        // which: 0 = C04463 (vtable argument, request 0), 1 = C04464 (vtable, request), 2 = C04465, 3 = C04467 (fixed word, request 0),
        // 4 = C04468 (fixed word, request argument)
        const uint32_t fixedWord[5] = {0, 0, kV65, kV67, kV68};
        const bool takesRequest[5] = {false, true, false, false, true};
        // request -> expected prime index: the first k with request < 8 << k (29 tests); -1 when none
        const int64_t requests[] = {-5, -1, 0, 7, 8, 15, 16, 31, 32, 127, 128, 1000, int64_t{1} << 29, -(int64_t{1} << 32) + 0x7fffffff, -(int64_t{1} << 32) - 3};
        for (int which = 0; which < 5; ++which)
            for (int guest = 0; guest < 2; ++guest)
                for (const int64_t request : requests)
                {
                    if (!takesRequest[which] && request != requests[0])
                        continue; // the request does not matter for the fixed-size instances: one run each
                    env.reseed();
                    fillPrimes();
                    // dirty the heap's free area so that the zero fill shows
                    std::memset(mem(kBlock57 + 0x20u), 0xaa, 0x600);
                    const int64_t effective = takesRequest[which] ? request : 0;
                    // the limit of test k is 8 << k as a sign extended 32 bit word (negative at k = 28)
                    int64_t found = -1;
                    for (uint32_t k = 0; k < 29u && found < 0; ++k)
                        if (effective < static_cast<int64_t>(static_cast<int32_t>(8u << k)))
                            found = k;
                    GA2T_CHECK(found >= 0);
                    const uint32_t buckets = static_cast<uint32_t>(found) + 3u;
                    const uint32_t vtableArg = 0xfedc0000u + static_cast<uint32_t>(which);
                    const uint32_t vtable = which < 2 ? vtableArg : fixedWord[which];
                    if (guest)
                        env.ctx.pc = entryOf(which);
                    gptr<void> table(0);
                    switch (which)
                    {
                    case 0: table = Common_NewPrimeTable_C04463(vtableArg); break;
                    case 1: table = Common_NewPrimeTable_C04464(vtableArg, request); break;
                    case 2: table = Common_NewPrimeTable_C04465(); break;
                    case 3: table = Common_NewPrimeTable_C04467(); break;
                    default: table = Common_NewPrimeTable_C04468(request); break;
                    }
                    GA2T_CHECK(table.addr != 0u);
                    GA2T_CHECK(R32(table.addr) == vtable && R32(table.addr + 4u) == buckets && R32(table.addr + 8u) == 0u);
                    const uint32_t block = R32(table.addr + 0xcu);
                    GA2T_CHECK(block != 0u && block != table.addr);
                    bool clear = true;
                    for (uint32_t o = 0; o < buckets * 4u; ++o)
                        clear = clear && *mem(block + o) == 0u;
                    GA2T_CHECK(clear);
                    if (guest)
                    {
                        GA2T_CHECK(env.ctx.pc == 0x12345678u);
                        GA2T_CHECK(t36test::get(env.ctx, 29) == kStack57 && t36test::get(env.ctx, 2) == t36test::sx(table.addr));
                        env.ctx.pc = 0u;
                    }
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73PrimeTables);
#endif
} // namespace tests
GA2_END_DISC_NS
