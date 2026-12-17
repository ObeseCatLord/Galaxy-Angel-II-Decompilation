// Art-free synthetic tests for wave t63, part 2 (cache entry copy, name searches, buffer releases, heap node release).
// Expected values come from the instruction listings; callees run directly where their effects are the oracle.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t63.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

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
        constexpr uint32_t kObjB = 0x00c00000u;
        constexpr uint32_t kAuxB = 0x00d00000u;
        constexpr uint32_t kOutB = 0x00e00000u;

        void fillB(uint32_t a, uint32_t bytes, uint8_t v) { std::memset(mem(a), v, bytes); }
        void putStrB(uint32_t a, const char *s) { std::memcpy(mem(a), s, std::strlen(s) + 1); }
        std::string getStrB(uint32_t a) { return std::string(reinterpret_cast<const char *>(mem(a))); }
    }

    // The lui / addiu arithmetic of the listings against the generated addresses (zettai, mugen-1, mugen-2, eigou-1, eigou-2).
    int runWT63BAddresses()
    {
        const int before = counters().failures;
        constexpr uint32_t heap[]{0x2B0000u + 0x6420u, 0x2D0000u + 0x2920u, 0x2B0000u + 0x7F20u, 0x2E0000u + 0x9A0u, 0x2D0000u + 0x39A0u};
        constexpr uint32_t file249[]{0x2E0000u - 0x69A8u, 0x2F0000u + 0x5E68u, 0x2E0000u - 0x4E28u, 0x300000u + 0x40E8u, 0x2F0000u + 0x6F68u};
        constexpr uint32_t file6073[]{0x2D0000u + 0x7478u, 0x2F0000u + 0x3C88u, 0x2E0000u - 0x7000u, 0x300000u + 0x1F08u, 0x2F0000u + 0x4D88u};
        constexpr uint32_t vtbl[]{0x2D0000u + 0x3BF0u, 0x2F0000u + 0x1F0u, 0x2D0000u + 0x56F0u, 0x300000u - 0x1D10u, 0x2F0000u + 0x12B0u};
        constexpr uint32_t count967[]{0x2C0000u - 0x355Cu, 0x2E0000u - 0x705Cu, 0x2C0000u - 0x1A5Cu, 0x2E0000u + 0x7024u, 0x2E0000u - 0x5FDCu};
        constexpr uint32_t table967[]{0x7F0000u - 0x5BE0u, 0x500000u + 0x7F60u, 0x7F0000u - 0x3F60u, 0x510000u + 0x67E0u, 0x510000u - 0x6C20u};
        constexpr uint32_t count970[]{0x2C0000u - 0x3550u, 0x2E0000u - 0x7050u, 0x2C0000u - 0x1A50u, 0x2E0000u + 0x7030u, 0x2E0000u - 0x5FD0u};
        constexpr uint32_t ptr970[]{0x2C0000u - 0x3160u, 0x2E0000u - 0x6C60u, 0x2C0000u - 0x1660u, 0x2E0000u + 0x7420u, 0x2E0000u - 0x5BB8u};
        constexpr uint32_t file15[]{0x2D0000u + 0x7438u, 0x2F0000u + 0x3C48u, 0x2E0000u - 0x7040u, 0x300000u + 0x1EC8u, 0x2F0000u + 0x4D48u};
        constexpr uint32_t word15[]{0x2B0000u + 0x6380u, 0x2D0000u + 0x2880u, 0x2B0000u + 0x7E80u, 0x2E0000u + 0x900u, 0x2D0000u + 0x3900u};
        const unsigned d = GA2_DISC;
        GA2T_CHECK(kData_Heap_C00249 == heap[d] && kData_Heap_C06073 == heap[d] && kData_Heap_C00015 == heap[d]);
        GA2T_CHECK(kData_File_C00249 == file249[d] && kData_File_C06073 == file6073[d] && kData_Vtbl_CSceneControl == vtbl[d]);
        GA2T_CHECK(kData_Count_C00967 == count967[d] && kData_Table_C00967 == table967[d]);
        GA2T_CHECK(kData_Count_C00970 == count970[d] && kData_Ptr_C00970 == ptr970[d]);
        GA2T_CHECK(kData_File_C00015 == file15[d] && kData_Word_C00015 == word15[d]);
        GA2T_CHECK(kData_Word_C00015 == kData_Heap_Default - 0xa0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63BAddresses);

    // C00732: the data copy of a chosen cache entry.
    int runWT63CacheEntry()
    {
        const int before = counters().failures;
        Env57 env;
        std::vector<uint8_t> hello{'h', 'e', 'l', 'l', 'o'};
        std::vector<uint8_t> text;
        for (int i = 0; i < 300; ++i)
            text.push_back(static_cast<uint8_t>("abcabcabdxyz"[i % 12]));
        const std::vector<uint8_t> storedBlock = arzBlock(hello, 0, false);
        const std::vector<uint8_t> lzssBlock = arzBlock(text, 1, false);
        const uint32_t stored = kAuxB, packedStored = kAuxB + 0x400u, packedLzss = kAuxB + 0x800u, dst = kOutB;
        fillB(kAuxB, 0x1000, 0);
        auto build = [&](uint32_t e, uint32_t size, const std::vector<uint8_t> &data, uint32_t packedSize) {
            put32(e + 0x80u, size);
            put32(e + 0x84u, packedSize);
            std::memcpy(mem(e + 0xc0u), data.data(), data.size());
        };
        build(stored, 5u, hello, 0u);
        build(packedStored, 5u, storedBlock, static_cast<uint32_t>(storedBlock.size()));
        build(packedLzss, 300u, lzssBlock, static_cast<uint32_t>(lzssBlock.size()));
        const std::vector<uint8_t> entriesBefore(mem(kAuxB), mem(kAuxB) + 0x1000);
        auto run = [&](uint32_t entry, uint64_t limit, uint64_t a0 = 0x1234567800000000ull) {
            fillB(dst, 0x400, 0xcc);
            return Common_ReadCacheEntryData_C00732(a0, gptr<void>(entry), gptr<void>(dst), limit);
        };
        // stored entry: memcpy of size bytes when limit >= size (unsigned 64 bit)
        GA2T_CHECK(run(stored, 5) == 1u && std::memcmp(mem(dst), "hello", 5) == 0 && mem(dst)[5] == 0xcc);
        GA2T_CHECK(run(stored, 4) == 0u && mem(dst)[0] == 0xcc);
        GA2T_CHECK(run(stored, 0) == 0u && mem(dst)[0] == 0xcc);
        GA2T_CHECK(run(stored, 0x100000005ull) == 1u && std::memcmp(mem(dst), "hello", 5) == 0);
        GA2T_CHECK(run(stored, 0x100000004ull) == 1u && std::memcmp(mem(dst), "hello", 5) == 0); // a 64 bit compare
        GA2T_CHECK(run(stored, 0xffffffffull) == 1u && std::memcmp(mem(dst), "hello", 5) == 0);
        GA2T_CHECK(run(stored, 5, 0u) == 1u && std::memcmp(mem(dst), "hello", 5) == 0); // a0 is not used
        // the size word is sign-extended for the compare: a negative size is above any limit below 2^64 - 2^31
        put32(stored + 0x80u, 0xfffffffeu);
        GA2T_CHECK(run(stored, 0x7fffffffull) == 0u && mem(dst)[0] == 0xcc);
        GA2T_CHECK(run(stored, 0x7fffffffffffffffull) == 0u && mem(dst)[0] == 0xcc);
        GA2T_CHECK(run(stored, 0xffffffff00000000ull) == 0u && mem(dst)[0] == 0xcc);
        put32(stored + 0x80u, 5u);
        // packed entries go through Arz_Decompress with the low word of the limit as the capacity
        GA2T_CHECK(run(packedStored, 5) == 1u && std::memcmp(mem(dst), "hello", 5) == 0);
        GA2T_CHECK(run(packedStored, 4) == 0u && mem(dst)[0] == 0xcc);
        GA2T_CHECK(run(packedLzss, 300) == 1u && std::memcmp(mem(dst), text.data(), 300) == 0 && mem(dst)[300] == 0xcc);
        GA2T_CHECK(run(packedLzss, 299) == 0u && mem(dst)[0] == 0xcc);
        GA2T_CHECK(run(packedLzss, 0x100000000ull + 100) == 1u && mem(dst)[0] == 0xcc); // size test passes, the decoder's capacity is 100
        GA2T_CHECK(run(packedLzss, 0x100000000ull + 300) == 1u && std::memcmp(mem(dst), text.data(), 300) == 0);
        GA2T_CHECK(std::vector<uint8_t>(mem(kAuxB), mem(kAuxB) + 0x1000) == entriesBefore); // the entries are only read
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63CacheEntry);

    // C00221: binary search of a sorted table of 0x10 byte entries.
    int runWT63SortedSearch()
    {
        const int before = counters().failures;
        Env57 env;
        const uint32_t table = kObjB, entries = kAuxB, strings = kAuxB + 0x4000u, key = kOutB;
        for (uint32_t n = 0; n <= 40; ++n)
        {
            fillB(entries, 0x800, 0x66);
            put32(table + 4, n);
            put32(table + 8, entries);
            std::vector<std::string> names;
            for (uint32_t i = 0; i < n; ++i)
            {
                // sorted: "b00".."b39" spaced by two (so every second candidate is absent)
                char buf[8];
                std::snprintf(buf, sizeof buf, "b%02u", 2 * i);
                names.push_back(buf);
                putStrB(strings + i * 8u, buf);
                put32(entries + i * 0x10u, strings + i * 8u);
                put32(entries + i * 0x10u + 4, 0xabcd0000u + i);
            }
            for (uint32_t i = 0; i < n; ++i)
            {
                putStrB(key, names[i].c_str());
                GA2T_CHECK(Common_FindSortedNameEntry_C00221(gptr<void>(table), gptr<const char>(key)).addr == entries + i * 0x10u);
            }
            const char *missing[] = {"", "a", "b", "b0", "b00x", "c", "b01", "b03", "b77", "zz", "B00", "b100"};
            for (const char *m : missing)
            {
                putStrB(key, m);
                bool present = false;
                uint32_t at = 0;
                for (uint32_t i = 0; i < n; ++i)
                    if (names[i] == m)
                        present = true, at = i;
                const uint32_t got = Common_FindSortedNameEntry_C00221(gptr<void>(table), gptr<const char>(key)).addr;
                GA2T_CHECK(got == (present ? entries + at * 0x10u : 0u));
            }
        }
        // the table object and the entries are only read
        const std::vector<uint8_t> before2(mem(table), mem(table) + 0x10);
        putStrB(key, "b04");
        (void)Common_FindSortedNameEntry_C00221(gptr<void>(table), gptr<const char>(key));
        GA2T_CHECK(std::vector<uint8_t>(mem(table), mem(table) + 0x10) == before2);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63SortedSearch);

    namespace
    {
        std::vector<uint8_t> imageAround(uint32_t heap, uint32_t block, uint32_t blockSize)
        {
            std::vector<uint8_t> image(mem(heap - 0x100u), mem(heap - 0x100u) + 0x300u);
            image.insert(image.end(), mem(block), mem(block) + blockSize + 0x40u);
            return image;
        }
    }

    // C00249: releases the words at +4, +8, +0xc through C00024 (lines 0x11c, 0x120, 0x125) and clears them.
    int runWT63ReleaseThree()
    {
        const int before = counters().failures;
        Env57 env;
        for (unsigned mask = 0; mask < 8; ++mask)
        {
            env.reseed();
            fillB(kObjB, 0x40, 0x5a);
            uint32_t block[3] = {0, 0, 0};
            for (unsigned k = 0; k < 3; ++k)
                if (mask & (1u << k))
                    block[k] = allocate57(0x40u + 0x30u * k).addr;
            put32(kObjB + 4, block[0]);
            put32(kObjB + 8, block[1]);
            put32(kObjB + 0xc, block[2]);
            const std::vector<uint8_t> allocated = heapImage57();
            Common_ReleaseThreeBuffers_C00249(gptr<void>(kObjB));
            const std::vector<uint8_t> got = heapImage57();
            const uint32_t wordsAfter[5] = {get32(kObjB), get32(kObjB + 4), get32(kObjB + 8), get32(kObjB + 0xc), get32(kObjB + 0x10)};
            // the oracle: the same releases made by the callee itself; nothing at all when the first word is null
            env.reseed();
            uint32_t again[3] = {0, 0, 0};
            for (unsigned k = 0; k < 3; ++k)
                if (mask & (1u << k))
                    again[k] = allocate57(0x40u + 0x30u * k).addr;
            GA2T_CHECK(again[0] == block[0] && again[1] == block[1] && again[2] == block[2]);
            const uint32_t lines[3] = {0x11cu, 0x120u, 0x125u};
            uint32_t expectWord[3] = {block[0], block[1], block[2]};
            if (block[0] != 0u)
            {
                for (unsigned k = 0; k < 3; ++k)
                    if (block[k] != 0u)
                    {
                        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(block[k]), kData_File_C00249, lines[k]);
                        expectWord[k] = 0u;
                    }
            }
            GA2T_CHECK(got == heapImage57());
            if (block[0] != 0u)
                GA2T_CHECK(got != allocated);
            else
                GA2T_CHECK(got == allocated);
            GA2T_CHECK(wordsAfter[1] == expectWord[0] && wordsAfter[2] == expectWord[1] && wordsAfter[3] == expectWord[2]);
            GA2T_CHECK(wordsAfter[0] == 0x5a5a5a5au && wordsAfter[4] == 0x5a5a5a5au);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63ReleaseThree);

    // C06073 (CSceneControl virtual slot 1): the deleting destructor.
    int runWT63SceneDestroy()
    {
        const int before = counters().failures;
        Env57 env;
        for (unsigned flags : {0u, 1u, 2u, 3u, 0x80000001u, 0xfffffffeu})
            for (int hasBuffer = 0; hasBuffer < 2; ++hasBuffer)
            {
                // the object and its vector buffer, as both runs build them (the pool memory is part of the heap image)
                auto build = [&](uint32_t &self, uint32_t &buffer) {
                    env.reseed();
                    self = allocate57(0x80u).addr;
                    buffer = hasBuffer ? allocate57(0x100u).addr : 0u;
                    fillB(self, 0x80, 0x33);
                    put32(self + 0x14, 0x11111111u);
                    put32(self + 0x18, buffer);
                    put32(self + 0x1c, buffer + (hasBuffer ? 0x40u : 0u)); // eight elements of 8 bytes
                    put32(self + 0x34, 0x22222222u);
                };
                uint32_t self = 0, buffer = 0;
                build(self, buffer);
                const std::vector<uint8_t> selfImage(mem(self), mem(self) + 0x80);
                const uint64_t got = CSceneControl_vfn_1(gptr<void>(self), flags);
                const std::vector<uint8_t> after = heapImage57();
                const uint32_t vtableWord = get32(self + 0x34);
                const std::vector<uint8_t> selfAfter(mem(self), mem(self) + 0x80);
                // the oracle
                uint32_t self2 = 0, buffer2 = 0;
                build(self2, buffer2);
                GA2T_CHECK(self2 == self && buffer2 == buffer);
                uint64_t expect = 0u;
                put32(self2 + 0x34, kData_Vtbl_CSceneControl); // the store comes first (the object lives in the pool memory of the image)
                if (buffer2 != 0u)
                    (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(buffer2), kData_File_C06073, 0x86u);
                if (flags & 1u)
                    expect = C00060(gptr<void>(self2));
                GA2T_CHECK(got == expect);
                GA2T_CHECK(after == heapImage57());
                GA2T_CHECK(vtableWord == kData_Vtbl_CSceneControl);
                // the object itself changes only at +0x34 (a released object's memory belongs to the heap again, so it is
                // compared only when the flags do not release it)
                if (!(flags & 1u))
                {
                    std::vector<uint8_t> want = selfImage;
                    std::memcpy(want.data() + 0x34, &kData_Vtbl_CSceneControl, 4);
                    GA2T_CHECK(selfAfter == want);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63SceneDestroy);

    // C00967: finds the 0x40 byte slot with the name, clears its first byte and returns its index.
    int runWT63ClearSlot()
    {
        const int before = counters().failures;
        Env57 env;
        const uint32_t key = kOutB;
        for (int32_t count : {0, 1, 3, 20, -1, -5})
        {
            fillB(kData_Table_C00967, 20 * 0x40, 0x7e);
            for (int i = 0; i < 20; ++i)
            {
                char buf[16];
                std::snprintf(buf, sizeof buf, "slot%d", i);
                putStrB(kData_Table_C00967 + 0x40u * static_cast<uint32_t>(i), buf);
            }
            put32(kData_Count_C00967, static_cast<uint32_t>(count));
            const int usable = count > 0 ? count : 0;
            for (int probe = 0; probe < 22; ++probe)
            {
                char buf[16];
                std::snprintf(buf, sizeof buf, "slot%d", probe);
                putStrB(key, buf);
                const std::vector<uint8_t> tableBefore(mem(kData_Table_C00967), mem(kData_Table_C00967) + 20 * 0x40);
                const int32_t got = Common_ClearNamedSlot_C00967(gptr<const char>(key));
                const bool found = probe < usable;
                GA2T_CHECK(got == (found ? probe : -1));
                std::vector<uint8_t> want = tableBefore;
                if (found)
                    want[static_cast<size_t>(probe) * 0x40u] = 0;
                GA2T_CHECK(std::vector<uint8_t>(mem(kData_Table_C00967), mem(kData_Table_C00967) + 20 * 0x40) == want);
                // the cleared slots read as empty strings now: the empty name finds the first of them (slot 0, cleared first)
                if (found)
                {
                    putStrB(key, "");
                    GA2T_CHECK(Common_ClearNamedSlot_C00967(gptr<const char>(key)) == 0);
                    GA2T_CHECK(get32(kData_Count_C00967) == static_cast<uint32_t>(count));
                }
            }
        }
        // a prefix or a longer name does not match
        put32(kData_Count_C00967, 3u);
        fillB(kData_Table_C00967, 3 * 0x40, 0);
        putStrB(kData_Table_C00967, "abc");
        putStrB(key, "ab");
        GA2T_CHECK(Common_ClearNamedSlot_C00967(gptr<const char>(key)) == -1);
        putStrB(key, "abcd");
        GA2T_CHECK(Common_ClearNamedSlot_C00967(gptr<const char>(key)) == -1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63ClearSlot);

    // C00970: finds the 0x30 byte entry with the name and tells whether its word at +0x2c is 4.
    int runWT63Kind4()
    {
        const int before = counters().failures;
        Env57 env;
        const uint32_t key = kOutB, table = kAuxB;
        const uint32_t kinds[] = {4u, 0u, 5u, 4u, 0x80000004u, 0xfffffffcu, 3u, 4u};
        for (int32_t count : {0, 1, 4, 8, -3})
        {
            fillB(table, 8 * 0x30, 0x7e);
            for (int i = 0; i < 8; ++i)
            {
                char buf[16];
                std::snprintf(buf, sizeof buf, "ent%d", i);
                putStrB(table + 0x30u * static_cast<uint32_t>(i), buf);
                put32(table + 0x30u * static_cast<uint32_t>(i) + 0x2c, kinds[i]);
            }
            put32(kData_Ptr_C00970, table);
            put32(kData_Count_C00970, static_cast<uint32_t>(count));
            const int usable = count > 0 ? count : 0;
            for (int probe = 0; probe < 10; ++probe)
            {
                char buf[16];
                std::snprintf(buf, sizeof buf, "ent%d", probe);
                putStrB(key, buf);
                const uint32_t got = Common_IsNamedEntryKind4_C00970(gptr<const char>(key));
                const bool found = probe < usable;
                GA2T_CHECK(got == ((found && kinds[probe] == 4u) ? 1u : 0u));
            }
        }
        // the table is not written
        std::vector<uint8_t> image(mem(table), mem(table) + 8 * 0x30);
        putStrB(key, "ent1");
        (void)Common_IsNamedEntryKind4_C00970(gptr<const char>(key));
        GA2T_CHECK(std::vector<uint8_t>(mem(table), mem(table) + 8 * 0x30) == image);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT63Kind4);
}
GA2_END_DISC_NS
