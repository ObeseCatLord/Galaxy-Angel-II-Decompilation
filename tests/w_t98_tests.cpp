// Art-free tests of the wave t98 natives (compiled once per disc, src/game/w_t98_game.cpp and src/lib/w_t98_vsnprintf.cpp): the pool
// node release C03529, the selector setters C01165 / C01183, the projected item gate C02222, the node vector teardown gate C01250, the
// controller state reset C02882, the DTS stubs C04343 / C04358 and sceVsnprintf C05845. Expected values are worked out from the
// instruction listings (dossiers); the callees run for real on the same memory image and their documented effects are checked
// (pool push: the node's words +4 / +8 / +0xC; Common_ReplaceReference_C00617: +0x28 of the object takes the value, the value's word
// +0x18 is incremented; Game_CollectProjectedItems_C02337: the fixture of tests/w_luna_C02338_tests.cpp). The per-disc numbers below
// are the listings' constants, not the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t53.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t98.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
void Libc_EmitDiagnosticMemoryEntry();

namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
        uint32_t R32(uint32_t a) { return get32(a); }
        void W32(uint32_t a, uint32_t v) { put32(a, v); }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float f; std::memcpy(&f, mem(a), 4); return f; }
        constexpr uint32_t kSp = 0x01fc0000u;

        // Fresh arena and a context with a valid guest sp; restores the environment's context on destruction.
        struct Env98
        {
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            Env98() { begin(); }
            ~Env98()
            {
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
            }
            static R5900Context &begin()
            {
                installArena();
                R5900Context &c = installContext();
                c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
                return c;
            }
        };

        // Puts the registered functions of the given addresses back when it goes out of scope.
        struct TableScope
        {
            PS2Runtime &runtime;
            std::vector<std::pair<uint32_t, PS2Runtime::RecompiledFunction>> old;
            explicit TableScope(PS2Runtime &r) : runtime(r) {}
            bool bind(uint32_t address, PS2Runtime::RecompiledFunction function)
            {
                old.emplace_back(address, runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{});
                return runtime.registerFunction(address, function);
            }
            ~TableScope()
            {
                for (auto it = old.rbegin(); it != old.rend(); ++it)
                    runtime.registerFunction(it->first, it->second);
            }
        };
    } // namespace

    // ------------------------------------------------------------------------------------------------ C03529
    int runW98ReleasePoolNodeAtAC()
    {
        const int before = counters().failures;
        Env98 env;
        constexpr uint32_t kSelf = 0x00800000u;
        // listing numbers: the node pool object (lui / addiu of C00038's caller) and the tag (C00195's address - 0x20) per disc
        const uint32_t pool = (GA2_DISC) == 0 ? 0x2b6490u : (GA2_DISC) == 1 ? 0x2d2990u : (GA2_DISC) == 2 ? 0x2b7f90u : (GA2_DISC) == 3 ? 0x2e0a10u : 0x2d3a10u;
        const uint32_t tag = (GA2_DISC) == 0 ? 0x10b888u : (GA2_DISC) == 2 ? 0x10b908u : 0x10b8f0u;
        const uint32_t n0 = 0xc02000u, n1 = 0xc02100u, node = 0xc03000u;
        W32(pool + 8, n0);
        W32(n0 + 0x10, n1);
        W32(pool + 0xc, 0x5555u);
        W32(pool + 0x10, 1u);
        W32(pool + 0x14, 1u);
        // a zero word: nothing is released and the pool stays as it is
        W32(kSelf + 0xAC, 0u);
        Game_ReleasePoolNodeAtACAndClear_C03529(gptr<void>(kSelf));
        GA2T_CHECK(R32(pool + 8) == n0 && R32(pool + 0x10) == 1u && R32(pool + 0xc) == 0x5555u && R32(kSelf + 0xAC) == 0u);
        GA2T_CHECK(R32(n0 + 4) == 0u && R32(n0 + 8) == 0u);
        // a node: it is pushed (tag, node, mode 2) onto the pool's first free node and the word is cleared
        W32(kSelf + 0xAC, node);
        W32(kSelf + 0xA8, 0x1111u);
        W32(kSelf + 0xB0, 0x2222u);
        Game_ReleasePoolNodeAtACAndClear_C03529(gptr<void>(kSelf));
        GA2T_CHECK(R32(kSelf + 0xAC) == 0u && R32(kSelf + 0xA8) == 0x1111u && R32(kSelf + 0xB0) == 0x2222u);
        GA2T_CHECK(R32(n0 + 4) == tag && R32(n0 + 8) == node && R32(n0 + 0xC) == 2u);
        GA2T_CHECK(R32(pool + 8) == n1 && R32(pool + 0xC) == n0 && R32(pool + 0x10) == 2u);
        // UNVERIFIED: a node word with bit 31 set (sign extended into the whole register) names no accessible memory
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98ReleasePoolNodeAtAC);

    // ------------------------------------------------------------------------------------------------ C01165 / C01183
    namespace
    {
        struct SelectorLayout
        {
            int64_t kind;
            uint32_t selector, reference, first, second; // the selector word, the entry 0 reference, the unselected and the selected value
        };
        // Per disc, from the listings of C01165 and of its refresh callee (C01113 on zettai / mugen-1, C01167 on the others).
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
        constexpr SelectorLayout kTopPage{5, 0x8C, 0x18, 0x38, 0x3C};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr SelectorLayout kTopPage{5, 0x30, 0x18, 0x20, 0x24};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr SelectorLayout kTopPage{4, 0x74, 0x1C, 0x34, 0x70};
#else
        constexpr SelectorLayout kTopPage{5, 0x3C, 0x18, 0x24, 0x28};
#endif

        template <typename Fn>
        void checkSelectorSetter(Fn fn, const SelectorLayout &layout)
        {
            constexpr uint32_t self = 0x00800000u, object = 0x00810000u, plain = 0x00820000u, picked = 0x00821000u;
            constexpr uint32_t sentinel = 0x5A5A5A5Au;
            const int64_t kinds[] = {layout.kind, layout.kind - 1, layout.kind + 1, 0, layout.kind | (int64_t{1} << 32), -layout.kind};
            const int64_t values[] = {0, 1, 0x7FFFFFFF, 0x80000000ll, 0x100000000ll, -1, static_cast<int64_t>(0xFFFFFFFF00000000ull),
                                      static_cast<int64_t>(0x8000000000000000ull), 0x140000000ll};
            for (const int64_t kind : kinds)
                for (const int64_t value : values)
                {
                    Env98::begin();
                    std::memset(mem(self), 0, 0x400);
                    W32(self + 8, 1u); // the gate of the selected value
                    W32(self + layout.reference, object);
                    W32(self + layout.first, plain);
                    W32(self + layout.second, picked);
                    W32(self + layout.selector, sentinel);
                    W32(plain + 0x18, 10u);
                    W32(picked + 0x18, 20u);
                    fn(gptr<void>(self), kind, value);
                    const bool called = kind == layout.kind && value >= 0;
                    if (!called)
                    {
                        // nothing at all happens: the selector keeps its word and no reference is replaced
                        GA2T_CHECK(R32(self + layout.selector) == sentinel);
                        GA2T_CHECK(R32(object + 0x28) == 0u && R32(plain + 0x18) == 10u && R32(picked + 0x18) == 20u);
                        continue;
                    }
                    const uint32_t low = static_cast<uint32_t>(static_cast<uint64_t>(value));
                    GA2T_CHECK(R32(self + layout.selector) == low);
                    // entry 0 takes the selected value when the stored selector is 0 (the low word, as a signed compare), else the first
                    const bool selected = low == 0u;
                    GA2T_CHECK(R32(object + 0x28) == (selected ? picked : plain));
                    GA2T_CHECK(R32(plain + 0x18) == (selected ? 10u : 11u));
                    GA2T_CHECK(R32(picked + 0x18) == (selected ? 21u : 20u));
                }
        }
    } // namespace

    int runW98OmakeTopPageSetSelector()
    {
        const int before = counters().failures;
        Env98 env;
        checkSelectorSetter(&Game_OmakeTopPageSetSelectorAndRefresh_C01165, kTopPage);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98OmakeTopPageSetSelector);

