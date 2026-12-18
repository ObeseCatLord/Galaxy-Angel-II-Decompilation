// Art-free tests of the wave t70 condition tree natives (compiled once per disc): the record vector destructor C04104 and the
// '&' / '|' chain parser C04109 (src/game/w_t70_tree.cpp). Expected values are worked out from the instruction listings
// (dossiers). The callees run for real on the seeded default heap: C04104 is compared with a model that calls the same callees in
// the listing's order (C04114 on the tree fields, C06529(.., 2) on the string members, C00024 on the record buffer, C06529 on the
// own member, C00060 on the object) on the same heap image; C04109's trees are read back word by word and its releases are
// compared with the heap (a failed parse leaves the heap as it was).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t56.h"
#include "ga2/data_addr_wave_t70.h"
#include "test_support.h"
#include "w_strtod_env.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32t(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32t(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
    }

    // ------------------------------------------------------------------------------------------------ C04104
    int runW70DestroyRecordVector()
    {
        using namespace t57env;
        const int before = counters().failures;
        // the listings' lui / addiu pairs of the heap and of the file string
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Heap_C04104 == 0x2B0000u + 0x6420u && kData_Str_File_C04104 == 0x2E0000u + 0x6290u);
        constexpr uint32_t kVector = 0x58, kSize = 0xDC, kOwn = 0x30;
        constexpr uint32_t kTrees[] = {0x50, 0x80, 0xD8};
        constexpr uint32_t kStrings[] = {0xAC, 0x84, 0x54};
        constexpr int kNTrees = 3;
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Heap_C04104 == 0x2B0000u + 0x7F20u && kData_Str_File_C04104 == 0x2E0000u + 0x7F30u);
        constexpr uint32_t kVector = 0x58, kSize = 0xDC, kOwn = 0x30;
        constexpr uint32_t kTrees[] = {0x50, 0x80, 0xD8};
        constexpr uint32_t kStrings[] = {0xAC, 0x84, 0x54};
        constexpr int kNTrees = 3;
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Heap_C04104 == 0x2D0000u + 0x2920u && kData_Str_File_C04104 == 0x300000u + 0x3A20u);
        constexpr uint32_t kVector = 0x5C, kSize = 0xE8, kOwn = 0x34;
        constexpr uint32_t kTrees[] = {0x5C, 0x8C, 0xE4};
        constexpr uint32_t kStrings[] = {0xB8, 0x90, 0x60};
        constexpr int kNTrees = 3;
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Heap_C04104 == 0x2E0000u + 0x9A0u && kData_Str_File_C04104 == 0x310000u + 0x2270u);
        constexpr uint32_t kVector = 0x5C, kSize = 0xEC, kOwn = 0x34;
        constexpr uint32_t kTrees[] = {0x5C, 0x8C, 0xB8, 0xE8};
        constexpr uint32_t kStrings[] = {0xBC, 0x90, 0x60};
        constexpr int kNTrees = 4;
#else // EIGOU_2
        GA2T_CHECK(kData_Heap_C04104 == 0x2D0000u + 0x39A0u && kData_Str_File_C04104 == 0x300000u + 0x4EB0u);
        constexpr uint32_t kVector = 0x5C, kSize = 0xE8, kOwn = 0x34;
        constexpr uint32_t kTrees[] = {0x5C, 0x8C, 0xE4};
        constexpr uint32_t kStrings[] = {0xB8, 0x90, 0x60};
        constexpr int kNTrees = 3;
