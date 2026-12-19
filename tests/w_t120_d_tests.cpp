// t120 art-free tests, group d (compiled once per disc): Game_LoadResIdNameVecFromIdx_C03214, which resizes a vector of 0x2C byte
// (id, fixed string) records to the key count of the open section of a CIdxRead table and fills it from the keys. The table is the
// synthetic one of w_t44_idx_env.h; the callees run for real. The expected state is the one a plain reading of the listing gives:
// the scenario's own key list decides the key count, the largest id and the strings (not the callees), the resize uses the vector
// primitives on an identical world (Game_ResIdNameVecFillInsert_C06523 with the stack record the listing builds: word +0 stack
// garbage, string empty), and the whole 32 MB arena is compared except the dead stack below the test sp.
#include "ga2gen.h"

#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t113.h"
#include "ga2/data_addr_wave_t120.h"
#include "w_t57_env.h"
#include "w_t44_idx_env.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using namespace ::t36test;
    using namespace t57env;

    namespace
    {
        constexpr uint32_t kVec = 0x00700000u, kRefValue = 0x00720000u, kNameString = 0x00740000u, kOtherName = 0x00660000u;
        constexpr uint32_t kDeadLow = kStack57 - 0x1000u;
        constexpr size_t kArena = 0x2000000;
        constexpr uint32_t kStride = 0x2C;
        constexpr uint32_t kJunkWord = 0xA5A5A5A5u; // the stack word at the frame base, never written by the function
        constexpr uint64_t kReturn120 = 0x0000000000401230ull;

        struct Key
        {
            std::string key, value; // key "#id" or a name (id -1)
        };
        struct Scenario
        {
            std::vector<Key> keys;
            bool open = true; // the section is selected
            int32_t id(size_t i) const { return keys[i].key[0] == '#' ? std::atoi(keys[i].key.c_str() + 1) : -1; }
        };

        uint32_t get32w(uint32_t a) { return t36test::get32(a); }
        void put32w(uint32_t a, uint32_t v) { t36test::put32(a, v); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, ::ga2test::mem(a), 2); return v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(::ga2test::mem(a), &v, 2); }
        uint64_t widen(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

        void randomRecord(uint32_t at, ::ga2test::Rng &rng)
        {
            for (uint32_t b = 0; b < kStride; ++b)
                *::ga2test::mem(at + b) = static_cast<uint8_t>(rng.next());
            W16(at + 0x24, static_cast<uint16_t>(rng.below(31)));
        }
        uint32_t allocate(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(get32w(kData_Ptr_2cd994_t113)),
                          gptr<const char>(kData_File_2e43d0_t113), 0x7bu)
                .addr;
        }

        // The world: heap, names the vector primitives use, the key table with the section open, a vector of `size` random records
        // in a block with room for `capacity`, the junk stack word.
        void freshWorld(Env57 &env, const Scenario &s, uint32_t size, uint32_t capacity, uint32_t seed)
        {
            env.reseed();
            put32w(kData_Ptr_2cd994_t113, kNameString);
            std::memcpy(::ga2test::mem(kNameString), "RA_ResIdNameVec", 16);
            std::memcpy(::ga2test::mem(kData_File_2e43d0_t113), "common/repalloc.h", 18);
            t44idx::Section basic{"BASIC", {}};
            for (const Key &k : s.keys)
                basic.entries.push_back({k.key, k.value});
            t44idx::buildTable({basic, t44idx::Section{"OTHER", {}}});
            std::memcpy(::ga2test::mem(kOtherName), "OTHER", 6);
            std::memcpy(::ga2test::mem(kOtherName + 0x100u), "BASIC", 6);
            if (s.open)
                (void)CIdxRead_OpenSection(gptr<CIdxRead>(t44idx::kReader), gptr<const char>(kOtherName + 0x100u));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            put32w(kData_Ptr_Section_t120, kOtherName);
#endif
            ::ga2test::Rng rng(seed);
            const uint32_t buffer = capacity ? allocate(capacity * kStride) : 0u;
            for (uint32_t i = 0; i < capacity; ++i)
                randomRecord(buffer + i * kStride, rng);
            put32w(kVec + 4u, buffer);
            put32w(kVec + 8u, buffer + size * kStride);
            put32w(kVec + 0xcu, buffer + capacity * kStride);
            put32w(kStack57 - 0x90u, kJunkWord);
            // the record the reference passes to the fill-insert: the stack record of the listing (word garbage, empty string)
            put32w(kRefValue, kJunkWord);
            ::ga2test::mem(kRefValue + 4u)[0] = 0;
            W16(kRefValue + 4u + 0x20u, 0u);
        }

        // What the listing does, written against the arena from the scenario's own data.
        void reference(Env57 &env, const Scenario &s)
        {
            const int32_t keyCount = s.open ? static_cast<int32_t>(s.keys.size()) : 0;
            int32_t maxId = -1;
            if (s.open)
                for (size_t i = 0; i < s.keys.size(); ++i)
                    if (s.id(i) > maxId)
                        maxId = s.id(i);
            const uint32_t begin = get32w(kVec + 4u), end = get32w(kVec + 8u);
            const uint32_t size = (end - begin) / kStride;
            if (static_cast<uint32_t>(keyCount) < size)
            {
                // shrink: C06529(string, 2) on every record from the key count up (first byte and length cleared), the end moves down
                for (uint32_t r = begin + static_cast<uint32_t>(keyCount) * kStride; r != end; r += kStride)
                {
                    ::ga2test::mem(r + 4u)[0] = 0;
                    W16(r + 4u + 0x20u, 0u);
                }
                put32w(kVec + 8u, begin + static_cast<uint32_t>(keyCount) * kStride);
            }
            else if (static_cast<uint32_t>(keyCount) > size)
            {
                Game_ResIdNameVecFillInsert_C06523(gptr<void>(kVec), end, static_cast<uint32_t>(keyCount) - size, gptr<const void>(kRefValue));
            }
            int32_t added = 0;
            for (int32_t id = 0; id <= maxId; ++id)
            {
                const Key *found = nullptr;
                for (size_t i = 0; i < s.keys.size() && !found; ++i)
                    if (s.id(i) == id)
                        found = &s.keys[i];
                if (!found)
                    continue;
                const uint32_t record = get32w(kVec + 4u) + static_cast<uint32_t>(added) * kStride;
                put32w(record, static_cast<uint32_t>(id));
                const uint32_t length = found->value.size() < 0x1Fu ? static_cast<uint32_t>(found->value.size()) : 0x1Eu;
                W16(record + 0x24u, static_cast<uint16_t>(length));
                std::memcpy(::ga2test::mem(record + 4u), found->value.data(), length);
                ::ga2test::mem(record + 4u)[length] = 0;
                ++added;
            }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            if (maxId > 0xFFFF)
                (void)CIdxRead_OpenSection(gptr<CIdxRead>(t44idx::kReader), gptr<const char>(kOtherName));
            if (added != keyCount)
                (void)CIdxRead_OpenSection(gptr<CIdxRead>(t44idx::kReader), gptr<const char>(kOtherName));
#endif
        }

        std::vector<uint8_t> g_start, g_expected;
        void snapshotArena(std::vector<uint8_t> &into) { into.assign(::ga2test::mem(0), ::ga2test::mem(0) + kArena); }
        void restoreFrom(const std::vector<uint8_t> &from) { std::memcpy(::ga2test::mem(0), from.data(), kArena); }
        bool sameOutsideStack(const std::vector<uint8_t> &expected)
        {
            return std::memcmp(::ga2test::mem(0), expected.data(), kDeadLow) == 0 &&
                   std::memcmp(::ga2test::mem(kStack57), expected.data() + kStack57, kArena - kStack57) == 0;
        }
        constexpr unsigned kSaved[] = {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 28u, 30u};

        void runCase(Env57 &env, bool guest, const Scenario &s, uint32_t size, uint32_t capacity, uint32_t seed, const char *what)
        {
            freshWorld(env, s, size, capacity, seed);
            snapshotArena(g_start);
            reference(env, s);
            snapshotArena(g_expected);
            restoreFrom(g_start);
            auto &ctx = env.ctx;
            for (unsigned r = 1u; r < 32u; ++r)
                t36test::set(ctx, r, 0x1111000000000000ull + r * 0x01010101u);
            t36test::set(ctx, 29u, kStack57);
            t36test::set(ctx, 31u, kReturn120);
            if (guest)
            {
                t36test::set(ctx, 4u, t44idx::kReader);
                t36test::set(ctx, 5u, kVec);
                ctx.pc = kAddr_Game_LoadResIdNameVecFromIdx_C03214;
                ::ga2::abi::callin<&Game_LoadResIdNameVecFromIdx_C03214, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn120));
            }
            else
            {
                ctx.pc = 0x00400100u;
                Game_LoadResIdNameVecFromIdx_C03214(gptr<CIdxRead>(t44idx::kReader), gptr<void>(kVec));
            }
            const bool same = sameOutsideStack(g_expected);
            if (!same)
                std::fprintf(stderr, "[t120] %s %s: size %u capacity %u guest %d differs\n", GA2_DISC_NAME, what, size, capacity, guest ? 1 : 0);
            GA2T_CHECK(same);
            GA2T_CHECK(t36test::get(ctx, 29u) == kStack57 && t36test::get(ctx, 31u) == kReturn120);
            for (unsigned r : kSaved)
                GA2T_CHECK(t36test::get(ctx, r) == 0x1111000000000000ull + r * 0x01010101u);
            // the frame: the stack record's word is never written, s0 .. s7 at +0x40 .., fp at +0x80, ra at +0x88
            GA2T_CHECK(get32w(kStack57 - 0x90u) == kJunkWord);
            for (unsigned i = 0; i < 8u; ++i)
                GA2T_CHECK(get32w(kStack57 - 0x90u + 0x40u + 8u * i) == static_cast<uint32_t>(0x1111000000000000ull + (16u + i) * 0x01010101u));
            GA2T_CHECK(get32w(kStack57 - 0x90u + 0x80u) == static_cast<uint32_t>(0x1111000000000000ull + 30u * 0x01010101u));
            GA2T_CHECK(get32w(kStack57 - 0x90u + 0x88u) == static_cast<uint32_t>(kReturn120));
        }

        std::string text(size_t length, char fill) { return std::string(length, fill); }
    } // namespace

    int runW120LoadResIdNameVec()
    {
        std::fprintf(stderr, "[t120] runW120LoadResIdNameVec %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        Env57 env;
        GA2T_CHECK(env.scope.ready);
        if (!env.scope.ready)
            return counters().failures - before;
        std::vector<std::pair<const char *, Scenario>> scenarios;
        {
            Scenario s;
            s.keys = {{"#0", "zero"}, {"#2", "two"}, {"#5", "five"}, {"#7", text(40, 'x')}};
            scenarios.push_back({"sparse ids, a long value", s});
        }
        {
            Scenario s;
            s.keys = {{"#0", ""}, {"#1", text(29, 'a')}, {"#2", text(30, 'b')}, {"#3", text(31, 'c')}, {"#4", text(32, 'd')}, {"#5", "e"}};
            scenarios.push_back({"string lengths", s});
        }
        {
            Scenario s;
            s.keys = {{"#1", "one"}, {"name", "x"}, {"#1", "dup"}};
            scenarios.push_back({"names and duplicate ids", s});
        }
        {
            Scenario s;
            scenarios.push_back({"empty section", s});
        }
        {
            Scenario s;
            s.keys = {{"#3", "three"}, {"#70000", "big"}};
            scenarios.push_back({"id above 0xFFFF", s});
        }
        {
            Scenario s;
            s.keys = {{"#0", "a"}, {"#1", "b"}};
            s.open = false;
            scenarios.push_back({"no section selected", s});
        }
        {
            Scenario s;
            for (unsigned i = 0; i < 12u; ++i)
                s.keys.push_back({"#" + std::to_string(i), "k" + std::to_string(i)});
            scenarios.push_back({"twelve keys", s});
        }
        uint32_t seed = 700;
        for (const bool guest : {false, true})
            for (const auto &entry : scenarios)
            {
                const Scenario &s = entry.second;
                const uint32_t keys = s.open ? static_cast<uint32_t>(s.keys.size()) : 0u;
                for (const uint32_t size : {0u, keys > 0u ? keys - 1u : 1u, keys, keys + 2u, 9u})
                    for (const uint32_t spare : {0u, 3u})
                        runCase(env, guest, s, size, size + spare, ++seed, entry.first);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW120LoadResIdNameVec);
}
GA2_END_DISC_NS
