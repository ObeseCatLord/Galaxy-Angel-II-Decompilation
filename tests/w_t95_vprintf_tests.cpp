// Art-free tests of sceVprintf C05847 (src/lib/w_t95_vprintf.cpp). The function runs the diagnostic formatter C05841 from the guest
// registers, so (as tests/w_t91_diag_tests.cpp, whose helpers this file adapts) it is tested against a spy standing in for the
// formatter (frame, registers, link and restore checked exactly, with whole registers) and against the real formatter on real
// format strings with a va_list in memory. Each case runs as a guest entry (registers set, ctx->pc == the entry, through the call-in
// body that unpacks a0 / a1) and as a C++ call.
#include "ga2gen.h"

#include "w_t36_support.h"

#include <cstdlib>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kFormat = 0x00900200u, kString = 0x00900300u, kBuffer = 0x00900400u, kContext = 0x00900500u,
                           kList = 0x00900600u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kMemoryEmit = kFormatter + 0xd18u;
        constexpr uint64_t kReturn = 0xabcdef0000401230ull; // upper bits set: only the low word is the jump target
        constexpr uint32_t kReturnPc = 0x00401230u;
        constexpr uint64_t kS0 = 0x1111aaaa2222bbbbull, kS1 = 0x3333cccc4444ddddull, kS2 = 0x5555eeee6666ffffull;
        constexpr uint64_t kSpyResult = 0x1122334455667788ull;

        struct Seen
        {
            bool called = false;
            uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0, sp = 0, ra = 0, s0 = 0, s1 = 0, s2 = 0;
            uint32_t status = 0;
            uint64_t slot[7]{};
        };
        Seen g_seen;

        void noop(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = static_cast<uint32_t>(get(*ctx, 31u)); }

        // Stands in for the formatter: records what it was given and returns kSpyResult.
        void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_seen.called = true;
            g_seen.a0 = get(*ctx, 4u); g_seen.a1 = get(*ctx, 5u); g_seen.a2 = get(*ctx, 6u); g_seen.a3 = get(*ctx, 7u);
            g_seen.t0 = get(*ctx, 8u); g_seen.sp = get(*ctx, 29u); g_seen.ra = get(*ctx, 31u);
            g_seen.s0 = get(*ctx, 16u); g_seen.s1 = get(*ctx, 17u); g_seen.s2 = get(*ctx, 18u);
            g_seen.status = ctx->cop0_status;
            for (unsigned i = 0; i < 7u; ++i)
                g_seen.slot[i] = static_cast<uint64_t>(get32(static_cast<uint32_t>(g_seen.t0) + i * 8u)) |
                                 (static_cast<uint64_t>(get32(static_cast<uint32_t>(g_seen.t0) + i * 8u + 4u)) << 32u);
            set(*ctx, 2u, kSpyResult);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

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

        // Fresh machine state as the guest has it at the call: garbage in every register, callee-saved registers known.
        void prepareRegisters(R5900Context &ctx, bool interrupts)
        {
            ctx.cop0_status = interrupts ? (ctx.cop0_status | kEie) : (ctx.cop0_status & ~kEie);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 16u, kS0);
            set(ctx, 17u, kS1);
            set(ctx, 18u, kS2);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.branch_pc = 0x123450u;
            ctx.in_delay_slot = false;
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

        void checkRestored(const R5900Context &ctx, bool guestEntry, uint32_t entry, uint32_t jrOffset)
        {
            GA2T_CHECK(get(ctx, 29u) == kStack);
            GA2T_CHECK(get(ctx, 31u) == kReturn && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1 && get(ctx, 18u) == kS2);
            if (guestEntry)
            {
                GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == entry + jrOffset && !ctx.in_delay_slot);
            }
            else
            {
                GA2T_CHECK(ctx.pc == 0x00400100u && ctx.branch_pc == 0x123450u && !ctx.in_delay_slot);
            }
        }

        constexpr uint32_t kEntry = kAddr_sceVprintf;
        // emit address of each listing: lui a0 + addiu a0
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEmitListing = 0x270000u + 0x2040u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEmitListing = 0x290000u - 0x23C0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEmitListing = 0x270000u + 0x3B00u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEmitListing = 0x2A0000u - 0x5640u;
#else
        constexpr uint32_t kEmitListing = 0x290000u - 0x1340u;
