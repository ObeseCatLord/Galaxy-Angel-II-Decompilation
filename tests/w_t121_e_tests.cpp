// t121 art-free test of Game_LoadNameVecFromIdx_C03213 (src/game/w_t121_game.cpp): a vector of 0x28 byte records (string, length
// halfword at +0x20, vtable word at +0x24) resized to min(maxId, limit) + 1 records and filled from a CIdxRead table. The table is
// the synthetic one of w_t44_idx_env.h; the callees run for real. The expected state is what a plain reading of the listing gives from
// the scenario's own data: the largest id and the strings come from the scenario's key list, the tail records' destructors are the
// jalr targets (a stub in the function table that records its a0 / a1), the growth is the vector primitive on an identical world
// with the default constructed string as the value. The whole 32 MB arena is compared except the dead stack below the test sp.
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
        constexpr uint32_t kVec = 0x00700000u, kRefValue = 0x00720000u, kNameString = 0x00740000u, kVtable = 0x00750000u;
        constexpr uint32_t kStub = 0x002bf000u; // the destructor the records' vtable names (no function lives there)
        constexpr uint32_t kDeadLow = kStack57 - 0x1000u;
        constexpr size_t kArena = 0x2000000;
        constexpr uint32_t kStride = 0x28;
        constexpr uint64_t kReturn121 = 0x0000000000401230ull;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr int32_t kLimit = 0x200;
#else
        constexpr int32_t kLimit = 0x400;