#endif
        GA2T_CHECK(kData_Heap_C04104 == kData_Heap_Default);
        auto node = [&](uint32_t kind, uint32_t l, uint32_t r) {
            const uint32_t p = allocate57(0x20u).addr;
            std::memset(mem(p), 0, 0x20);
            W32t(p, kind);
            W32t(p + 4, l);
            W32t(p + 8, r);
            return p;
        };
        auto restore = [&](const std::vector<uint8_t> &img) {
            std::memcpy(mem(kData_Heap_Default - 0x100u), img.data(), 0x300u);
            std::memcpy(mem(kBlock57), img.data() + 0x300u, img.size() - 0x300u);
        };
        // Object and records: records[i] has the tree fields given (0 = none), the string members hold 0x5A bytes
        struct Rec
        {
            uint32_t trees[4];
        };
        auto run = [&](const std::vector<Rec> &recs, bool bufferPresent, uint32_t flags, int kind) {
            Env57 env;
            const uint32_t self = allocate57(0x200u).addr;
            std::memset(mem(self), 0x5A, 0x200);
            const uint32_t buffer = bufferPresent ? allocate57(kSize * static_cast<uint32_t>(recs.size() + 1)).addr : 0u;
            if (buffer != 0u)
                std::memset(mem(buffer), 0x5A, kSize * static_cast<uint32_t>(recs.size() + 1));
            std::vector<std::vector<uint32_t>> built;
            // the tree of record i, field j: kind 0 leaf, 1 one operator over two leaves, 2 nested operators
            for (size_t i = 0; i < recs.size(); ++i)
            {
                for (int j = 0; j < kNTrees; ++j)
                {
                    uint32_t t = 0;
                    switch (recs[i].trees[j])
                    {
                    case 1: t = node(7u, 0u, 0u); break;
                    case 2: t = node(2u, node(0u, 0u, 0u), node(1u, 0u, 0u)); break;
                    case 3: t = node(3u, node(2u, node(0u, 0u, 0u), 0u), node(3u, 0u, node(1u, 0u, 0u))); break;
                    default: break;
                    }
                    W32t(buffer + static_cast<uint32_t>(i) * kSize + kTrees[j], t);
                }
            }
            W32t(self + kVector + 4, buffer);
            W32t(self + kVector + 8, buffer + static_cast<uint32_t>(recs.size()) * kSize);
            if (!bufferPresent)
                W32t(self + kVector + 8, 0u);
            const auto start = heapImage57();
            // the model: the callees in the listing's order
            const uint32_t b = R32t(self + kVector + 4), e = R32t(self + kVector + 8);
            if (b != e)
                for (uint32_t r = b; r != e; r += kSize)
                    for (int j = 0; j < kNTrees; ++j)
                        if (R32t(r + kTrees[j]) != 0u)
                            Game_ReleaseTreeNode_C04114(gptr<void>(self), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(R32t(r + kTrees[j])))));
            if (b != e)
                for (uint32_t r = b; r != e; r += kSize)
                    for (uint32_t s : kStrings)
                        C06529(gptr<void>(r + s), 2u);
            if (b != 0u)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(b), kData_Str_File_C04104, 0x86u);
            C06529(gptr<void>(self + kOwn), 2u);
            uint64_t expectedResult = 0u;
            if ((flags & 1u) != 0u)
                expectedResult = C00060(gptr<void>(self));
            const auto expected = heapImage57();
            restore(start);
            const uint64_t result = Game_DestroyRecordVectorObject_C04104(gptr<void>(self), flags);
            GA2T_CHECK(result == expectedResult);
            GA2T_CHECK(heapImage57() == expected);
            (void)kind;
        };
        const std::vector<Rec> none;
        run(none, false, 0u, 0);
        run(none, false, 1u, 0);
        run(none, true, 0u, 0); // begin == end, both the buffer? (end is the buffer + 0 here): the buffer is released
        run({{{0, 0, 0, 0}}}, true, 0u, 0);
        run({{{1, 0, 0, 0}}}, true, 1u, 0);
        run({{{0, 2, 0, 0}}}, true, 2u, 0);
        run({{{0, 0, 3, 0}}, {{2, 1, 0, 3}}}, true, 0xFFFFFFFFu, 0);
        run({{{3, 3, 3, 3}}, {{2, 2, 2, 2}}, {{1, 1, 1, 1}}}, true, 0xFFFFFFFEu, 0);
        run({{{0, 0, 0, 2}}, {{0, 0, 0, 0}}, {{3, 0, 0, 3}}}, true, 3u, 0);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70DestroyRecordVector);

    // ------------------------------------------------------------------------------------------------ C04109
    int runW70ParseConditionChain()
    {
        using namespace t57env;
        const int before = counters().failures;
        constexpr uint32_t kText = 0x00C40000u, kStrs = 0x00C42000u;
        struct Entry
        {
            const char *str;
            uint32_t len;
        };
        const Entry table[6] = {{"LT", 2}, {"GE", 2}, {"=", 1}, {"<>", 2}, {"abc", 3}, {"xyz", 1}};
        // runs the parser on `text`; the heap image before is returned through `start`
        auto setup = [&](const std::string &text) {
            ::ga2::g_env.ctx->r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack57));
            // the character table and the reentrancy structure of the number scanner
            uint8_t *ctype = mem(kData_CtypeTable - 1);
            for (int c = 9; c <= 13; ++c)
                ctype[1 + c] = 0x28;
            ctype[1 + ' '] = 0x88;
            for (int c = '0'; c <= '9'; ++c)
                ctype[1 + c] = 0x04;
            const uint32_t reent = 0x00500000u;
            W32t(kData_ReentVar, reent);
            W32t(reent, 0u);
            strtodenv::seedDivisionTables();
            uint32_t at = kStrs;
            for (int i = 0; i < 6; ++i)
            {
                std::memcpy(mem(at), table[i].str, std::strlen(table[i].str) + 1);
                W32t(kData_StrTable_C04108 + 8 * i, at);
                W32t(kData_StrTable_C04108 + 8 * i + 4, table[i].len);
                at += 0x20;
            }
            std::memset(mem(kText), 0, 0x100);
            std::memcpy(mem(kText), text.c_str(), text.size() + 1);
        };
        // a token node of the tests' text: kind, number, string index, number
        auto isToken = [&](uint32_t n, uint32_t kind, uint32_t a, uint32_t idx, uint32_t b) {
            return n != 0u && R32t(n) == kind && R32t(n + 4) == a && R32t(n + 8) == idx && R32t(n + 0xC) == b;
        };
        auto isOp = [&](uint32_t n, uint32_t kind) { return n != 0u && R32t(n) == kind && R32t(n + 4) != 0u && R32t(n + 8) != 0u; };
        // the text is Game_ParseConditionChain_C04109's argument; a failed parse must leave the heap as it was
        auto parse = [&](const std::string &text, uint32_t &out, bool &heapRestored) {
            setup(text);
            const auto start = heapImage57();
            // where the first 0x10 byte allocation of this heap lands; after a failed parse (everything released and coalesced) it
            // lands there again
            const uint32_t probe = allocate57(0x10u).addr;
            std::memcpy(mem(kData_Heap_Default - 0x100u), start.data(), 0x300u);
            std::memcpy(mem(kBlock57), start.data() + 0x300u, start.size() - 0x300u);
            out = Game_ParseConditionChain_C04109(gptr<void>(0x1234u), gptr<char>(kText)).addr;
            heapRestored = false;
            if (out == 0u)
                heapRestored = allocate57(0x10u).addr == probe;
            else
                heapRestored = out != probe;
        };
        bool same = false;
        uint32_t out = 0;
        // a single token: the node of the token itself is returned
        {
            Env57 env;
            parse("f12LT34", out, same);
            GA2T_CHECK(isToken(out, 1, 12, 0, 34));
        }
        {
            Env57 env;
            parse("v5GE-7", out, same);
            GA2T_CHECK(isToken(out, 0, 5, 1, 0xFFFFFFF9u));
        }
        // two tokens joined by '&': an operator node of kind 2 (left: the first token, right: the second)
        {
            Env57 env;
            parse("f1LT2&v3GE4", out, same);
            GA2T_CHECK(isOp(out, 2) && R32t(out + 0xC) != 0x77u);
            GA2T_CHECK(isToken(R32t(out + 4), 1, 1, 0, 2) && isToken(R32t(out + 8), 0, 3, 1, 4));
        }
        // '|': kind 3
        {
            Env57 env;
            parse("v3GE4|f1LT2", out, same);
            GA2T_CHECK(isOp(out, 3));
            GA2T_CHECK(isToken(R32t(out + 4), 0, 3, 1, 4) && isToken(R32t(out + 8), 1, 1, 0, 2));
        }
        // a chain: ((a | b) & c), left deep
        {
            Env57 env;
            parse("f1LT2|v3GE4&f5=6", out, same);
            GA2T_CHECK(isOp(out, 2));
            const uint32_t l = R32t(out + 4);
            GA2T_CHECK(isOp(l, 3) && isToken(R32t(l + 4), 1, 1, 0, 2) && isToken(R32t(l + 8), 0, 3, 1, 4));
            GA2T_CHECK(isToken(R32t(out + 8), 1, 5, 2, 6));
            // four tokens: (((a & b) & c) | d)
        }
        {
            Env57 env;
            parse("f1LT2&f3LT4&f5LT6|f7LT8", out, same);
            GA2T_CHECK(isOp(out, 3) && isToken(R32t(out + 8), 1, 7, 0, 8));
            const uint32_t l = R32t(out + 4);
            GA2T_CHECK(isOp(l, 2) && isToken(R32t(l + 8), 1, 5, 0, 6));
            const uint32_t ll = R32t(l + 4);
            GA2T_CHECK(isOp(ll, 2) && isToken(R32t(ll + 4), 1, 1, 0, 2) && isToken(R32t(ll + 8), 1, 3, 0, 4));
        }
        // nothing to parse: null or empty text gives 0 without touching the heap
        {
            Env57 env;
            setup("");
            const auto start = heapImage57();
            GA2T_CHECK(Game_ParseConditionChain_C04109(gptr<void>(0x1234u), gptr<char>(0u)).addr == 0u);
            GA2T_CHECK(Game_ParseConditionChain_C04109(gptr<void>(0x1234u), gptr<char>(kText)).addr == 0u);
            GA2T_CHECK(heapImage57() == start);
        }
        // failures: 0 is returned and everything allocated has gone back to the heap
        const char *bad[] = {"zzz",                // no token at all
                             "f1LT2x",             // a character that is neither NUL, '&' nor '|' after the token
                             "f1LT2 ",             // a blank (below '\'')
                             "f1LT2^",             // above '\'' but not '|'
                             "f1LT2\x80",          // a negative byte is below '\''
                             "f1LT2&",             // the second token is missing
                             "f1LT2|",             // ... after '|'
                             "f1LT2&zzz",          // the second token fails
                             "f1LT2&f3LT4x",       // a stray character after the second token
                             "f1LT2&f3LT4&",       // missing third token
                             "f1LT2|v3GE4&f5=6~",  // stray character after a three token chain
                             "f1LT2|v3GE4&zz"};    // third token fails
        for (const char *b : bad)
        {
            Env57 env;
            parse(b, out, same);
            GA2T_CHECK(out == 0u);
            GA2T_CHECK(same);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW70ParseConditionChain);
}
GA2_END_DISC_NS