#if GA2_DISC_IS(EIGOU_1)
    int runW98OmakeGalleryTopPageSetSelector()
    {
        const int before = counters().failures;
        Env98 env;
        // C01183: kind 4, the selector at +0x9C, the refresh C01113 (pairs at +0x3C / +0x40, references from +0x18)
        checkSelectorSetter(&Game_OmakeGalleryTopPageSetSelectorAndRefresh_C01183, SelectorLayout{4, 0x9C, 0x18, 0x3C, 0x40});
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98OmakeGalleryTopPageSetSelector);
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    // ------------------------------------------------------------------------------------------------ C02222
    int runW98CollectProjectedItemsIfState16C()
    {
        const int before = counters().failures;
        Env98 env;
        // The fixture of tests/w_luna_C02338_tests.cpp (two facing items A and B, the scene at self + 0x6B0 / 0x790 here): with cap 2
        // and radius 4 both are collected (B first: screen (322, 240), world x 2.0; then A: screen x 321, world x 1.0).
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x14, kSceneOffset = 0x790;
#else
        constexpr uint32_t kState = 10, kSceneOffset = 0x6B0;
#endif
        constexpr uint32_t kSelf = 0x00800000u, kGame = 0x00900000u, kOwner = 0x00910000u, kCandidates = 0x00a01000u, kBounds = 0x00a02000u,
                           kPoint = 0x00a03000u, kModelA = 0x00a10000u, kModelB = 0x00a11000u, kItemA = 0x00a20000u,
                           kItemB = 0x00a21000u, kScreen = 0x00b00000u, kScene = kSelf + kSceneOffset;
        const auto identity = [&](uint32_t a) {
            for (unsigned i = 0; i < 4; ++i)
                WF(a + 0x14u * i, 1.0f);
        };
        const auto item = [&](uint32_t obj, uint32_t model, float x) {
            W32(obj + 8, model);
            W32(obj + 0x8c, 1);
            identity(model + 0x90);
            WF(obj + 0xd0, x);
            WF(obj + 0xdc, 1.0f);
        };
        const auto setup = [&](uint32_t state) {
            Env98::begin();
            W32(kData_GamePtr_2cca6c, kGame);
            W32(kSelf + 0x16C, state);
            W32(kScene + 0x14, kOwner);
            W32(kOwner + 8, kGame);
            W32(kScene + 8, kCandidates);
            W32(kScene + 0xc, kCandidates + 8);
            W32(kCandidates, kItemA);
            W32(kCandidates + 4, kItemB);
            WF(kGame + 0x90, 1.0f);
            WF(kPoint, 4.0f);
            WF(kPoint + 12, 1.0f);
            item(kItemA, kModelA, 1.0f);
            item(kItemB, kModelB, 2.0f);
            const uint32_t projection = Game_FieldAddr4C0(gptr<void>(kGame)).addr;
            identity(projection);
            WF(projection + 0x30, 2048.0f);
            WF(projection + 0x34, 2048.0f);
            WF(kBounds, 321.0f);
            WF(kBounds + 4, 240.0f);
            WF(kBounds + 8, 322.0f);
            WF(kBounds + 12, 240.0f);
            W32(kScreen, 0x13579bdfu);
            W32(kScreen + 4, 0x2468ace0u);
            W32(kScreen + 0x80, 0xdeadbeefu);
        };
        const auto run = [&](int32_t cap, float radius) {
            return Game_CollectProjectedItemsIfState16C_C02222(radius, gptr<void>(kSelf), gptr<float>(kScreen), gptr<float>(kScreen + 0x80),
                                                              cap, gptr<float>(kBounds), gptr<float>(kPoint));
        };
        setup(kState);
        GA2T_CHECK(run(2, 4.0f) == 2);
        GA2T_CHECK(RF(kScreen) == 322.0f && RF(kScreen + 4) == 240.0f && RF(kScreen + 8) == 321.0f);
        GA2T_CHECK(RF(kScreen + 0x80) == 2.0f && RF(kScreen + 0x90) == 1.0f);
        // the cap, the radius, the bounds and the point are the caller's: cap 1 stops after B, a small radius collects nothing
        setup(kState);
        GA2T_CHECK(run(1, 4.0f) == 1);
        GA2T_CHECK(RF(kScreen) == 322.0f && R32(kScreen + 8) == 0u);
        setup(kState);
        GA2T_CHECK(run(2, 3.0f) == 0);
        GA2T_CHECK(R32(kScreen) == 0x13579bdfu && R32(kScreen + 0x80) == 0xdeadbeefu);
        // any other state word gives 0 and nothing is collected (the other disc's constant included)
        for (const uint32_t state : {0u, 1u, 9u, 11u, 0x13u, 0x14u ^ 0u, 0xAu ^ 0u, 0x8000000Au, 0xFFFFFFFFu, 0x1Au, 0x15u})
        {
            if (state == kState)
                continue;
            setup(state);
            GA2T_CHECK(run(2, 4.0f) == 0);
            GA2T_CHECK(R32(kScreen) == 0x13579bdfu && R32(kScreen + 4) == 0x2468ace0u && R32(kScreen + 0x80) == 0xdeadbeefu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98CollectProjectedItemsIfState16C);

    // ------------------------------------------------------------------------------------------------ C02882
    int runW98ResetDeviceControllerState()
    {
        const int before = counters().failures;
        Env98 env;
        // listing numbers (tests/w_t40_loops_tests.cpp, C00629): the 0x20 byte blocks and the word tables per disc (mugen-1, eigou-1, eigou-2)
        const uint32_t block = (GA2_DISC) == 1 ? 0x506e10u : (GA2_DISC) == 3 ? 0x515690u : 0x508290u;
        const uint32_t a0 = (GA2_DISC) == 1 ? 0x2d2d48u : (GA2_DISC) == 3 ? 0x2e0dc8u : 0x2d3dc8u;
        const uint32_t b0 = (GA2_DISC) == 1 ? 0x506e90u : (GA2_DISC) == 3 ? 0x515710u : 0x508310u;
        for (uint32_t i = 0; i != 0x40u; ++i)
            *mem(block + i) = 0x11u;
        const uint32_t tables[]{a0, a0 + 8u, b0, b0 + 0x10u, b0 + 0x20u, b0 + 0x30u};
        for (const uint32_t t : tables)
        {
            W32(t, 0u);
            W32(t + 4, 0u);
            W32(t + 8, 0x77u);
        }
        const uint32_t flags = kData_DeviceControllerFlagWords;
        W32(flags, 0x77u);
        W32(flags + 4, 0x55u);
        GA2T_CHECK(Game_ResetDeviceControllerState_C02882() == 0);
        // C00633(0, 0): word 0 cleared, word 1 untouched
        GA2T_CHECK(R32(flags) == 0u && R32(flags + 4) == 0x55u);
        // C00629: -1 at the first two words of every table, 0xff / 0x80 / zero pattern in the blocks
        for (const uint32_t t : tables)
            GA2T_CHECK(R32(t) == 0xffffffffu && R32(t + 4) == 0xffffffffu);
        GA2T_CHECK(R32(a0 + 8) == 0xffffffffu);
        for (uint32_t slot = 0; slot != 2u; ++slot)
        {
            const uint32_t at = block + 0x20u * slot;
            for (uint32_t i = 0; i != 4u; ++i)
                GA2T_CHECK(*mem(at + i) == 0xffu && *mem(at + 4 + i) == 0x80u);
            for (uint32_t i = 8; i != 0x20u; ++i)
                GA2T_CHECK(*mem(at + i) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98ResetDeviceControllerState);
#endif

    // ------------------------------------------------------------------------------------------------ C01250
    int runW98DestroyNodeVectorGlobalIfSet()
    {
        const int before = counters().failures;
        Env98 env;
        // the flag word and the global of C01681 are one word (8 bytes after the game pointer): lui / lw pair of both listings
        const uint32_t word = (GA2_DISC) == 0 ? 0x2d0000u - 0x358cu : (GA2_DISC) == 1 ? 0x2f0000u - 0x703cu : (GA2_DISC) == 2 ? 0x2d0000u - 0x1a6cu
                              : (GA2_DISC) == 3 ? 0x2f0000u + 0x7078u : 0x2f0000u - 0x5f8cu;
        GA2T_CHECK(kData_Global_C01681 == word);
        // zero: nothing happens (the word stays zero, the heap is not touched)
        W32(word, 0u);
        Game_DestroyNodeVectorGlobalIfSet_C01250();
        GA2T_CHECK(R32(word) == 0u);
        // non-zero: the vector object it names is destroyed (C01681 clears the word after releasing the object to the default heap)
        {
            RuntimeScope scope(*::ga2::g_env.ctx);
            GA2T_CHECK(scope.ready);
            if (scope.ready)
            {
                const uint32_t heap = kData_Heap_C01681, nameStr = 0x00a00300u;
                seedHeap(heap, 0x900000u, 0x1000u);
                W32(nameStr, 0u);
                const uint32_t object = ::ga2::gptr<void>(C00022(gptr<void>(heap), 0x20u, 0x10u, gptr<const char>(nameStr),
                                                                 gptr<const char>(kData_Str_File_C01681), 0x7Bu)).addr;
                GA2T_CHECK(object != 0u);
                for (uint32_t o = 0; o < 0x20u; o += 4u)
                    W32(object + o, 0u); // an empty vector (begin = end = 0), no buffer
                W32(word, object);
                Game_DestroyNodeVectorGlobalIfSet_C01250();
                GA2T_CHECK(R32(word) == 0u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98DestroyNodeVectorGlobalIfSet);

    // ------------------------------------------------------------------------------------------------ C04343 / C04358
    namespace
    {
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kMemoryEmit = kFormatter + 0xd18u;
        constexpr uint32_t kEie = 0x10000u;
        constexpr uint64_t kReturn = 0xabcdef0000401230ull; // upper bits set: only the low word is the jump target
        constexpr uint32_t kReturnPc = 0x00401230u;
        constexpr uint64_t kS0 = 0x1111aaaa2222bbbbull, kS1 = 0x3333cccc4444ddddull;

        void noop(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        struct Captured
        {
            std::vector<uint32_t> chars;
            std::vector<uint32_t> status;
        };
        Captured g_captured;

        void captureEmit(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_captured.chars.push_back(static_cast<uint32_t>(get(*ctx, 6u)) & 0xffu);
            g_captured.status.push_back(ctx->cop0_status);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        // The formatter's character class table (as in tests/w_t85_snprintf_tests.cpp) so that plain text and the usual conversions run.
        void seedFormatTable()
        {
            const uint32_t base = kFormatTables[GA2_DISC];
            const uint32_t formatter = kFormatter;
            for (unsigned index = 0; index < 89u; ++index)
                put32(base + index * 4u, formatter + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    put32(base + 4u * static_cast<uint32_t>(*chars - ' '), formatter + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        // Fresh machine state as the guest has it at the call: garbage in every register, callee-saved registers known.
        void prepareRegisters(R5900Context &ctx, bool interrupts)
        {
            ctx.cop0_status = interrupts ? (ctx.cop0_status | kEie) : (ctx.cop0_status & ~kEie);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 16u, kS0);
            set(ctx, 17u, kS1);
            set(ctx, 29u, kSp);
            set(ctx, 31u, kReturn);
            ctx.branch_pc = 0x123450u;
            ctx.in_delay_slot = false;
        }

        struct DtsStub
        {
            int32_t (*fn)();
            uint32_t entry, string;
            const char *text;
            int32_t result;
        };

        int checkDtsStub(const DtsStub &stub)
        {
            const int before = counters().failures;
            const struct
            {
                uint32_t address;
                const char *text;
            } banner[]{
                {kData_Str_2e7b28_t85, "ERROR: SOUND_Init_EE_DTS\n"},
                {kData_Str_2e7b48_t85, "DTS not enabled. Set SOUND_DTS_ENABLE to 1 (in Sound.C)\n"},
                {kData_Str_2e7b88_t85, "The DTS encode routine that you are attempting to call\n"},
                {kData_Str_2e7bc0_t85, "is a propriety technology. In order to utilize this\n"},
                {kData_Str_2e7bf8_t85, "technology a licensing agreement is required.\n"},
                {kData_Str_2e7c28_t85, "The DTS SDK can be obtained from DTS.\n"},
            };
            for (const bool interrupts : {true, false})
                for (const bool guestEntry : {true, false})
                {
                    Env98 env;
                    R5900Context &ctx = *::ga2::g_env.ctx;
                    RuntimeScope scope(ctx);
                    GA2T_CHECK(scope.ready);
                    if (!scope.ready)
                        break;
                    TableScope table(scope.runtime);
                    GA2T_CHECK(table.bind(kFormatter + 0x59cu, &noop));
                    GA2T_CHECK(table.bind(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
                    GA2T_CHECK(table.bind(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit));
                    g_captured = Captured{};
                    seedFormatTable();
                    // the stub's own line, then the six lines of the shared banner (each print ends with the terminator)
                    std::memcpy(mem(stub.string), stub.text, std::strlen(stub.text) + 1u);
                    std::vector<uint32_t> want;
                    for (const char *p = stub.text; *p; ++p)
                        want.push_back(static_cast<uint8_t>(*p));
                    want.push_back(0u);
                    for (const auto &line : banner)
                    {
                        std::memcpy(mem(line.address), line.text, std::strlen(line.text) + 1u);
                        for (const char *p = line.text; *p; ++p)
                            want.push_back(static_cast<uint8_t>(*p));
                        want.push_back(0u);
                    }
                    prepareRegisters(ctx, interrupts);
                    int64_t result;
                    if (guestEntry)
                    {
                        ctx.pc = stub.entry;
                        // the call-in body of the generated thunk: runs the native on the registers of a guest entry
                        if (stub.entry == kAddr_Game_SoundGetDTSStatus_C04343)
                            ::ga2::abi::callin<&Game_SoundGetDTSStatus_C04343, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                        else
                            ::ga2::abi::callin<&Game_SoundCreateDTSRpcThread_C04358, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                        result = static_cast<int64_t>(get(ctx, 2u));
                        GA2T_CHECK(ctx.pc == kReturnPc);
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        result = stub.fn();
                        GA2T_CHECK(ctx.pc == 0x00400100u);
                    }
                    GA2T_CHECK(g_captured.chars == want);
                    for (const uint32_t status : g_captured.status)
                        GA2T_CHECK((status & kEie) == 0u); // every print runs with interrupts masked
                    GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == interrupts); // and gives them back as they were
                    GA2T_CHECK(result == stub.result);
                    GA2T_CHECK(get(ctx, 29u) == kSp && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
                }
            return counters().failures - before;
        }
    } // namespace

    int runW98DtsStubs()
    {
        std::fprintf(stderr, "[t98] runW98DtsStubs %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        // the listings' lui / addiu pairs of the two format strings
        constexpr auto pair = [](uint32_t high, int32_t low) { return (high << 16) + static_cast<uint32_t>(low); };
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Str_2e7ac0_t98 == pair(0x2E, 0x7AC0) && kData_Str_2e7b00_t98 == pair(0x2E, 0x7B00));
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Str_2e7ac0_t98 == pair(0x30, 0x5250) && kData_Str_2e7b00_t98 == pair(0x30, 0x5290));
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Str_2e7ac0_t98 == pair(0x2F, -0x68A0) && kData_Str_2e7b00_t98 == pair(0x2F, -0x6860));
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Str_2e7ac0_t98 == pair(0x31, 0x3AB8) && kData_Str_2e7b00_t98 == pair(0x31, 0x3AF8));
#else
        GA2T_CHECK(kData_Str_2e7ac0_t98 == pair(0x30, 0x66E0) && kData_Str_2e7b00_t98 == pair(0x30, 0x6720));
#endif
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        checkDtsStub({&Game_SoundGetDTSStatus_C04343, kAddr_Game_SoundGetDTSStatus_C04343, kData_Str_2e7ac0_t98,
                      "ERROR: SOUND_GetDTSStatus\n", 0});
        checkDtsStub({&Game_SoundCreateDTSRpcThread_C04358, kAddr_Game_SoundCreateDTSRpcThread_C04358, kData_Str_2e7b00_t98,
                      "ERROR: SOUND_CreateDTS_RPCThread\n", 1});
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98DtsStubs);

    // ------------------------------------------------------------------------------------------------ C05845
    namespace
    {
        constexpr uint32_t kFormat = 0x00900200u, kString = 0x00900300u, kBuffer = 0x00900400u, kArgs = 0x00900500u;
        constexpr uint32_t kEntry = kAddr_sceVsnprintf;
        constexpr uint64_t kSpyResult = 0x1122334455667788ull;
        struct Seen
        {
            bool called = false;
            uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0, sp = 0, ra = 0, s0 = 0, s1 = 0;
            uint32_t cursor = 0;
        };
        Seen g_seen;

        void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_seen.called = true;
            g_seen.a0 = get(*ctx, 4u); g_seen.a1 = get(*ctx, 5u); g_seen.a2 = get(*ctx, 6u); g_seen.a3 = get(*ctx, 7u);
            g_seen.t0 = get(*ctx, 8u); g_seen.sp = get(*ctx, 29u); g_seen.ra = get(*ctx, 31u);
            g_seen.s0 = get(*ctx, 16u); g_seen.s1 = get(*ctx, 17u);
            g_seen.cursor = get32(static_cast<uint32_t>(g_seen.a1));
            set(*ctx, 2u, kSpyResult);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        int64_t callVsnprintf(R5900Context &ctx, PS2Runtime &runtime, uint32_t buffer, uint64_t limit, uint64_t format, uint64_t arguments,
                              bool guestEntry)
        {
            if (guestEntry)
            {
                set(ctx, 4u, 0xdeadbeef00000000ull | buffer); // only the low word is a pointer
                set(ctx, 5u, limit);
                set(ctx, 6u, format);
                set(ctx, 7u, arguments);
                ctx.pc = kEntry;
                ::ga2::abi::runNative<&sceVsnprintf>(::ga2::g_arena, &ctx, &runtime);
                return static_cast<int64_t>(get(ctx, 2u));
            }
            ctx.pc = 0x00400100u; // not the entry: a C++ call
            return sceVsnprintf(gptr<char>(buffer), limit, format, arguments);
        }

        void checkRestored(const R5900Context &ctx, bool guestEntry)
        {
            GA2T_CHECK(get(ctx, 29u) == kSp);
            GA2T_CHECK(get(ctx, 31u) == kReturn && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
            if (guestEntry)
            {
                GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kEntry + 0x30u && !ctx.in_delay_slot);
            }
            else
            {
                GA2T_CHECK(ctx.pc == 0x00400100u && ctx.branch_pc == 0x123450u && !ctx.in_delay_slot);
            }
        }
    } // namespace

    int runW98VsnprintfWrapper()
    {
        std::fprintf(stderr, "[t98] runW98VsnprintfWrapper %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        // the listing's lui / addiu pair of the emitter (the formatter + 0xd18 entry) per disc
        constexpr auto pair = [](uint32_t high, int32_t low) { return (high << 16) + static_cast<uint32_t>(low); };
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kMemoryEmit == pair(0x27, 0x1FE8));
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kMemoryEmit == pair(0x29, -0x2418));
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kMemoryEmit == pair(0x27, 0x3AA8));
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kMemoryEmit == pair(0x2A, -0x5698));
#else
        GA2T_CHECK(kMemoryEmit == pair(0x29, -0x1398));
#endif
        const uint64_t limit = 0xabcdef0000000040ull, format = 0x5566778800900200ull, arguments = 0x1357924600000000ull | kArgs;
        for (const bool guestEntry : {true, false})
        {
            Env98 env;
            R5900Context &ctx = *::ga2::g_env.ctx;
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                break;
            TableScope table(scope.runtime);
            GA2T_CHECK(table.bind(kFormatter, &spyFormatter));
            g_seen = Seen{};
            prepareRegisters(ctx, true);
            std::memset(mem(kSp - 0x200u), 0xa5, 0x200u);
            const uint32_t frame = kSp - 0x20u;
            const int64_t result = callVsnprintf(ctx, scope.runtime, kBuffer, limit, format, arguments, guestEntry);
            GA2T_CHECK(g_seen.called);
            // the formatter's inputs: emitter, the frame, limit and format and the argument pointer as the whole registers
            GA2T_CHECK(g_seen.a0 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kMemoryEmit))));
            GA2T_CHECK(g_seen.a1 == frame && g_seen.sp == frame);
            GA2T_CHECK(g_seen.a2 == limit && g_seen.a3 == format && g_seen.t0 == arguments);
            GA2T_CHECK(g_seen.ra == kEntry + 0x2cu); // the jal at entry + 0x24 links to entry + 0x2c
            GA2T_CHECK(g_seen.cursor == kBuffer);
            GA2T_CHECK(g_seen.s0 == kS0 && g_seen.s1 == kS1);
            // the frame the original wrote: the buffer word and ra, nothing else of the 0x20 bytes
            GA2T_CHECK(R32(frame) == kBuffer);
            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == kReturn);
            for (const uint32_t offset : {4u, 8u, 0xcu, 0x18u, 0x1cu})
                GA2T_CHECK(R32(frame + offset) == 0xa5a5a5a5u);
            GA2T_CHECK(result == static_cast<int64_t>(kSpyResult));
            checkRestored(ctx, guestEntry);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98VsnprintfWrapper);

    int runW98VsnprintfFormatted()
    {
        std::fprintf(stderr, "[t98] runW98VsnprintfFormatted %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        struct Case
        {
            const char *format;
            uint64_t limit;
            uint64_t v[2];
            std::string expected; // the full formatted text (before truncation)
        };
        const uint64_t minusFive = static_cast<uint64_t>(static_cast<int64_t>(-5));
        const Case cases[]{
            {"hello", 64, {}, "hello"},
            {"n=%d s=%s|", 64, {minusFive, kString}, "n=-5 s=ok|"},
            {"hello world", 6, {}, "hello world"},  // truncated: "hello" and the terminator
            {"hello world", 12, {}, "hello world"}, // exactly fits
            {"abc", 0, {}, "abc"},                  // nothing written at all
        };
        for (const Case &c : cases)
            for (const bool guestEntry : {true, false})
            {
                Env98 env;
                R5900Context &ctx = *::ga2::g_env.ctx;
                RuntimeScope scope(ctx);
                GA2T_CHECK(scope.ready);
                if (!scope.ready)
                    break;
                TableScope table(scope.runtime);
                GA2T_CHECK(table.bind(kFormatter + 0x59cu, &noop));
                GA2T_CHECK(table.bind(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
                GA2T_CHECK(table.bind(kMemoryEmit, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                GA2T_CHECK(table.bind(kMemoryEmit + 0x14u, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                GA2T_CHECK(table.bind(kMemoryEmit + 0x4cu, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                seedFormatTable();
                std::memcpy(mem(kFormat), c.format, std::strlen(c.format) + 1u);
                std::memcpy(mem(kString), "ok", 3u);
                put32(kArgs, static_cast<uint32_t>(c.v[0]));
                put32(kArgs + 4u, static_cast<uint32_t>(c.v[0] >> 32));
                put32(kArgs + 8u, static_cast<uint32_t>(c.v[1]));
                put32(kArgs + 12u, static_cast<uint32_t>(c.v[1] >> 32));
                std::memset(mem(kBuffer - 8u), 0xa5, 0x80u);
                prepareRegisters(ctx, true);
                const int64_t result = callVsnprintf(ctx, scope.runtime, kBuffer, c.limit, kFormat, kArgs, guestEntry);

                // snprintf's buffer: at most limit - 1 characters and the terminator; nothing at all for a limit of 0
                std::vector<uint8_t> want(0x80u, 0xa5u);
                if (c.limit != 0)
                {
                    const size_t room = static_cast<size_t>(c.limit) - 1u;
                    const size_t chars = room < c.expected.size() ? room : c.expected.size();
                    std::memcpy(&want[8], c.expected.data(), chars);
                    want[8 + chars] = 0;
                }
                GA2T_CHECK(std::vector<uint8_t>(mem(kBuffer - 8u), mem(kBuffer - 8u) + 0x80u) == want);
                // the formatter counts every character it handed to the emitter, written or not
                GA2T_CHECK(result == static_cast<int64_t>(c.expected.size()));
                checkRestored(ctx, guestEntry);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW98VsnprintfFormatted);
}
GA2_END_DISC_NS
