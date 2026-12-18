// Art-free tests of the wave t87 natives (compiled once per disc): the random direction wrapper C01720, the sorted node holder
// C04177, the table entry fetch C04320, the scene object sweep C01696, the timed transition setter C04199, _dualPrimeVector C05290
// and _copyAddRefImage C05309 (src/game/w_t87_game.cpp, src/common/w_t87_common.cpp, src/sdk/w_t87_sce.cpp). Expected values are
// worked out from the instruction listings (dossiers) with different arithmetic from the natives; callees that do real work run for
// real on the same memory image (the wrappers are checked against the listing's own call, made by hand).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t87.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_t36_support.h"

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
        struct CtxGuard87
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard87()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        uint32_t FB(float f) { return ::ga2::bitsOfFloat(f); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        R5900Context &begin87()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000));
            return c;
        }
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ---------------------------------------------------------------------------------------------------- C01720
    namespace
    {
        // The generator words of tests/w_t35_e_tests.cpp (consumed in order, the index word starts at -1).
        constexpr uint32_t kWords87[13] = {60, 0, 0, 2, 0, 0, 60, 2, 80, 2, 100, 0, 140};
    }
    int runW87RandomDirectionFromLink()
    {
        CtxGuard87 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 0x224u, kLimit = 0x228u, kSecond = 0x2ecu, kState = 0x14u, kScaleOff = 0x7c0u, kLink = 0x360u,
                           kDecoyLink = 0x340u;
#else
        constexpr uint32_t kCount = 0x218u, kLimit = 0x21cu, kSecond = 0x2d8u, kState = 0xAu, kScaleOff = 0x6e0u, kLink = 0x340u,
                           kDecoyLink = 0x360u;
#endif
        constexpr uint32_t A = 0x00180000u, B = 0x00181000u, Decoy = 0x00183000u, Out = 0x00182000u;
        auto prepare = [&](int variant) {
            begin87();
            W32(kData_RandomIndex, 0xffffffffu);
            for (uint32_t i = 0; i < 13; ++i)
                W32(kData_RandomState + 4u * i, kWords87[i]);
            WF(A + 0x190, 1000.0f);
            WF(A + 0x194, 0.0f);
            WF(A + 0x198, 0.0f);
            WF(A + 0x19c, 5.0f);
            WF(B + 0x190, 0.0f);
            WF(B + 0x194, 0.0f);
            WF(B + 0x198, 0.0f);
            WF(B + 0x19c, 2.0f);
            W32(A + kCount, 10u);
            W32(A + kLimit, 10u);
            W32(A + kSecond, 5u);
            W32(B + 0x16c, kState);
            WF(B + kScaleOff, 8.0f);
            // a decoy object with another scale: reached only through the wrong link word
            std::memcpy(mem(Decoy), mem(B), 0x1000);
            WF(Decoy + kScaleOff, 4.0f);
            W32(A + kLink, B);
            W32(A + kDecoyLink, variant ? Decoy : 0u);
            W32(Out + 12, 0x12345678u);
        };
        for (const int32_t bias : {20, 64, 65, 70, -100})
            for (const int variant : {0, 1})
            {
                prepare(variant);
                Game_RandomDirectionFromLink_C01720(0xdeadbeefu, gptr<void>(Out), gptr<void>(A), bias);
                const auto got = snap(0x00100000u, 0x90000u);
                // the listing's call: Game_RandomDirection_C01673(a0, a1, a2, word [a2 + link], a3 as the fifth argument)
                prepare(variant);
                Game_RandomDirection_C01673(0xdeadbeefu, gptr<void>(Out), gptr<void>(A), gptr<void>(R32(A + kLink)), bias);
                GA2T_CHECK(snap(0x00100000u, 0x90000u) == got);
                GA2T_CHECK(R32(Out + 12) == 0u); // the output was written (the w lane is cleared by the callee)
                GA2T_CHECK(R32(kData_RandomIndex) == 12u);
            }
        // the scale of the object behind the link word reaches the output: 8 * (1.5 or 0.5) times the unit vector
        prepare(1);
        Game_RandomDirectionFromLink_C01720(0u, gptr<void>(Out), gptr<void>(A), 20);
        const float a = *reinterpret_cast<float *>(mem(Out + 4));
        prepare(1);
        W32(A + kLink, Decoy);
        Game_RandomDirectionFromLink_C01720(0u, gptr<void>(Out), gptr<void>(A), 20);
        const float b = *reinterpret_cast<float *>(mem(Out + 4));
        GA2T_CHECK(a == 2.0f * b); // 8.0 versus 4.0
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87RandomDirectionFromLink);
#endif

    // ---------------------------------------------------------------------------------------------------- C04177
    int runW87InitSortedNodeHolder()
    {
        CtxGuard87 guard;
        const int before = counters().failures;
        // the lui / addiu pair of C04179's listing (zettai 0x29 : 0x7168, mugen-1 and eigou-2 0x2b : 0x3620 / 0x46a0, mugen-2 0x2a :
        // -0x7388, eigou-1 0x2c : 0x1690)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag = (0x29u << 16) + 0x7168u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTag = (0x2Bu << 16) + 0x3620u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag = (0x2Au << 16) - 0x7388u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTag = (0x2Cu << 16) + 0x1690u;
#else
        constexpr uint32_t kTag = (0x2Bu << 16) + 0x46A0u;
#endif
        constexpr uint32_t kSelf = 0x00c70000u, kHead = 0x00c71000u, kBlockA = 0x00c72000u, kBlockB = 0x00c73000u;
        const uint32_t pool = kData_FixedPool_2b6690;
        for (const uint32_t key : {0u, 5u, 0x80000000u, 0xFFFFFFFFu})
            for (const uint32_t head : {kHead, 0x00c74000u})
            {
                begin87();
                std::memset(mem(kSelf), 0x31, 0x40);
                std::memset(mem(0x00c74000u), 0, 0x10);
                W32(0x00c74000u, 0x00c74000u);
                W32(0x00c74000u + 4, 0x00c74000u);
                W32(kHead, kHead);
                W32(kHead + 4, kHead);
                for (uint32_t o = 0; o < 0x80; o += 4)
                {
                    W32(kBlockA + o, 0xCCCCCCCCu);
                    W32(kBlockB + o, 0xCCCCCCCCu);
                }
                W32(pool + 0xC, 2u);
                W32(pool + 0x10, kBlockA);
                W32(kBlockA, kBlockB);
                W32(kBlockB, 0u);
                // the holder is passed the list head, the key goes to the sorted attach
                Game_InitSortedNodeHolder_C04177(gptr<void>(kSelf), head, key);
                GA2T_CHECK(R32(kSelf + 0x10) == head && R32(kSelf + 4) == 0xFFFFFFFFu && R32(kSelf + 0) == 0u);
                // the attach: the node is the first block of the pool, holds the tag, self and the key, and is the head list's member
                GA2T_CHECK(R32(kSelf + 0x14) == kBlockA);
                GA2T_CHECK(R32(kBlockA + 0x78) == kTag && R32(kBlockA + 0x7C) == kSelf && R32(kBlockA + 0xC) == key);
                GA2T_CHECK(R32(head) == kBlockA && R32(head + 4) == kBlockA && R32(kBlockA) == head && R32(kBlockA + 4) == head);
                for (uint32_t o = 0x18; o < 0x40; ++o)
                    GA2T_CHECK(*mem(kSelf + o) == 0x31);
                for (uint32_t o = 8; o < 0x10; ++o)
                    GA2T_CHECK(*mem(kSelf + o) == 0x31);
                // an empty pool: the node word is 0 and the other words are still initialised
                W32(pool + 0xC, 0u);
                W32(pool + 0x10, 0u);
                Game_InitSortedNodeHolder_C04177(gptr<void>(kSelf), head, key);
                GA2T_CHECK(R32(kSelf + 0x14) == 0u && R32(kSelf + 0x10) == head && R32(kSelf + 4) == 0xFFFFFFFFu);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87InitSortedNodeHolder);

    // ---------------------------------------------------------------------------------------------------- C04320
    namespace
    {
        constexpr uint32_t kFormatTables87[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter87 = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit87 = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
        std::vector<uint32_t> g_chars87;
        std::vector<uint32_t> g_status87;

        // The output callback of the formatter: records the character (a2) and the interrupt state, returns 1.
        void captureEmit87(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_chars87.push_back(static_cast<uint32_t>(::t36test::get(*ctx, 6u)) & 0xffu);
            g_status87.push_back(ctx->cop0_status);
            ::t36test::set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(::t36test::get(*ctx, 31u));
        }

        // The formatter's dispatch table of the t80 tests: the conversions the messages use.
        void seedFormatTable87()
        {
            const uint32_t base = kFormatTables87[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                ::t36test::put32(base + index * 4u, kFormatter87 + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    ::t36test::put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter87 + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }
    }
    int runW87FetchTableEntry()
    {
        CtxGuard87 guard;
        const int before = counters().failures;
        constexpr uint32_t kTable = 0x00b40000u, kOut = 0x00b41000u, kStack = 0x01fc0000u;
        struct Case
        {
            uint32_t count;
            uint64_t index;
            bool ok;
        };
        const Case cases[] = {
            {3u, 0u, true},  {3u, 1u, true},  {3u, 2u, true},  {3u, 3u, false}, {3u, 4u, false}, {0u, 0u, false},
            {1u, 0u, true},  {5u, 0xFFFFFFFFull, false},       // an index above the count as an unsigned register
            {0xFFFFFFFFu, 0xFFFFFFFDull, true},   // the count is sign-extended: -1 is above every 32 bit index ...
            {0xFFFFFFFFu, 0xFFFFFFFFFFFFFFFEull, true},        // ... and below 0xffff...ffff (1 below the sign-extended count)
            {0xFFFFFFFFu, 0xFFFFFFFFFFFFFFFFull, false},
            {0x80000000u, 0x80000000ull, true},      // sign-extended count 0xffffffff80000000: a 32 bit index is below it
            {4u, 0x100000002ull, false},             // upper bits set: the whole register is above the count (the low word is 2)
            {4u, 0x0000000100000000ull, false},
            {0x80000000u, 2ull, true},
        };
        for (const Case &c : cases)
        {
            R5900Context &ctx = begin87();
            ::t36test::RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                continue;
            auto &runtime = scope.runtime;
            const auto previous = [&](uint32_t address) {
                return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
            };
            const auto oldFormatter = previous(kFormatter87), oldEmit = previous(kEmit87), oldProbe = previous(kFormatter87 + 0x59cu);
            GA2T_CHECK(runtime.registerFunction(kFormatter87 + 0x59cu, &captureEmit87));
            GA2T_CHECK(runtime.registerFunction(kFormatter87, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
            GA2T_CHECK(runtime.registerFunction(kEmit87, &captureEmit87));
            g_chars87.clear();
            g_status87.clear();
            seedFormatTable87();
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ::t36test::set(ctx, reg, 0x4b5a690000000000ull + reg);
            ::t36test::set(ctx, 29u, kStack);
            ::t36test::set(ctx, 31u, 0x00401230u);
            ctx.pc = 0x00400100u; // not an entry: C++ calls
            std::memset(mem(kStack - 0x400u), 0xa5, 0x800);
            std::memcpy(mem(kData_Str_2e71b8), "bad index", 10);
            std::memcpy(mem(kData_Str_2e7188), "count %d", 9);
            std::memset(mem(kTable), 0xEE, 0x200);
            std::memset(mem(kOut), 0x77, 0x40);
            W32(kTable + 0, 0x11111111u);
            W32(kTable + 4, 0x22222222u);
            W32(kTable + 8, c.count);
            for (uint32_t e = 0; e < 6; ++e)
                for (uint32_t w = 0; w < 4; ++w)
                    W32(kTable + 0xC + 0x10 * e + 4 * w, 0xA0000000u + 0x100u * e + w);
            const uint32_t index32 = static_cast<uint32_t>(c.index);
            // a 32 bit entry address: the table pointer plus 0xc plus the low word times 16
            const uint32_t entry = kTable + 0xCu + (index32 << 4);
            if (c.ok)
            {
                // an entry outside the seeded six: make it readable and distinct
                for (uint32_t w = 0; w < 4; ++w)
                    W32(entry + 4 * w, 0xB0000000u + w * 0x11u + index32);
            }
            const auto beforeTable = snap(kTable, 0x200);
            const int32_t result = Common_FetchTableEntry_C04320(gptr<void>(kTable), gptr<void>(kOut), c.index);
            GA2T_CHECK(snap(kTable, 0x200) == beforeTable || !c.ok);
            // the header words are copied in both cases
            GA2T_CHECK(R32(kOut + 0) == 0x11111111u && R32(kOut + 4) == 0x22222222u && R32(kOut + 8) == c.count);
            if (c.ok)
            {
                GA2T_CHECK(result == 0);
                GA2T_CHECK(R32(kOut + 0x10) == R32(entry + 0) && R32(kOut + 0xC) == R32(entry + 4));
                GA2T_CHECK(R32(kOut + 0x14) == R32(entry + 8) && R32(kOut + 0x18) == R32(entry + 12));
                GA2T_CHECK(R32(kOut + 0x10) == 0xB0000000u + index32 && R32(kOut + 0xC) == 0xB0000011u + index32);
                for (uint32_t o = 0x1C; o < 0x40; ++o)
                    GA2T_CHECK(*mem(kOut + o) == 0x77);
                GA2T_CHECK(g_chars87.empty());
            }
            else
            {
                GA2T_CHECK(result == -1);
                for (uint32_t o = 0xC; o < 0x40; ++o)
                    GA2T_CHECK(*mem(kOut + o) == 0x77);
                // two diagnostics: the first message, then the second with the count word of out + 8 (as a signed 32 bit value)
                std::string want = "bad index";
                std::vector<uint32_t> chars;
                for (const char ch : want)
                    chars.push_back(static_cast<uint8_t>(ch));
                chars.push_back(0u);
                const std::string second = "count " + std::to_string(static_cast<int32_t>(c.count));
                for (const char ch : second)
                    chars.push_back(static_cast<uint8_t>(ch));
                chars.push_back(0u);
                GA2T_CHECK(g_chars87 == chars);
                GA2T_CHECK(::t36test::get(ctx, 29u) == kStack);
            }
            GA2T_CHECK(runtime.registerFunction(kFormatter87, oldFormatter));
            GA2T_CHECK(runtime.registerFunction(kEmit87, oldEmit));
            GA2T_CHECK(runtime.registerFunction(kFormatter87 + 0x59cu, oldProbe));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87FetchTableEntry);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ---------------------------------------------------------------------------------------------------- C01696
    int runW87ResetEligibleSceneObjects()
    {
        CtxGuard87 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLast = 13u, kOffA = 0x3ECu, kOffB = 0x208u, kOffC = 0x398u;
        constexpr uint8_t kFill = 0x44;
#else
        constexpr uint32_t kLast = 7u, kOffA = 0x3BCu, kOffB = 0x204u, kOffC = 0x378u;
        constexpr uint8_t kFill = 0x6B;
#endif
        constexpr uint32_t kGame = 0x00b00000u, kObjects = 0x00b10000u, kSpan = 0x800u;
        auto object = [&](uint32_t slot) { return kObjects + 0x1000u * slot; };
        struct Combo
        {
            uint32_t a, b, c, d; // words +kOffA, +kOffB, +0x174, +kOffC
        };
        auto eligible = [&](const Combo &k) { return k.a != 0u && static_cast<int32_t>(k.b) > 0 && k.c == 0u && k.d == 0u; };
        auto run = [&](const std::vector<Combo> &combos, uint32_t nullSlot, uint32_t phase, float x, float z) {
            begin87();
            std::memset(mem(kGame), 0x5C, 0x300);
            W32(kData_GamePtr_2cca6c, kGame);
            for (uint32_t slot = 0; slot <= kLast + 2; ++slot)
            {
                const Combo &k = combos[slot % combos.size()];
                std::memset(mem(object(slot)), kFill, kSpan);
                W32(object(slot) + kOffA, k.a);
                W32(object(slot) + kOffB, k.b);
                W32(object(slot) + 0x174, k.c);
                W32(object(slot) + kOffC, k.d);
                WF(object(slot) + 0x194, 1.5f + static_cast<float>(slot));
                W32(kGame + 0x178 + 4 * slot, slot == nullSlot ? 0u : object(slot));
            }
            std::vector<std::vector<uint8_t>> start;
            for (uint32_t slot = 0; slot <= kLast + 2; ++slot)
                start.push_back(snap(object(slot), kSpan));
            Game_ResetEligibleSceneObjects_C01696(0xdeadbeefu, phase, x, z);
            for (uint32_t slot = 0; slot <= kLast + 2; ++slot)
            {
                const Combo &k = combos[slot % combos.size()];
                const bool visited = slot >= 1 && slot <= kLast && slot != nullSlot;
                if (!(visited && eligible(k)))
                {
                    GA2T_CHECK(snap(object(slot), kSpan) == start[slot]);
                    continue;
                }
                // the listing's reset: the phase, x, the object's own float +0x194 and z
                auto expected = start[slot];
                auto set32 = [&](uint32_t off, uint32_t v) { std::memcpy(&expected[off], &v, 4); };
                const float y = 1.5f + static_cast<float>(slot);
#if GA2_DISC_IS(EIGOU_1)
                // C02172: +0x35c phase, +0x370 .. +0x378 x, y, z; zeros at +0x720 +0x240 +0x36c +0x360; +0x368 = the object; the step
                // sets +0x354 to 1 for phase 1
                set32(0x35C, phase);
                set32(0x370, FB(x));
                set32(0x374, FB(y));
                set32(0x378, FB(z));
                for (const uint32_t o : {0x720u, 0x240u, 0x36Cu, 0x360u})
                    set32(o, 0u);
                set32(0x368, object(slot));
                if (phase == 1u)
                    set32(0x354, 1u);
#else
                // C07300: +0x33c phase, +0x350 .. +0x358 x, y, z; zeros at +0x648 +0x234 +0x348 +0x340; the step sets +0x334 to 1 for phase 1
                set32(0x33C, phase);
                set32(0x350, FB(x));
                set32(0x354, FB(y));
                set32(0x358, FB(z));
                for (const uint32_t o : {0x648u, 0x234u, 0x348u, 0x340u})
                    set32(o, 0u);
                if (phase == 1u)
                    set32(0x334, 1u);
#endif
                GA2T_CHECK(snap(object(slot), kSpan) == expected);
            }
        };
        const uint32_t as[] = {0u, 1u, 0xFFFFFFFFu};
        const uint32_t bs[] = {0xFFFFFFFBu, 0u, 1u, 0x7FFFFFFFu, 0x80000000u};
        const uint32_t cs[] = {0u, 1u};
        const uint32_t ds[] = {0u, 1u, 0x80000000u};
        std::vector<Combo> all;
        for (const uint32_t a : as)
            for (const uint32_t b : bs)
                for (const uint32_t c : cs)
                    for (const uint32_t d : ds)
                        all.push_back({a, b, c, d});
        for (const Combo &k : all)
            run({k}, 0xFFFFFFFFu, 7u, 2.5f, -3.0f);
        // different objects in the slots, a null slot, the phase 1 step
        run(all, 0xFFFFFFFFu, 7u, 2.5f, -3.0f);
        for (const uint32_t phase : {0u, 1u, 0x80000001u})
            for (uint32_t nullSlot : {0xFFFFFFFFu, 1u, 3u, kLast})
                run({{1u, 5u, 0u, 0u}}, nullSlot, phase, -0.0f, 100.25f);
        // slot 0 and the slot after the last one are eligible but never touched (checked by the unchanged images above); the game
        // object itself is read again in every pass, so a different object table in the pointer word is used as it is
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87ResetEligibleSceneObjects);
#endif

    // ---------------------------------------------------------------------------------------------------- C04199
    int runW87StartTimedTransition()
    {
        CtxGuard87 guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kVec = 0x00820000u;
        // the element vectors behind the table entries 0 .. 3 (byte +0x24 plus signed halfword +0x28 over 0x2a byte elements)
        struct Elem { uint8_t byte; int16_t half; };
        const std::vector<Elem> vectors[4] = {{}, {{5, 10}}, {{1, 1}, {7, 4}, {0, 30}}, {{0, -1}, {200, -200}}};
        float extents[4];
        for (unsigned e = 0; e < 4; ++e)
        {
            int32_t best = 0;
            for (const Elem &el : vectors[e])
                if (static_cast<int32_t>(el.byte) + el.half > best)
                    best = static_cast<int32_t>(el.byte) + el.half;
            extents[e] = static_cast<float>(best);
        }
        struct State
        {
            float dividend, divisor; // the words +0x34 and +0x38 of the record, which the copy moves to +0x14 and +0x18
        };
        const State states[] = {{0.5f, 2.0f}, {3.0f, 0.0f}, {1.0f, -1.0f}, {0.0f, 4.0f}, {4.0f, 4.0f}, {-1.5f, 0.25f}};
        const float times[] = {1.5f, 0.0f, -2.0f, -0.0f, 0.001f};
        const float leads[] = {2.0f, 0.0f, -1.0f, 0.5f};
        const float bases[] = {10.5f, -3.25f};
        const uint64_t indices[] = {0ull, 1ull, 2ull, 3ull, 0xFFFFFFFFFFFFFFFFull, 0xFFFFFFFF00000003ull, 0x100000002ull,
                                    0x80000001ull, 0x7FFFFFFFFFFFFFFFull, 0x8000000000000000ull, 0xFFFFFFFF80000000ull};
        begin87();
        for (const State &st : states)
            for (const float time : times)
                for (const float lead : leads)
                    for (const float base : bases)
                        for (const uint64_t index : indices)
                        {
                            uint32_t seed = 0x1234567u + static_cast<uint32_t>(index) * 31u;
                            for (uint32_t o = 0; o < 0x60; o += 4)
                            {
                                seed = seed * 1664525u + 1013904223u;
                                W32(kSelf + o, seed);
                            }
                            W32(kSelf + 4, kTable);
                            WF(kSelf + 0x34, st.dividend);
                            WF(kSelf + 0x38, st.divisor);
                            for (uint32_t e = 0; e < 4; ++e)
                            {
                                const uint32_t begin = kVec + 0x1000u * e;
                                W32(kTable + 0x10 * e + 4, begin);
                                W32(kTable + 0x10 * e + 8, begin + 0x2Au * static_cast<uint32_t>(vectors[e].size()));
                                for (uint32_t k = 0; k < vectors[e].size(); ++k)
                                {
                                    std::memset(mem(begin + 0x2Au * k), 0x5A, 0x2A);
                                    *mem(begin + 0x2Au * k + 0x24) = vectors[e][k].byte;
                                    W16(begin + 0x2Au * k + 0x28, static_cast<uint16_t>(vectors[e][k].half));
                                }
                            }
                            // the model, from the listing
                            std::vector<uint8_t> want = snap(kSelf, 0x60);
                            auto put = [&](uint32_t off, uint32_t v) { std::memcpy(&want[off], &v, 4); };
                            auto getF = [&](uint32_t off) { float f; std::memcpy(&f, &want[off], 4); return f; };
                            const uint32_t low = static_cast<uint32_t>(index);
                            if (time <= 0.0f)
                            {
                                put(0x34, 0u);
                                put(0x30, low);
                                put(0x38, 0u);
                                put(0x4C, 0u);
                                put(0x10, 0xFFFFFFFFu);
                            }
                            else
                            {
                                std::vector<uint8_t> moved(want.begin() + 0x30, want.begin() + 0x50);
                                std::copy(moved.begin(), moved.end(), want.begin() + 0x10);
                                float ratio = 1.0f;
                                if (0.0f < getF(0x18))
                                    ratio = getF(0x14) / getF(0x18);
                                put(0x30, low);
                                put(0x34, 0u);
                                put(0x38, FB(time));
                                put(0x18, FB(time));
                                put(0x4C, 0u);
                                put(0x14, FB((1.0f - ratio) * time));
                            }
                            const bool negative = static_cast<int64_t>(index) < 0;
                            if (!negative && 0.0f < lead)
                            {
                                const uint32_t entryAddress = kTable + (low << 4);
                                float extent = 0.0f;
                                if (entryAddress >= kTable && entryAddress < kTable + 0x40u)
                                    extent = extents[(entryAddress - kTable) >> 4];
                                put(0x40, 0u);
                                put(0x44, FB(lead));
                                put(0x3C, FB(base));
                                put(0x48, FB(extent + base));
                            }
                            else
                            {
                                put(0x3C, FB(base));
                                put(0x44, 0u);
                                put(0x48, 0u);
                                put(0x40, 0u);
                            }
                            Game_StartTimedTransition_C04199(time, lead, base, gptr<void>(kSelf), static_cast<int64_t>(index));
                            const auto got = snap(kSelf, 0x60);
                            GA2T_CHECK(got == want);
                            if (got != want)
                                return counters().failures - before;
                        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87StartTimedTransition);

    // ---------------------------------------------------------------------------------------------------- C05290
    int runW87DualPrimeVector()
    {
        CtxGuard87 guard;
        const int before = counters().failures;
        constexpr uint32_t kObj = 0x00b50000u, kOut = 0x00b51000u, kIn = 0x00b52000u;
        // the rounding of the listing worked out with floor division on 64 bit values and a 32 bit wrap before the shift
        auto wrap32 = [](int64_t v) { return static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(v) & 0xFFFFFFFFull)); };
        auto floorHalf = [](int32_t v) { return v >= 0 ? v / 2 : -((-static_cast<int64_t>(v) + 1) / 2); };
        auto up = [&](int64_t v) { return static_cast<uint32_t>(floorHalf(wrap32(static_cast<int64_t>(wrap32(v)) + (v > 0 ? 1 : 0)))); };
        auto three = [&](int64_t v) { return static_cast<uint32_t>(floorHalf(wrap32(3 * static_cast<int64_t>(wrap32(v)) + (v > 0 ? 1 : 0)))); };
        const int64_t extents[] = {0, 1, 2, 3, 4, 5, -1, -2, -3, 0x7FFFFFFF, 0x60000000, -0x7FFFFFFF - 1, 0x100000001ll, 0x100000000ll,
                                   static_cast<int64_t>(0xFFFFFFFF00000005ull), static_cast<int64_t>(0xFFFFFFFF80000001ull), 0x55555555};
        const uint32_t words[] = {0u, 7u, 0xFFFFFFF0u, 0x7FFFFFFFu, 0x80000000u};
        begin87();
        for (const uint32_t mode : {0u, 1u, 2u, 3u, 4u, 0x80000003u})
            for (const uint32_t flag : {0u, 1u, 0x80000000u})
                for (const int64_t a3 : extents)
                    for (const int64_t t0 : extents)
                        for (const uint32_t x : words)
                            for (const uint32_t y : {0u, 9u, 0xFFFFFFFFu})
                                for (const bool alias : {false, true})
                                {
                                    std::memset(mem(kObj), 0x33, 0x200);
                                    std::memset(mem(kOut), 0x77, 0x20);
                                    std::memset(mem(kIn), 0x55, 0x20);
                                    W32(kObj + 0x184, mode);
                                    W32(kObj + 0x188, flag);
                                    const uint32_t inAddr = alias ? kOut : kIn;
                                    W32(inAddr + 0, x);
                                    W32(inAddr + 4, y);
                                    // the model: the reads of the input words happen where the listing reads them, so with the
                                    // output aliasing the input a word written earlier is read back
                                    uint32_t inWords[2] = {x, y};
                                    // a small memory image of the aliasing pair (out words at kOut, input words at the same place)
                                    uint32_t image[4] = {x, y, 0x77777777u, 0x77777777u};
                                    uint32_t separate[4] = {0x77777777u, 0x77777777u, 0x77777777u, 0x77777777u};
                                    uint32_t *outp = alias ? image : separate;
                                    const uint32_t *inp = alias ? image : inWords;
                                    if (mode != 3u)
                                    {
                                        outp[0] = up(a3) + inp[0];
                                        const uint32_t yy = up(t0) + inp[1];
                                        outp[1] = yy;
                                        outp[1] = mode != 1u ? yy + 1u : yy - 1u;
                                    }
                                    else if (flag == 0u)
                                    {
                                        outp[0] = three(a3) + inp[0];
                                        outp[1] = three(t0) + inp[1] - 1u;
                                        outp[2] = up(a3) + inp[0];
                                        outp[3] = up(t0) + inp[1] + 1u;
                                    }
                                    else
                                    {
                                        outp[0] = up(a3) + inp[0];
                                        outp[1] = up(t0) + inp[1] - 1u;
                                        outp[2] = three(a3) + inp[0];
                                        outp[3] = three(t0) + inp[1] + 1u;
                                    }
                                    _dualPrimeVector(gptr<void>(kObj), gptr<void>(kOut), gptr<void>(inAddr), a3, t0);
                                    bool same = true;
                                    for (unsigned k = 0; k < 4; ++k)
                                        same = same && R32(kOut + 4 * k) == outp[k];
                                    GA2T_CHECK(same);
                                    if (!same)
                                        return counters().failures - before;
                                    for (uint32_t o = 0x10; o < 0x20; ++o)
                                        GA2T_CHECK(*mem(kOut + o) == 0x77);
                                    GA2T_CHECK(R32(kObj + 0x184) == mode && R32(kObj + 0x188) == flag);
                                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87DualPrimeVector);

    // ---------------------------------------------------------------------------------------------------- C05309
    int runW87CopyAddRefImage()
    {
        CtxGuard87 guard;
        const int before = counters().failures;
        // the limit quadword's address: the lui / addiu pair of each listing
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kLimit = (0x25u << 16) + 0x6280u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kLimit = (0x27u << 16) - 0x180u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kLimit = (0x25u << 16) + 0x7D30u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLimit = (0x28u << 16) - 0x3400u;
#else
        constexpr uint32_t kLimit = (0x27u << 16) + 0xEF0u;
#endif
        constexpr uint32_t kA = 0x00b60000u, kB = 0x00b62000u, kDst = 0x00b64000u;
        const int16_t limits[][8] = {{255, 255, 255, 255, 255, 255, 255, 255},
                                     {255, 100, 0, -5, 32767, -32768, 1, 200},
                                     {0x1FF, 0x80, 0x7F, 0x100, 0x1234, -1, 0, 255}};
        for (const auto &limit : limits)
            for (unsigned layout = 0; layout < 6; ++layout)
            {
                begin87();
                // the pseudo-random halfwords: small values, negatives and values that wrap when added
                uint32_t seed = 0x9E3779B9u + layout;
                auto draw = [&]() {
                    seed = seed * 1664525u + 1013904223u;
                    return static_cast<uint16_t>(seed >> 8);
                };
                for (uint32_t o = 0; o < 0x400; o += 2)
                {
                    uint16_t va = draw(), vb = draw();
                    if ((o & 6) == 0)
                    {
                        va = static_cast<uint16_t>(va % 300u);
                        vb = static_cast<uint16_t>(static_cast<int16_t>(vb % 200u) - 50);
                    }
                    W16(kA + o, va);
                    W16(kB + o, vb);
                }
                std::memcpy(mem(kLimit), limit, 16);
                std::memset(mem(kDst), 0xCC, 0x400);
                // layouts 0..2: separate; 3: in place over the first source; 4: the destination ahead of the sources (overlap); 5: unaligned
                // source addresses (lq ignores the low four bits)
                uint32_t dst = kDst, a1 = kA, a2 = kB;
                if (layout == 3)
                    dst = kA;
                if (layout == 4)
                    dst = kA + 0x100u;
                if (layout == 5)
                {
                    a1 = kA + 5u;
                    a2 = kB + 0xBu;
                    dst = kDst + 3u;
                }
                // the model: the same 6 passes on a byte copy of the whole region, reading the current contents in every pass
                std::vector<uint8_t> image = snap(0x00b60000u, 0x6000);
                auto at = [&](uint32_t address) -> uint8_t * { return &image[(address & ~15u) - 0x00b60000u]; };
                uint32_t pd = dst, p1 = a1, p2 = a2;
                for (unsigned pass = 0; pass < 6; ++pass)
                {
                    uint8_t t[8][16];
                    for (unsigned k = 0; k < 8; ++k)
                        for (unsigned lane = 0; lane < 8; ++lane)
                        {
                            int16_t x, y;
                            std::memcpy(&x, at(p2 + 16 * k) + 2 * lane, 2);
                            std::memcpy(&y, at(p1 + 16 * k) + 2 * lane, 2);
                            int32_t sum = (static_cast<int32_t>(x) + y) & 0xFFFF;
                            if (sum >= 0x8000)
                                sum -= 0x10000;
                            if (sum > limit[lane])
                                sum = limit[lane];
                            if (sum < 0)
                                sum = 0;
                            t[k][lane] = static_cast<uint8_t>(sum);
                        }
                    for (unsigned q = 0; q < 4; ++q)
                    {
                        // low half from the even register, high half from the odd one
                        std::memcpy(at(pd + 16 * q), t[2 * q], 8);
                        std::memcpy(at(pd + 16 * q) + 8, t[2 * q + 1], 8);
                    }
                    pd += 0x40;
                    p1 += 0x80;
                    p2 += 0x80;
                }
                _copyAddRefImage(gptr<void>(dst), gptr<void>(a1), gptr<void>(a2));
                const auto got = snap(0x00b60000u, 0x6000);
                GA2T_CHECK(got == image);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW87CopyAddRefImage);
} // namespace tests
GA2_END_DISC_NS
