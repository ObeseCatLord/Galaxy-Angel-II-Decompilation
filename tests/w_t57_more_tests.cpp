// Art-free synthetic tests for wave t57 (second part): node builders, the named integer range setter, the draw object
// constructor, the two state block routines and the Asn reallocation. Expected values are worked out from the listings;
// callees the listings call run directly where their effects are the oracle.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t14.h"
#include "ga2/data_addr_wave_t17.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t57.h"
#include "ga2/data_addr_wave_t9.h"
#include "w_t57_env.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        // C00420: the name pointer word (a3) and the file string (t0) of the listing's C00022 call, per disc (the lui / addiu
        // pairs; the same objects as in wave t49, whose header the t9 header of this file cannot be included with)
        constexpr uint32_t kNameWord420[]{0x2B0000u + 0x6668u, 0x2D0000u + 0x2B68u, 0x2C0000u - 0x7E98u, 0x2E0000u + 0xBE8u, 0x2D0000u + 0x3BE8u};
        constexpr uint32_t kFile420[]{0x2E0000u - 0x6130u, 0x2F0000u + 0x66E0u, 0x2E0000u - 0x45B0u, 0x300000u + 0x4960u, 0x2F0000u + 0x77E0u};
    }

    // The lui / addiu arithmetic of the listings against the generated addresses (zettai, mugen-1, mugen-2, eigou-1, eigou-2).
    int runWT57MoreAddresses()
    {
        const int before = counters().failures;
        // C00962
        constexpr uint32_t arg[]{0x7F0000u - 0x56BCu, 0x510000u - 0x7B7Cu, 0x7F0000u - 0x3A3Cu, 0x510000u + 0x6D04u, 0x510000u - 0x66FCu};
        constexpr uint32_t buf[]{0x2C0000u - 0x3548u, 0x2E0000u - 0x7048u, 0x2C0000u - 0x1A48u, 0x2E0000u + 0x7038u, 0x2E0000u - 0x5FC8u};
        constexpr uint32_t state[]{0x2C0000u - 0x3540u, 0x2E0000u - 0x7040u, 0x2C0000u - 0x1A40u, 0x2E0000u + 0x7040u, 0x2E0000u - 0x5FC0u};
        constexpr uint32_t base[]{0x2C0000u - 0x3360u, 0x2E0000u - 0x6E60u, 0x2C0000u - 0x1860u, 0x2E0000u + 0x7220u, 0x2E0000u - 0x5DB8u};
        GA2T_CHECK(kData_Word_7ea944 == arg[GA2_DISC] && kData_Word_2bcab8 == buf[GA2_DISC]);
        GA2T_CHECK(kData_Word_2bcac0 == state[GA2_DISC]);
        GA2T_CHECK(kData_Word_2bce78 == base[GA2_DISC] + 0x1D8u && kData_Word_2bce74 == base[GA2_DISC] + 0x1D4u);
        // C00969
        constexpr uint32_t table[]{0x2C0000u - 0x3160u, 0x2E0000u - 0x6C60u, 0x2C0000u - 0x1660u, 0x2E0000u + 0x7420u, 0x2E0000u - 0x5BB8u};
        GA2T_CHECK(kData_State_2bcea0 == table[GA2_DISC]);
        // C04486: the file string (s4) and the name string (a3 of the first call, 0x10 later)
        constexpr uint32_t file[]{0x2F0000u - 0x6CC8u, 0x300000u + 0x6AD8u, 0x2F0000u - 0x5028u, 0x310000u + 0x5348u, 0x300000u + 0x7F68u};
        constexpr uint32_t name[]{0x2F0000u - 0x6CB8u, 0x300000u + 0x6AE8u, 0x2F0000u - 0x5018u, 0x310000u + 0x5358u, 0x300000u + 0x7F78u};
        GA2T_CHECK(kData_Str_C04486_file == file[GA2_DISC] && kData_Str_C04486_name == name[GA2_DISC]);
        // C00420: the heap (a0); the name word and the file string of its other calls are the constants above
        constexpr uint32_t heap[]{0x2B0000u + 0x6420u, 0x2D0000u + 0x2920u, 0x2B0000u + 0x7F20u, 0x2E0000u + 0x9A0u, 0x2D0000u + 0x39A0u};
        GA2T_CHECK(kData_Heap_Default == heap[GA2_DISC]);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57MoreAddresses);

    namespace
    {
        constexpr uint32_t kSelf = 0x00c00000u, kOld = 0x00c20000u, kText = 0x00c30000u;

        // A vector object with one old node whose key text is 20 characters long: begin/end/capacity as given.
        void vectorSetup(uint32_t begin, uint32_t end, uint32_t capacity)
        {
            for (uint32_t off = 0; off < 0x40u; off += 4u)
                put32(kSelf + off, 0x5a5a5a5au);
            put32(kSelf + 4u, begin);
            put32(kSelf + 8u, end);
            put32(kSelf + 0xcu, capacity);
            put32(kSelf + 0x10u, 0xffffffffu);
            put32(kOld + 4u, kText + 0x100u);
            putString57(kText + 0x100u, "twenty characters!!!");
            putString57(kText, "key");
        }
    }

    // C00377 (type 0, +8 = t1) and C00383 (type 3, +8 and the words +0xc .. +0x14, +0x28 not written): a node appended to a
    // pointer vector (room, full, empty and full, no room at a null end).
    int runWT57PushNodes()
    {
        const int before = counters().failures;
        Env57 env;
        for (int which = 0; which < 2; ++which)
        {
            for (int mode = 0; mode < 4; ++mode)
            {
                auto setup = [&]() {
                    env.reseed();
                    std::memset(mem(kBlock57 + 0x10u), 0xcc, kBlockSize57 - 0x10u); // words nobody writes stay 0xcccccccc
                    seedHeap(kData_Heap_Default, kBlock57, kBlockSize57);
                    const uint32_t array = (mode == 2 || mode == 3) ? 0u : allocate57(0x10u).addr;
                    if (mode == 0) // room in the vector, one old node
                    {
                        put32(array, kOld);
                        vectorSetup(array, array + 4u, array + 0x10u);
                    }
                    else if (mode == 1) // full: C06133 grows the vector
                    {
                        put32(array, kOld);
                        vectorSetup(array, array + 4u, array + 4u);
                    }
                    else if (mode == 2) // empty and full
                        vectorSetup(0u, 0u, 0u);
                    else // room, but the end is null: the end advances without a store
                        vectorSetup(0u, 0u, 0x40u);
                };
                // the node the call will get from the same heap state, as the allocator leaves it: the words the call does
                // not write must still have that content
                setup();
                const gptr<void> probe = C00059(0x2cu);
                const std::vector<uint8_t> fresh = snapshot57(probe.addr, 0x2cu);
                auto freshWord = [&](uint32_t off) {
                    uint32_t v;
                    std::memcpy(&v, &fresh[off], 4);
                    return v;
                };
                setup();
                const std::vector<uint8_t> low = snapshot57(0u, 0x40u);
                if (which == 0)
                    Common_PushType0Node_C00377(gptr<void>(kSelf), kText, 0xa2a2a2a2u, 0xa3a3a3a3u, 0xa4a4a4a4u, 0xa5a5a5a5u);
                else
                    Common_PushType3Node_C00383(gptr<void>(kSelf), kText, 0xa2a2a2a2u, 0xa3a3a3a3u, 0xa4a4a4a4u);
                const uint32_t begin = get32(kSelf + 4u), end = get32(kSelf + 8u);
                if (mode == 3)
                {
                    GA2T_CHECK(begin == 0u && end == 4u);
                    GA2T_CHECK(snapshot57(0u, 0x40u) == low); // nothing is stored at a null end
                    continue;
                }
                GA2T_CHECK(end - begin == (mode == 2 ? 4u : 8u));
                const uint32_t node = get32(end - 4u);
                GA2T_CHECK(node >= kBlock57 && node < kBlock57 + kBlockSize57);
                if (mode == 0 || mode == 1)
                    GA2T_CHECK(get32(begin) == kOld);
                GA2T_CHECK(get32(node) == (which == 0 ? 0u : 3u) && get32(node + 4u) == kText);
                GA2T_CHECK(get32(node + 0x18u) == 0xa2a2a2a2u && get32(node + 0x1cu) == 0xa3a3a3a3u);
                GA2T_CHECK(get32(node + 0x20u) == 0xa4a4a4a4u && get32(node + 0x24u) == 0u);
                if (which == 0)
                {
                    GA2T_CHECK(get32(node + 8u) == 0xa5a5a5a5u);
                    GA2T_CHECK(node == probe.addr);
                    for (uint32_t off : {0xcu, 0x10u, 0x14u, 0x28u})
                        GA2T_CHECK(get32(node + off) == freshWord(off));
                }
                else
                {
                    GA2T_CHECK(node == probe.addr);
                    for (uint32_t off : {8u, 0xcu, 0x10u, 0x14u, 0x28u})
                        GA2T_CHECK(get32(node + off) == freshWord(off));
                }
                // C00388 ran: the cursor is clamped to 0 and the width is the longest key text (at least 8)
                GA2T_CHECK(get32(kSelf + 0x10u) == 0u);
                GA2T_CHECK(get32(kSelf + 0x20u) == (mode == 2 ? 8u : 20u));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57PushNodes);

    // C00379: the first entry named name gets +0x14 = value, +0xc = low, +0x10 = max(low, a3), +8 = max(min(+8, high), low),
    // every compare on whole signed registers (+8 as a signed word).
    int runWT57SetNamedIntRange()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t self = 0x00d00000u, array = 0x00d01000u, entries = 0x00d02000u, names = 0x00d03000u;
        const char *entryNames[] = {"alpha", "beta", "gamma", "beta"};
        struct Case
        {
            const char *name;
            int64_t low, a3;
            int32_t current;
        };
        const Case cases[] = {
            {"alpha", 2, 9, 5},     {"alpha", 2, 9, 1},     {"alpha", 2, 9, 12},    {"beta", 3, 3, 3},      {"gamma", 10, 4, 0},
            {"gamma", 10, 4, 100},  {"gamma", -3, -10, 0},  {"gamma", -3, 20, -50}, {"beta", 0x100000000ll, 5, 7},
            {"beta", 5, 0x100000000ll, 0x7fffffff},         {"beta", -0x100000001ll, -0x100000000ll, 4},
            {"beta", 0, 0x7fffffffll, static_cast<int32_t>(0x80000000u)},           {"delta", 1, 2, 3},     {"alph", 1, 2, 3},
            {"alphax", 1, 2, 3},    {"", 1, 2, 3},
        };
        for (const Case &c : cases)
        {
            installArena();
            for (uint32_t i = 0; i < 4u; ++i)
            {
                const uint32_t entry = entries + 0x40u * i;
                for (uint32_t off = 0; off < 0x40u; off += 4u)
                    put32(entry + off, 0x5a5a5a5au);
                putString57(names + 0x10u * i, entryNames[i]);
                put32(entry + 4u, names + 0x10u * i);
                put32(entry + 8u, static_cast<uint32_t>(c.current) + i); // the matching entry's word is the case's
                put32(array + 4u * i, entry);
            }
            put32(self + 4u, array);
            put32(self + 8u, array + 16u);
            putString57(names + 0x80u, c.name);
            const uint32_t value = 0xabcdef01u;
            std::vector<uint8_t> want = snapshot57(entries, 0x100u);
            auto setWord = [&](uint32_t addr, uint32_t v) { std::memcpy(&want[addr - entries], &v, 4); };
            // the expected result: the first entry with the name
            int match = -1;
            for (int i = 0; i < 4 && match < 0; ++i)
                if (std::strcmp(entryNames[i], c.name) == 0)
                    match = i;
            if (match >= 0)
            {
                const uint32_t entry = entries + 0x40u * static_cast<uint32_t>(match);
                const int64_t high = std::max(c.low, c.a3);
                const int64_t current = static_cast<int32_t>(static_cast<uint32_t>(c.current) + static_cast<uint32_t>(match));
                const int64_t clamped = std::max(std::min(current, high), c.low);
                setWord(entry + 0x14u, value);
                setWord(entry + 0xcu, static_cast<uint32_t>(c.low));
                setWord(entry + 0x10u, static_cast<uint32_t>(high));
                setWord(entry + 8u, static_cast<uint32_t>(clamped));
            }
            Common_SetNamedIntRange_C00379(gptr<void>(self), gptr<const char>(names + 0x80u), c.low, c.a3, value);
            GA2T_CHECK(snapshot57(entries, 0x100u) == want);
            GA2T_CHECK(get32(self + 4u) == array && get32(self + 8u) == array + 16u);
        }
        // an empty vector: nothing is read or written
        installArena();
        put32(self + 4u, array);
        put32(self + 8u, array);
        put32(array, entries);
        putString57(names, "x");
        const std::vector<uint8_t> idle = snapshot57(0x00d00000u, 0x4000u);
        Common_SetNamedIntRange_C00379(gptr<void>(self), gptr<const char>(names), 1, 2, 3u);
        GA2T_CHECK(snapshot57(0x00d00000u, 0x4000u) == idle);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57SetNamedIntRange);

    // C00420: the draw object of the listing (C00059, C00412, C00414) and its ring node, compared with the callees run
    // directly in the listing's order on the same seeded heap.
    int runWT57NewDrawObj()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t self = 0x00c50000u, head = 0x00c51000u, other = 0x00c52000u, nameString = 0x00c53000u;
        for (int mode = 0; mode < 2; ++mode)
        {
            for (const uint32_t value : {0u, 0x3f800000u, 0xdeadbeefu})
            {
                auto setup = [&]() {
                    env.reseed();
                    std::memset(mem(kBlock57 + 0x10u), 0xcc, kBlockSize57 - 0x10u);
                    seedHeap(kData_Heap_Default, kBlock57, kBlockSize57);
                    put32(kNameWord420[GA2_DISC], nameString);
                    putString57(nameString, "RA_DrawObj");
                    std::memset(mem(self), 0x5a, 0x80);
                    put32(self + 0x2cu, head);
                    if (mode == 0) // an empty ring: the head points to itself
                    {
                        put32(head, head);
                        put32(head + 4u, head);
                    }
                    else // one more node before the head
                    {
                        put32(head, other);
                        put32(head + 4u, other);
                        put32(other, head);
                        put32(other + 4u, head);
                    }
                };
                setup();
                const gptr<void> object = Common_NewDrawObj_C00420(gptr<void>(self), value);
                const std::vector<uint8_t> gotHeap = heapImage57();
                const std::vector<uint8_t> gotRing = snapshot57(self, 0x2100u);
                // the oracle
                setup();
                const gptr<void> want = C00059(0x24u);
                Unknown_C00412(want);
                Common_SetWord_C00414(want, value);
                const gptr<void> node = C00022(gptr<void>(kData_Heap_Default), 0xcu, 0x10u, gptr<const char>(nameString),
                                               gptr<const char>(kFile420[GA2_DISC]), 0x7bu);
                put32(node.addr + 8u, want.addr);
                put32(node.addr, head);
                put32(node.addr + 4u, get32(head + 4u));
                put32(get32(head + 4u), node.addr);
                put32(head + 4u, node.addr);
                GA2T_CHECK(object.addr == want.addr && object.addr != 0u);
                GA2T_CHECK(gotHeap == heapImage57());
                GA2T_CHECK(gotRing == snapshot57(self, 0x2100u));
                // the ring: the new node sits before the head and holds the object
                GA2T_CHECK(get32(head + 4u) == node.addr && get32(node.addr + 8u) == object.addr);
                GA2T_CHECK(get32(node.addr) == head && get32(node.addr + 4u) == (mode == 0 ? head : other));
                GA2T_CHECK(get32(self + 0x2cu) == head && get32(self) == 0x5a5a5a5au);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57NewDrawObj);

    // C00962: the two buffers sealed with their CRC-32 (Common_Crc32, the callee, is the oracle for the values), stored
    // unaligned; the second buffer may overlap the first one's last four bytes (the CRC is taken after the first store).
    int runWT57SealTwoBuffers()
    {
        const int before = counters().failures;
        installArena();
        struct Case
        {
            uint32_t first, size1, second, size2;
        };
        const Case cases[] = {
            {0x00c80000u, 0x20u, 0x00c81000u, 0x28u},   {0x00c80001u, 0x21u, 0x00c81003u, 0x13u},  {0x00c80002u, 0x40u, 0x00c81002u, 0x100u},
            {0x00c80000u, 4u, 0x00c81000u, 4u},         {0x00c80000u, 3u, 0x00c81000u, 2u},        {0x00c80003u, 5u, 0x00c81001u, 9u},
            {0x00c80000u, 0x20u, 0x00c80018u, 0x20u},   // the second range includes the CRC stored at +0x1c of the first
            {0x00c80001u, 0x30u, 0x00c80029u, 0x15u},   // overlapping, unaligned
        };
        constexpr uint32_t window = 0x00c7ff00u, windowBytes = 0x1400u;
        for (const Case &c : cases)
        {
            auto seed = [&]() {
                installArena();
                for (uint32_t i = 0; i < 0x200u; ++i)
                {
                    *mem(0x00c80000u + i) = static_cast<uint8_t>(i * 7u + 3u);
                    *mem(0x00c81000u + i) = static_cast<uint8_t>(i * 13u + 5u);
                }
                put32(kData_Word_2bce78, c.size1);
                put32(kData_Word_2bce74, c.size2);
                put32(kData_Word_7ea944, 0x11111111u);
                put32(kData_Word_2bcab8, 0x22222222u);
                put32(kData_Word_2bcac0, 0x33333333u);
            };
            // the oracle: the callee run on the memory in the listing's order (first range, its store, second range, its store)
            seed();
            const uint32_t crc1 = Common_Crc32(gptr<const void>(c.first), static_cast<int32_t>(c.size1 - 4u));
            std::memcpy(mem(c.first + c.size1 - 4u), &crc1, 4);
            const uint32_t crc2 = Common_Crc32(gptr<const void>(c.second), static_cast<int32_t>(c.size2 - 4u));
            std::memcpy(mem(c.second + c.size2 - 4u), &crc2, 4);
            const std::vector<uint8_t> want = snapshot57(window, windowBytes);
            seed();
            const uint32_t a0 = 0xa0a0a0a0u;
            const int32_t result = Common_SealTwoBuffers_C00962(a0, gptr<void>(c.first), gptr<void>(c.second));
            GA2T_CHECK(result == 1);
            GA2T_CHECK(get32(kData_Word_7ea944) == a0);
            GA2T_CHECK(get32(kData_Word_2bcab8) == c.first);
            GA2T_CHECK(get32(kData_Word_2bcac0) == 5u);
            GA2T_CHECK(get32(kData_Word_2bce78) == c.size1 && get32(kData_Word_2bce74) == c.size2);
            GA2T_CHECK(snapshot57(window, windowBytes) == want);
            // a size of at most 4 gives a length of at most 0, whose CRC is 0 (Common_Crc32)
            if (c.size1 <= 4u)
                GA2T_CHECK(crc1 == 0u);
            if (c.size2 <= 4u)
                GA2T_CHECK(crc2 == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57SealTwoBuffers);

    // C00969: index of the record whose name equals the argument in the table of 0x30 byte records behind the state word.
    int runWT57FindRecordByName()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t table = 0x00c90000u, text = 0x00c92000u;
        const std::vector<std::vector<std::string>> tables = {
            {"one", "two", "three", ""},        {"one", "two", "three", "", "four"}, {""},       {"", "x"},
            {"abc", "abcd", "ab", "abc"},       {"a", "b", "c", "d", "e", "f", "g", "h"},
        };
        const char *queries[] = {"one", "two", "three", "four", "", "abc", "abcd", "ab", "a", "h", "g", "x", "thre", "threeX"};
        for (const auto &names : tables)
        {
            for (const char *q : queries)
            {
                installArena();
                for (uint32_t i = 0; i < names.size(); ++i)
                {
                    std::memset(mem(table + 0x30u * i), 0x7e, 0x30);
                    putString57(table + 0x30u * i, names[i]);
                }
                put32(kData_State_2bcea0, table);
                putString57(text, q);
                // the model: the records up to the first empty name
                int want = -1;
                for (size_t i = 0; i < names.size(); ++i)
                {
                    if (names[i].empty())
                        break;
                    if (names[i] == q)
                    {
                        want = static_cast<int>(i);
                        break;
                    }
                }
                GA2T_CHECK(Common_FindRecordByName_C00969(gptr<const char>(text)) == want);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57FindRecordByName);

    // C04486: the Asn reallocation, compared with the callees run directly in the listing's order (C00022, C00043, memcpy,
    // C00024) on the same seeded heap, and against the copy length min(size, old size) worked out here.
    int runWT57ReallocBlock()
    {
        const int before = counters().failures;
        Env57 env;
        struct Case
        {
            bool hasBlock;
            uint32_t oldBytes;
            uint64_t size;
            uint64_t blockHigh = 0; // upper half of the block register (the block is still addressed by the low word)
        };
        const Case cases[] = {
            {false, 0, 0x40u},       {false, 0, 0u},          {true, 0x40u, 0x80u},     {true, 0x40u, 0x20u},    {true, 0x40u, 0x40u},
            {true, 0x30u, 0x100000021ull}, {true, 0x30u, 0x10000002full}, {true, 0x30u, 0u},       {true, 0x100u, 0x101u},  {true, 0x10u, 0x10u},
            {true, 0x40u, 0xffffffff00000040ull}, {true, 0x30u, 0xffffffff00000025ull},
            {true, 0x40u, 0x80u, 0x100000000ull}, {true, 0x40u, 0x20u, 0xffffffff00000000ull},
        };
        const uint32_t frameWord = kStack57 - 0x40u; // the local at sp + 0 of the original's frame
        for (const Case &c : cases)
        {
            // an allocation that stays inside its block: the copy never runs past it
            auto setup = [&]() {
                env.reseed();
                std::memset(mem(kBlock57 + 0x10u), 0xcc, kBlockSize57 - 0x10u);
                seedHeap(kData_Heap_Default, kBlock57, kBlockSize57);
                put32(frameWord, 0x7777777u);
                uint32_t block = 0u;
                if (c.hasBlock)
                {
                    block = allocate57(c.oldBytes).addr;
                    for (uint32_t i = 0; i < c.oldBytes; ++i)
                        *mem(block + i) = static_cast<uint8_t>(0x30u + i);
                }
                return block;
            };
            const uint32_t block = setup();
            if (c.hasBlock)
                GA2T_CHECK(block != 0u);
            const gptr<void> result = Asn_ReallocBlock_C04486(static_cast<uint64_t>(block) | c.blockHigh, c.size);
            const std::vector<uint8_t> gotHeap = heapImage57();
            // the size word of the old block that C00043 reports (the block header's +4), found from the oracle's run
            setup();
            const gptr<void> wantResult =
                C00022(gptr<void>(kData_Heap_Default), c.size, 0x10u, gptr<const char>(kData_Str_C04486_name), gptr<const char>(kData_Str_C04486_file), 0x2du);
            uint32_t oldWord = 0u;
            if (block != 0u)
            {
                put32(frameWord, 0x7777777u);
                GA2T_CHECK(Common_GetBlockCallerInfo_C00043(kData_Heap_Default, gptr<void>(block), frameWord, 0u, 0u) == 1u);
                oldWord = get32(frameWord);
                const uint64_t old = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(oldWord)));
                const uint32_t count = static_cast<uint32_t>(c.size < old ? c.size : old);
                Libc_memcpy(wantResult, gptr<const void>(block), count);
                C00024(gptr<void>(kData_Heap_Default), gptr<void>(block), kData_Str_C04486_file, 0x35u);
                // the independent check of the copy: min(size, old size) bytes of the old content, nothing else
                if (wantResult.addr != 0u)
                {
                    uint64_t expect = std::min<uint64_t>(c.size, oldWord);
                    for (uint32_t i = 0; i < 0x40u; ++i)
                    {
                        const bool copied = i < expect && i < c.oldBytes;
                        if (copied)
                            GA2T_CHECK(*mem(wantResult.addr + i) == static_cast<uint8_t>(0x30u + i));
                    }
                }
            }
            GA2T_CHECK(result.addr == wantResult.addr);
            GA2T_CHECK(gotHeap == heapImage57());
            if (c.size == 0u)
                GA2T_CHECK(result.addr == 0u);
            else
                GA2T_CHECK(result.addr != 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57ReallocBlock);
}
GA2_END_DISC_NS