#endif

        // One call of sceVprintf as a guest entry or a C++ call; returns v0.
        int64_t callVprintf(R5900Context &ctx, PS2Runtime &runtime, uint64_t format, uint64_t arguments, bool guestEntry)
        {
            if (guestEntry)
            {
                set(ctx, 4u, format);
                set(ctx, 5u, arguments);
                ctx.pc = kEntry;
                ::ga2::abi::runNative<&sceVprintf>(::ga2::g_arena, &ctx, &runtime);
                return static_cast<int64_t>(get(ctx, 2u));
            }
            ctx.pc = 0x00400100u; // not the entry: a C++ call
            return sceVprintf(format, arguments);
        }
    }

    int runW95VprintfSpy()
    {
        std::fprintf(stderr, "[t95] runW95VprintfSpy %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        GA2T_CHECK(kAddr_Libc_EmitBufferedDiagnosticChar_C05842 == kEmitListing);
        const uint64_t formats[] = {0x7766554400900200ull, 0x0000000000900240ull};
        const uint64_t lists[] = {0x1100ffee00900500ull, 0x0000000000900600ull};
        for (const bool guestEntry : {true, false})
            for (const bool interrupts : {true, false})
                for (const uint64_t format : formats)
                    for (const uint64_t list : lists)
                    {
                        installArena();
                        auto &ctx = installContext();
                        RuntimeScope scope(ctx);
                        GA2T_CHECK(scope.ready);
                        if (!scope.ready)
                            break;
                        TableScope table(scope.runtime);
                        GA2T_CHECK(table.bind(kFormatter, &spyFormatter));
                        g_seen = Seen{};
                        prepareRegisters(ctx, interrupts);
                        std::memset(mem(kStack - 0x200u), 0xa5, 0x200u);
                        const uint32_t frame = kStack - 0x50u;
                        const int64_t result = callVprintf(ctx, scope.runtime, format, list, guestEntry);
                        GA2T_CHECK(g_seen.called);
                        // the formatter's inputs: the buffered emitter, the context = the new sp, limit -1 (the whole register), the
                        // format and the argument list as the whole registers, ra at the jal + 8
                        GA2T_CHECK(g_seen.a0 == kEmitListing && g_seen.a1 == frame && g_seen.sp == frame);
                        GA2T_CHECK(g_seen.a2 == ~0ull);
                        GA2T_CHECK(g_seen.a3 == format && g_seen.t0 == list);
                        GA2T_CHECK(g_seen.ra == kEntry + 0x48u); // the jal at entry + 0x40
                        GA2T_CHECK(g_seen.s0 == (interrupts ? 1u : 0u)); // DIntr's result
                        GA2T_CHECK(g_seen.s1 == format && g_seen.s2 == list);
                        GA2T_CHECK((g_seen.status & kEie) == 0u); // interrupts masked around the formatter
                        // the frame the original wrote: the zeroed context word, s0 +0x10, s1 +0x20, s2 +0x30, ra +0x40, nothing else
                        GA2T_CHECK(::ga2::load<uint32_t>(frame) == 0u);
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == kS0);
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x20u) == kS1);
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x30u) == kS2);
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x40u) == kReturn);
                        for (const uint32_t offset : {4u, 8u, 0xcu, 0x18u, 0x28u, 0x38u, 0x48u})
                            GA2T_CHECK(::ga2::load<uint32_t>(frame + offset) == 0xa5a5a5a5u);
                        // EIntr's result (0: DIntr left them off) when it ran, else the formatter's
                        GA2T_CHECK(result == (interrupts ? 0 : static_cast<int64_t>(kSpyResult)));
                        GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == interrupts);
                        checkRestored(ctx, guestEntry, kEntry, 0x68u);
                    }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95VprintfSpy);

    int runW95VprintfFormatted()
    {
        std::fprintf(stderr, "[t95] runW95VprintfFormatted %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        const uint64_t minusFive = static_cast<uint64_t>(static_cast<int64_t>(-5));
        struct Case
        {
            const char *format;
            uint64_t v[4];
            std::string expected;
        };
        const Case cases[]{
            {"hello", {}, "hello"},
            {"n=%d s=%s c=%c x=%x|", {minusFive, kString, 'Z', 0xbeefu}, "n=-5 s=ok c=Z x=beef|"},
            {"v=%d", {77u, 0, 0, 0}, "v=77"},
            {"", {}, ""},
        };
        for (const Case &c : cases)
            for (const bool interrupts : {true, false})
                for (const bool guestEntry : {true, false})
                {
                    installArena();
                    auto &ctx = installContext();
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
                    std::memcpy(mem(kFormat), c.format, std::strlen(c.format) + 1u);
                    std::memcpy(mem(kString), "ok", 3u);
                    for (unsigned i = 0; i < 4u; ++i) // the va_list: 8 byte slots
                        ::ga2::store<uint64_t>(kList + 8u * i, c.v[i]);
                    prepareRegisters(ctx, interrupts);
                    const int64_t result = callVprintf(ctx, scope.runtime, kFormat, kList, guestEntry);
                    std::vector<uint32_t> want;
                    for (const char ch : c.expected)
                        want.push_back(static_cast<uint8_t>(ch));
                    want.push_back(0u); // the formatter ends the print with the terminator
                    GA2T_CHECK(g_captured.chars == want);
                    for (const uint32_t status : g_captured.status)
                        GA2T_CHECK((status & kEie) == 0u); // the print runs with interrupts masked
                    GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == interrupts);
                    GA2T_CHECK(result == (interrupts ? 0 : static_cast<int64_t>(c.expected.size())));
                    checkRestored(ctx, guestEntry, kEntry, 0x68u);
                }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW95VprintfFormatted);
}
GA2_END_DISC_NS