#endif
        constexpr int16_t kAdjust = -0x18;

        struct Key
        {
            std::string key, value; // key "#id"
        };
        struct Scenario
        {
            std::vector<Key> keys;
            bool open = true;
            int32_t id(size_t i) const { return std::atoi(keys[i].key.c_str() + 1); }
        };
        struct Seen
        {
            uint64_t a0, a1;
        };
        std::vector<Seen> g_seen;
        void destructorStub(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_seen.push_back({t36test::get(*ctx, 4u), t36test::get(*ctx, 5u)});
            t36test::set(*ctx, 2u, 0x77u);
            ctx->pc = static_cast<uint32_t>(t36test::get(*ctx, 31u));
        }

        uint32_t get32w(uint32_t a) { return t36test::get32(a); }
        void put32w(uint32_t a, uint32_t v) { t36test::put32(a, v); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(::ga2test::mem(a), &v, 2); }
        uint64_t widen(uint32_t w) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w))); }

        void randomRecord(uint32_t at, ::ga2test::Rng &rng)
        {
            for (uint32_t b = 0; b < kStride; ++b)
                *::ga2test::mem(at + b) = static_cast<uint8_t>(rng.next());
            W16(at + 0x20, static_cast<uint16_t>(rng.below(31)));
            put32w(at + 0x24, kVtable);
        }
        uint32_t allocate(uint32_t bytes)
        {
            return C00022(gptr<void>(kData_Heap_Default), bytes, 0x10u, gptr<const char>(get32w(kData_Ptr_2cd994_t113)),
                          gptr<const char>(kData_File_2e43d0_t113), 0x7bu)
                .addr;
        }

        void freshWorld(Env57 &env, const Scenario &s, uint32_t size, uint32_t capacity, uint32_t seed)
        {
            env.reseed();
            put32w(kData_Ptr_2cd994_t113, kNameString);
            std::memcpy(::ga2test::mem(kNameString), "RA_ResNameVec", 14);
            std::memcpy(::ga2test::mem(kData_File_2e43d0_t113), "common/repalloc.h", 18);
            t44idx::Section basic{"BASIC", {}};
            for (const Key &k : s.keys)
                basic.entries.push_back({k.key, k.value});
            t44idx::buildTable({basic, t44idx::Section{"OTHER", {}}});
            std::memcpy(::ga2test::mem(kNameString + 0x100u), "BASIC", 6);
            if (s.open)
                (void)CIdxRead_OpenSection(gptr<CIdxRead>(t44idx::kReader), gptr<const char>(kNameString + 0x100u));
            put32w(kVtable + 8u, 0u);
            W16(kVtable + 8u, static_cast<uint16_t>(kAdjust));
            put32w(kVtable + 0xcu, kStub);
            ::ga2test::Rng rng(seed);
            const uint32_t buffer = capacity ? allocate(capacity * kStride) : 0u;
            for (uint32_t i = 0; i < capacity; ++i)
                randomRecord(buffer + i * kStride, rng);
            put32w(kVec + 4u, buffer);
            put32w(kVec + 8u, buffer + size * kStride);
            put32w(kVec + 0xcu, buffer + capacity * kStride);
            // the value the growth copies: the default constructed string (what the stack string is after Common_FixString30_Init)
            Common_FixString30_Init(gptr<void>(kRefValue));
        }

        std::vector<Seen> g_expectedSeen;
        void reference(Env57 &env, const Scenario &s)
        {
            (void)env;
            g_expectedSeen.clear();
            g_seen.clear();
            int32_t maxId = -1;
            if (s.open)
                for (size_t i = 0; i < s.keys.size(); ++i)
                    if (s.id(i) > maxId)
                        maxId = s.id(i);
            const int32_t last = maxId < kLimit + 1 ? maxId : kLimit;
            if (last < 0)
                return;
            const uint32_t wanted = static_cast<uint32_t>(last) + 1u;
            const uint32_t begin = get32w(kVec + 4u), end = get32w(kVec + 8u);
            const uint32_t size = (end - begin) / kStride;
            if (wanted < size)
            {
                for (uint32_t r = begin + wanted * kStride; r != end; r += kStride)
                    g_expectedSeen.push_back({widen(r + static_cast<uint32_t>(static_cast<int32_t>(kAdjust))), 2u});
                put32w(kVec + 8u, begin + wanted * kStride);
            }
            else if (wanted > size)
            {
                Game_ResNameVecFillInsert_C06522(gptr<void>(kVec), end, wanted - size, gptr<const void>(kRefValue));
            }
            // what the vector primitive's own destructor calls (it moves and destroys the old elements) did on the reference run
            for (const Seen &seen : g_seen)
                g_expectedSeen.push_back(seen);
            for (int32_t id = 0; id <= last; ++id)
            {
                const Key *found = nullptr;
                for (size_t i = 0; i < s.keys.size() && !found; ++i)
                    if (s.id(i) == id)
                        found = &s.keys[i];
                const uint32_t record = get32w(kVec + 4u) + static_cast<uint32_t>(id) * kStride;
                if (!found)
                {
                    W16(record + 0x20u, 0u);
                    ::ga2test::mem(record)[0] = 0;
                    continue;
                }
                const uint32_t length = found->value.size() < 0x1Fu ? static_cast<uint32_t>(found->value.size()) : 0x1Eu;
                W16(record + 0x20u, static_cast<uint16_t>(length));
                std::memcpy(::ga2test::mem(record), found->value.data(), length);
                ::ga2test::mem(record)[length] = 0;
            }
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
            g_seen.clear();
            auto &ctx = env.ctx;
            for (unsigned r = 1u; r < 32u; ++r)
                t36test::set(ctx, r, 0x1111000000000000ull + r * 0x01010101u);
            t36test::set(ctx, 29u, kStack57);
            t36test::set(ctx, 31u, kReturn121);
            uint64_t got;
            if (guest)
            {
                t36test::set(ctx, 4u, t44idx::kReader);
                t36test::set(ctx, 5u, kVec);
                ctx.pc = kAddr_Game_LoadNameVecFromIdx_C03213;
                ::ga2::abi::callin<&Game_LoadNameVecFromIdx_C03213, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn121));
                got = t36test::get(ctx, 2u);
            }
            else
            {
                ctx.pc = 0x00400100u;
                got = Game_LoadNameVecFromIdx_C03213(gptr<CIdxRead>(t44idx::kReader), gptr<void>(kVec));
            }
            const bool same = sameOutsideStack(g_expected);
            if (!same)
                std::fprintf(stderr, "[t121] %s %s: size %u capacity %u guest %d differs\n", GA2_DISC_NAME, what, size, capacity, guest ? 1 : 0);
            GA2T_CHECK(same);
            GA2T_CHECK(got == 1u);
            GA2T_CHECK(g_seen.size() == g_expectedSeen.size());
            for (size_t i = 0; i < g_seen.size() && i < g_expectedSeen.size(); ++i)
                GA2T_CHECK(g_seen[i].a0 == g_expectedSeen[i].a0 && g_seen[i].a1 == g_expectedSeen[i].a1);
            GA2T_CHECK(t36test::get(ctx, 29u) == kStack57 && t36test::get(ctx, 31u) == kReturn121);
            for (unsigned r : kSaved)
                GA2T_CHECK(t36test::get(ctx, r) == 0x1111000000000000ull + r * 0x01010101u);
            for (unsigned i = 0; i < 8u; ++i)
                GA2T_CHECK(get32w(kStack57 - 0x90u + 0x40u + 8u * i) == static_cast<uint32_t>(0x1111000000000000ull + (16u + i) * 0x01010101u));
            GA2T_CHECK(get32w(kStack57 - 0x90u + 0x80u) == static_cast<uint32_t>(kReturn121));
        }

        std::string text(size_t length, char fill) { return std::string(length, fill); }
    } // namespace

    int runW121LoadNameVec()
    {
        const int before = counters().failures;
        Env57 env;
        GA2T_CHECK(env.scope.ready);
        if (!env.scope.ready)
            return counters().failures - before;
        const auto old = env.scope.runtime.hasFunction(kStub) ? env.scope.runtime.lookupFunction(kStub) : PS2Runtime::RecompiledFunction{};
        GA2T_CHECK(env.scope.runtime.registerFunction(kStub, &destructorStub));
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
            s.keys = {{"#1", "one"}, {"#1", "dup"}};
            scenarios.push_back({"duplicate ids", s});
        }
        {
            Scenario s;
            scenarios.push_back({"empty section", s});
        }
        {
            Scenario s;
            s.keys = {{"#3", "three"}, {"#70000", "big"}};
            scenarios.push_back({"id above the limit", s});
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
        uint32_t seed = 900;
        for (const bool guest : {false, true})
            for (const auto &entry : scenarios)
            {
                const Scenario &s = entry.second;
                for (const uint32_t size : {0u, 1u, 4u, 8u, 12u, 13u, 20u})
                    for (const uint32_t spare : {0u, 3u})
                        runCase(env, guest, s, size, size + spare, ++seed, entry.first);
            }
        env.scope.runtime.registerFunction(kStub, old);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW121LoadNameVec);
}
GA2_END_DISC_NS
