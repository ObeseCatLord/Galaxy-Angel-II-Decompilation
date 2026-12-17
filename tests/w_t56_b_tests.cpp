// Art-free tests of the wave t56 natives, part 2 (compiled once per disc): the active-entry list builder (C03546).
// Expected values are worked out from the instruction listings (dossiers), not from the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t56.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_strtod_env.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        // restores the machine context the suites that ran before this one left installed (a leftover context makes later suites'
        // natives spin without a runtime)
        struct CtxGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        [[maybe_unused]] uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        [[maybe_unused]] uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        [[maybe_unused]] void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        [[maybe_unused]] void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        [[maybe_unused]] uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        [[maybe_unused]] void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }
        // the character table (entry c + 1 for character c) and the reentrancy structure the number scanner uses
        [[maybe_unused]] void seedCtype()
        {
            uint8_t *table = mem(kData_CtypeTable - 1);
            for (int c = 9; c <= 13; ++c)
                table[1 + c] = 0x28;
            table[1 + ' '] = 0x88;
            for (int c = '0'; c <= '9'; ++c)
                table[1 + c] = 0x04;
            const uint32_t reent = 0x00500000u;
            W32(kData_ReentVar, reent);
            W32(reent, 0u);
        }
    }

    // ------------------------------------------------------------------------------------------------ C03546
    int runW56ActiveEntries()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kOut = 0x00830000u, kInner = 0x00810000u;
        // entry i: the callees get the address self + 0x68 + 4i and read the inner object pointer from the word there; the inner
        // object's word +0x10 is 1000 * i - 3 and +0x18 is 0xABCD0000 | (0x111 * i + 0x7000)
        auto inner = [&](uint32_t i) { return kInner + 0x4000u + 0x100u * i; };
        struct Entry
        {
            uint32_t flags;
            uint16_t half;
            bool nullInner;
        };
        auto run = [&](const Entry (&e)[16]) {
            installArena();
            std::memset(mem(kOut), 0xCC, 0x400);
            for (uint32_t i = 0; i < 16; ++i)
            {
                W32(kSelf + 0xA8 + 0x18 * i, e[i].flags);
                W16(kSelf + 0xB0 + 0x18 * i, e[i].half);
                W32(inner(i) + 0x10, 1000u * i - 3u);
                W32(inner(i) + 0x18, 0xABCD0000u | (0x111u * i + 0x7000u));
                W32(kSelf + 0x68 + 4 * i, e[i].nullInner ? 0u : inner(i));
            }
            Game_CollectActiveEntries_C03546(gptr<void>(kSelf), gptr<void>(kOut));
        };
        auto check = [&](const Entry (&e)[16]) {
            run(e);
            uint32_t n = 0;
            for (uint32_t i = 0; i < 16; ++i)
            {
                if (!((e[i].flags & 1u) != 0u && (e[i].flags & 4u) == 0u))
                    continue;
                const uint32_t rec = kOut + 4u + 12u * n;
                GA2T_CHECK(R32(rec + 0) == i);
                GA2T_CHECK(R32(rec + 4) == (e[i].nullInner ? 0xFFFFFFFFu : 1000u * i - 3u));
                GA2T_CHECK(R16(rec + 8) == e[i].half);
                GA2T_CHECK(R16(rec + 10) == (e[i].nullInner ? 0u : ((0x111u * i + 0x7000u) & 0xFFFFu)));
                ++n;
            }
            GA2T_CHECK(R32(kOut) == n);
            // nothing after the last record was written
            for (uint32_t b = 4u + 12u * n; b < 0x400u; ++b)
                if (*mem(kOut + b) != 0xCC)
                {
                    GA2T_CHECK(false);
                    break;
                }
        };
        Entry e[16];
        // none active (flag bit 0 clear, or bit 2 set)
        for (int i = 0; i < 16; ++i)
            e[i] = {static_cast<uint32_t>((i & 1) ? 0x4u : 0x0u), static_cast<uint16_t>(0x100 + i), false};
        check(e);
        // all active, with other bits around
        for (int i = 0; i < 16; ++i)
            e[i] = {0xFFFFFFFBu & (0x1u | (static_cast<uint32_t>(i) << 3) | 0x80000000u), static_cast<uint16_t>(0xF000 + 17 * i), false};
        check(e);
        // flag words 1, 5, 0x80000001, 0xFFFFFFFF, 3, 2 and 0x7FFFFFFB mixed; a null inner pointer on some
        const uint32_t pats[] = {1u, 5u, 0x80000001u, 0xFFFFFFFFu, 3u, 2u, 0x7FFFFFFBu, 0u, 4u, 0xFFFFFFFEu};
        for (int round = 0; round < 6; ++round)
        {
            Rng rng(round + 1);
            for (int i = 0; i < 16; ++i)
                e[i] = {pats[rng.below(10)], static_cast<uint16_t>(rng.next()), rng.below(4) == 0};
            check(e);
        }
        // only the last entry (15) is active: the count and one record
        for (int i = 0; i < 16; ++i)
            e[i] = {0u, 0u, false};
        e[15] = {1u, 0xBEEF, false};
        check(e);
        // only the first entry
        e[15].flags = 0u;
        e[0] = {0x11u, 0x8001, true};
        check(e);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56ActiveEntries);

    // ------------------------------------------------------------------------------------------------ C01936
    int runW56ScaledOffset()
    {
        CtxGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kFlag = 0x2C0, kVec = 0x2E0;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kFlag = 0x320, kVec = 0x340;
#else
        constexpr uint32_t kFlag = 0x30C, kVec = 0x320;
#endif
        constexpr uint32_t kSelf = 0x00800000u, kSrc = 0x00820000u;
        // the callee's float: the word +0x168 = 10 (range base 10) gives the float at +0x680 on zettai and mugen-2; the word +0x16c
        // equal to 0x14 (eigou-1) or 0xA gives the float at +0x7c0 (eigou-1) or +0x6e0
        auto setup = [&](float distance) {
            installArena();
            std::memset(mem(kSelf), 0xCC, 0x900);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            W32(kSelf + 0x168, 10u);
            WF(kSelf + 0x680, distance);
#elif GA2_DISC_IS(EIGOU_1)
            W32(kSelf + 0x16C, 0x14u);
            WF(kSelf + 0x7C0, distance);
#else
            W32(kSelf + 0x16C, 0xAu);
            WF(kSelf + 0x6E0, distance);
#endif
            for (uint32_t i = 0; i < 16; ++i)
                *mem(kSrc + i) = static_cast<uint8_t>(0x10 + i);
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(0x00F00000);
            c.r[25] = _mm_set_epi32(1, 2, 3, 4);
        };
        const float xs[4] = {3.5f, -2.25f, 100.125f, 7.75f};
        const float gs[] = {0.0f, 250.0f, 999.5f, 1000.0f, 1000.5f, -500.0f, 1e9f, -0.0f, 123.456f, 1.0f, -1000.0f, 1001.0f};
        for (float g : gs)
            for (uint32_t srcOff : {0u, 8u, 15u})
            {
                setup(g);
                Game_SetScaledOffsetByDistance_C01936(xs[0], xs[1], xs[2], xs[3], gptr<void>(kSelf), gptr<const void>(kSrc + srcOff));
                float f = 1.0f - g / 1000.0f;
                if (f < 0.0f)
                {
                    GA2T_CHECK(R32(kSelf + kFlag) == 0u);
                    // nothing else was written, $t9 is untouched
                    bool clean = true;
                    for (uint32_t b = kFlag + 4; b < kVec + 16 + 8; ++b)
                        clean = clean && *mem(kSelf + b) == 0xCC;
                    GA2T_CHECK(clean);
                    GA2T_CHECK(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[25]) == 4);
                    continue;
                }
                if (1.0f < f)
                    f = 1.0f;
                GA2T_CHECK(R32(kSelf + kFlag) == 1u);
                GA2T_CHECK(R32(kSelf + kFlag + 4) == bitsOf(xs[0] * f));
                GA2T_CHECK(R32(kSelf + kFlag + 8) == bitsOf(xs[1] * f));
                GA2T_CHECK(R32(kSelf + kFlag + 12) == bitsOf(xs[2] * f));
                GA2T_CHECK(R32(kSelf + kFlag + 16) == bitsOf(xs[3] * f));
                // the 16 bytes at (src & ~15) are copied to the slot, $t9 holds them, the bytes around the slot are untouched
                bool copied = true;
                for (uint32_t i = 0; i < 16; ++i)
                    copied = copied && *mem(kSelf + kVec + i) == static_cast<uint8_t>(0x10 + i);
                GA2T_CHECK(copied);
                uint8_t t9[16];
                std::memcpy(t9, &::ga2::g_env.ctx->r[25], 16);
                GA2T_CHECK(std::memcmp(t9, mem(kSrc), 16) == 0);
                GA2T_CHECK(*mem(kSelf + kVec + 16) == 0xCC);
                GA2T_CHECK(*mem(kSelf + kFlag - 1) == 0xCC);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56ScaledOffset);

    // ------------------------------------------------------------------------------------------------ C01657
    int runW56IntMapSet()
    {
        CtxGuard guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTreeOff = 0x4C8;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kTreeOff = 0x428;
#else
        constexpr uint32_t kTreeOff = 0x420;
#endif
        constexpr uint32_t kSelf = 0x00800000u, kHeader = 0x00810000u, kBlock = 0x00a00000u;
        const uint32_t tree = kSelf + kTreeOff;
        // the tree: header word at tree + 4 (root +4, leftmost +8, rightmost +0xc), element count at tree + 8; node: colour +0,
        // parent +4, left +8, right +0xc, key +0x10, value +0x14
        auto seed = [&]() {
            installArena();
            beginCtx();
            ::t36test::seedHeap(kData_Heap_Default, kBlock, 0x20000u);
            ::t36test::put32(tree + 4u, kHeader);
            ::t36test::put32(tree + 8u, 0u);
            ::t36test::put32(kHeader, 0u);
            ::t36test::put32(kHeader + 4u, 0u);
            ::t36test::put32(kHeader + 8u, kHeader);
            ::t36test::put32(kHeader + 0xCu, kHeader);
        };
        std::map<int32_t, uint32_t> model;
        std::map<int32_t, uint32_t> nodeOf;
        auto check = [&]() {
            std::vector<std::pair<int32_t, uint32_t>> seen;
            std::vector<uint32_t> nodes;
            std::function<void(uint32_t)> walk = [&](uint32_t n) {
                if (n == 0u)
                    return;
                walk(R32(n + 8));
                seen.push_back({static_cast<int32_t>(R32(n + 0x10)), R32(n + 0x14)});
                nodes.push_back(n);
                walk(R32(n + 0xC));
            };
            walk(R32(kHeader + 4));
            const std::vector<std::pair<int32_t, uint32_t>> want(model.begin(), model.end());
            GA2T_CHECK(seen == want);
            if (seen != want)
                return;
            GA2T_CHECK(R32(tree + 8) == model.size());
            if (!nodes.empty())
            {
                GA2T_CHECK(R32(kHeader + 8) == nodes.front() && R32(kHeader + 0xC) == nodes.back());
            }
            else
            {
                GA2T_CHECK(R32(kHeader + 8) == kHeader && R32(kHeader + 0xC) == kHeader);
            }
            // a key already in the map keeps its node
            std::size_t i = 0;
            for (const auto &kv : model)
            {
                auto it = nodeOf.find(kv.first);
                if (it == nodeOf.end())
                    nodeOf[kv.first] = nodes[i];
                else
                    GA2T_CHECK(it->second == nodes[i]);
                ++i;
            }
        };
        auto put = [&](int32_t key, uint32_t value) {
            Game_IntMapSetValue_C01657(gptr<void>(kSelf), key, value);
            model[key] = value;
            check();
        };
        seed();
        check();
        put(20, 200u);
        put(10, 100u);
        put(30, 300u);
        put(20, 201u);       // existing: the value is replaced
        put(25, 250u);
        put(5, 50u);
        put(35, 350u);
        put(-1, 0xFFFFFFFFu);
        put(static_cast<int32_t>(0x80000000u), 0x80000000u); // the smallest key: signed order puts it first
        put(0x7FFFFFFF, 0x7FFFFFFFu);
        put(0, 0u);
        put(-2147483647, 7u);
        put(static_cast<int32_t>(0x80000000u), 0x12345678u);
        // a longer run with duplicates (keys of a small signed range), values from the generator
        {
            seed();
            model.clear();
            nodeOf.clear();
            Rng rng(7);
            for (int i = 0; i < 150; ++i)
                put(static_cast<int32_t>(rng.below(81)) - 40, rng.next());
            // ascending and descending runs
            for (int k = 100; k < 120; ++k)
                put(k, static_cast<uint32_t>(k) * 3u);
            for (int k = -100; k > -120; --k)
                put(k, static_cast<uint32_t>(k) * 5u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56IntMapSet);

    // ------------------------------------------------------------------------------------------------ C03283
    int runW56TextBytes()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kSrc = 0x00880000u, kDst = 0x00890000u;
        auto run = [&](const std::string &text, int64_t maxLen) {
            installArena();
            beginCtx();
            std::memset(mem(kDst), 0xCC, 0x400);
            std::memcpy(mem(kSrc), text.c_str(), text.size() + 1);
            const int32_t n = Game_ParseTextToBytes_C03283(gptr<void>(kDst), maxLen, gptr<const uint8_t>(kSrc));
            return n;
        };
        auto bytesAre = [&](const std::string &want) {
            for (std::size_t i = 0; i < want.size(); ++i)
                if (*mem(kDst + i) != static_cast<uint8_t>(want[i]))
                    return false;
            return *mem(kDst + want.size()) == 0u && *mem(kDst + want.size() + 1) == 0xCC;
        };
        const std::string t = std::string("ab") + "\x82\xa0" + "cd"; // a, b, one Shift-JIS character (lead 0x82, trail 0xA0), c, d
        GA2T_CHECK(run(t, 100) == 6 && bytesAre(t));
        GA2T_CHECK(run(t, 7) == 6 && bytesAre(t));
        // count + 1 (a single) or count + 2 (a pair) must stay below maxLen: the NUL takes the last byte
        GA2T_CHECK(run(t, 6) == 5 && bytesAre(t.substr(0, 5)));
        GA2T_CHECK(run(t, 5) == 4 && bytesAre(t.substr(0, 4)));
        GA2T_CHECK(run(t, 4) == 2 && bytesAre(t.substr(0, 2)));
        GA2T_CHECK(run(t, 3) == 2 && bytesAre(t.substr(0, 2)));
        GA2T_CHECK(run(t, 2) == 1 && bytesAre(t.substr(0, 1)));
        GA2T_CHECK(run(t, 1) == 0 && bytesAre(""));
        GA2T_CHECK(run(t, 0) == 0 && bytesAre(""));
        GA2T_CHECK(run(t, -1) == 0 && bytesAre(""));
        // the length is a whole 64 bit register: a set upper half is not ignored
        GA2T_CHECK(run(t, 0x100000000ll) == 6 && bytesAre(t));
        GA2T_CHECK(run(t, 0x100000000ll + 3) == 6 && bytesAre(t));
        GA2T_CHECK(run(t, -0x100000000ll) == 0 && bytesAre(""));
        GA2T_CHECK(run(t, static_cast<int64_t>(0xFFFFFFFF80000000ull)) == 0 && bytesAre(""));
        GA2T_CHECK(run(t, 0x7FFFFFFF) == 6 && bytesAre(t));
        // pairs and singles in other orders; the empty text; a lone lead byte at the end ends the parse
        const std::string u = std::string("\x88\x9f\x93\xfa") + "Z" + "\x81\x40";
        GA2T_CHECK(run(u, 100) == 7 && bytesAre(u));
        GA2T_CHECK(run(u, 6) == 5 && bytesAre(u.substr(0, 5))); // pair 2 < 6, pair 4 < 6, single 5 < 6, the last pair 7 < 6 fails
        GA2T_CHECK(run(u, 5) == 4 && bytesAre(u.substr(0, 4)));
        GA2T_CHECK(run("", 10) == 0 && bytesAre(""));
        GA2T_CHECK(run(std::string("ab\x82"), 10) == 2 && bytesAre("ab"));
        // more than 0x200 entries: the parser stops at 0x200 and so does the output
        {
            const std::string longText(600, 'x');
            const int32_t n = run(longText, 0x10000);
            GA2T_CHECK(n == 0x200 && bytesAre(std::string(0x200, 'x')));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56TextBytes);

    // ------------------------------------------------------------------------------------------------ C04189
    int runW56CountRecords()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kText = 0x00C40000u;
        auto count = [&](const std::string &text, bool nullPtr = false) {
            installArena();
            beginCtx();
            seedCtype();
            strtodenv::seedDivisionTables();
            std::memcpy(mem(kText), text.c_str(), text.size() + 1);
            ::t36test::RuntimeScope scope(*::ga2::g_env.ctx);
            return Game_CountScriptRecords_C04189(gptr<char>(nullPtr ? 0u : kText));
        };
        GA2T_CHECK(count("", true) == 0);
        GA2T_CHECK(count("") == 0);
        GA2T_CHECK(count("abc 7 L 300 5") == 1);
        GA2T_CHECK(count("abc 7 L 300 5\r\n") == 1);
        GA2T_CHECK(count("a 1 L 2 3\r\nb 2 C 3 4\nc 3 R 4 5\r\n\r\n\n  d 4 L 5 6 \n\r\n") == 4);
        // lines that do not parse are not counted; an empty line, a comment, a bad mode letter, a missing number
        // (with no record the mode letter is not examined: any second token counts)
        GA2T_CHECK(count("a 1 X 2 3\r\nb 1 L 2 3") == 2);
        GA2T_CHECK(count("a 1 X\r\nb 1 L 2 3") == 1);
        GA2T_CHECK(count("; comment\nabc 1 L 2 3\n\n\nabc 1 L\nabc 2 C 3 4") == 2);
        GA2T_CHECK(count("\r\n\r\n") == 0);
        GA2T_CHECK(count("\n\r\n\rx 1 L 2 3") == 1); // LF CR LF CR are all skipped as one run
        // the first section header stops the count (its own line and everything after are not read)
        GA2T_CHECK(count("x 1 L 1 1\r\n[sec]\r\ny 2 L 2 2") == 1);
        GA2T_CHECK(count("[sec]\nx 1 L 1 1") == 0);
        GA2T_CHECK(count("x 1 L 1 1\ny 1 L 1 1\n  \t[ a b ]\nz 1 L 1 1") == 2);
        GA2T_CHECK(count("x 1 L 1 1\ny 1 L 1 1\n[unterminated\nz 1 L 1 1") == 3); // no closing bracket: not a section
        // a Shift-JIS name (bytes >= 0x80 are negative chars)
        GA2T_CHECK(count("\x82\xa0 1 L 2 3\r\n\x82\xa2 4 R 5 6") == 2);
        // a text with a line end only at the very end and an unterminated last line
        GA2T_CHECK(count("a 1 L 2 3\nb 2 L 3 4\nc 3 L 4") == 3);
        GA2T_CHECK(count("a 1 L 2 3\nb 2 L 3 4\nc 3 L") == 2);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56CountRecords);

    // ------------------------------------------------------------------------------------------------ C04108
    int runW56TokenNode()
    {
        CtxGuard guard;
        const int before = counters().failures;
        constexpr uint32_t kText = 0x00C40000u, kCursor = 0x00C41000u, kOut = 0x00C41100u, kStrs = 0x00C42000u, kBlock = 0x00D00000u;
        struct Entry
        {
            const char *str;
            uint32_t len;
        };
        // table: string of each entry in guest memory, then {pointer, length}
        auto run = [&](const std::string &text, uint32_t start, const Entry (&table)[6], int &ret, uint32_t &cursorAfter, uint32_t &outAfter) {
            installArena();
            beginCtx();
            seedCtype();
            strtodenv::seedDivisionTables();
            ::t36test::seedHeap(kData_Heap_Default, kBlock, 0x400u);
            uint32_t at = kStrs;
            for (int i = 0; i < 6; ++i)
            {
                std::memcpy(mem(at), table[i].str, std::strlen(table[i].str) + 1);
                W32(kData_StrTable_C04108 + 8 * i, at);
                W32(kData_StrTable_C04108 + 8 * i + 4, table[i].len);
                at += 0x20;
            }
            std::memset(mem(kText), 0, 0x100);
            std::memcpy(mem(kText), text.c_str(), text.size() + 1);
            W32(kCursor, start);
            W32(kOut, 0x55AA55AAu);
            ::t36test::RuntimeScope scope(*::ga2::g_env.ctx);
            ret = Game_ParseTokenNode_C04108(0xDEADBEEF12345678ull, gptr<char>(kText), gptr<int32_t>(kCursor), gptr<uint32_t>(kOut));
            cursorAfter = R32(kCursor);
            outAfter = R32(kOut);
        };
        const Entry table[6] = {{"LT", 2}, {"GE", 2}, {"=", 1}, {"<>", 2}, {"abc", 3}, {"xyz", 1}};
        int ret = 0;
        uint32_t cur = 0, out = 0;
        auto node = [&](uint32_t kind, uint32_t a, uint32_t idx, uint32_t b) {
            return out != 0x55AA55AAu && R32(out) == kind && R32(out + 4) == a && R32(out + 8) == idx && R32(out + 0xC) == b;
        };
        run("f12LT34", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 7 && node(1, 12, 0, 34) && out >= kBlock && out < kBlock + 0x400);
        run("v5GE-7", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 6 && node(0, 5, 1, 0xFFFFFFF9u));
        // string indices 2..5 (the entry 5 compares one character of "xyz": "x" is enough)
        run("f1=2", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 4 && node(1, 1, 2, 2));
        run("v300<>9", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 7 && node(0, 300, 3, 9));
        run("f0abc77", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 7 && node(1, 0, 4, 77));
        run("v8x99", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 5 && node(0, 8, 5, 99));
        // only the low 32 bits of the numbers are kept
        run("f4294967299LT4294967297", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 23 && node(1, 3, 0, 1));
        run("v4294967295GE2147483648", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && node(0, 0xFFFFFFFFu, 1, 0x80000000u));
        // the cursor starts in the middle of the text; the blanks the number scanner skips
        run("xx f1ab2", 3, table, ret, cur, out);
        GA2T_CHECK(ret == 0 && cur == 3 && out == 0x55AA55AAu); // "ab" is not in the table
        run("zz f 12LT 34", 3, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 12 && node(1, 12, 0, 34));
        // the first matching entry wins, also when a later one would match
        const Entry dup[6] = {{"no", 2}, {"GE", 2}, {"GEx", 2}, {"G", 1}, {"LT", 2}, {"zz", 2}};
        run("v1GEx3", 0, dup, ret, cur, out);
        GA2T_CHECK(ret == 0 && cur == 0 && out == 0x55AA55AAu); // "GE" matches (entry 1) but "x3" has no digits: refused
        run("v1GE3", 0, dup, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 5 && node(0, 1, 1, 3));
        // a length of 0 matches at once (strncmp of 0 bytes) and advances by 0
        const Entry zero[6] = {{"LT", 2}, {"GE", 2}, {"qq", 0}, {"<>", 2}, {"abc", 3}, {"xyz", 1}};
        run("f7 9", 0, zero, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 4 && node(1, 7, 2, 9));
        // refusals: nothing written to the out word or the cursor
        const char *bad[] = {"g12LT34", "12LT34", "", "f", "fLT34", "f12", "f12ZZ34", "f12LT", "f12LTx", "v12GE ", "F12LT34", "f-LT3"};
        for (const char *b : bad)
        {
            run(b, 0, table, ret, cur, out);
            GA2T_CHECK(ret == 0 && cur == 0 && out == 0x55AA55AAu);
        }
        // a negative / large first number is still a number: "f-1LT2" -> 0xFFFFFFFF
        run("f-1LT2", 0, table, ret, cur, out);
        GA2T_CHECK(ret == 1 && cur == 6 && node(1, 0xFFFFFFFFu, 0, 2));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW56TokenNode);
} // namespace tests
GA2_END_DISC_NS
