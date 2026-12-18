// Art-free tests of _sceSnprintf_pf C05844 and the libmpeg error printer C05285 (src/lib/w_t91_snprintf_pf.cpp,
// src/sdk/w_t91_sce.cpp). Both run the diagnostic formatter C05841 from the guest registers, so (as tests/w_t85_snprintf_tests.cpp)
// each is tested against a spy standing in for the formatter (frame, registers, link and restore checked exactly, with whole
// registers) and against the real formatter on real format strings. Each case runs as a guest entry (registers set, ctx->pc == the
// entry, through the call-in body that unpacks a0..t3) and as a C++ call. The tests use the t80 sparse function table
// (tests/w_t80_table.cpp): they register what they need and put the old entries back.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t91.h"
#include "w_t36_support.h"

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
        constexpr uint32_t kStack = 0x01fc0000u, kFormat = 0x00900200u, kString = 0x00900300u, kBuffer = 0x00900400u, kContext = 0x00900500u,
                           kCounter = 0x00900600u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kMemoryEmit = kFormatter + 0xd18u;
        constexpr uint64_t kReturn = 0xabcdef0000401230ull; // upper bits set: only the low word is the jump target
        constexpr uint32_t kReturnPc = 0x00401230u;
        constexpr uint64_t kS0 = 0x1111aaaa2222bbbbull, kS1 = 0x3333cccc4444ddddull;
        constexpr uint64_t kSpyResult = 0x1122334455667788ull;

        struct Seen
        {
            bool called = false;
            uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0, sp = 0, ra = 0, s0 = 0, s1 = 0;
            uint32_t status = 0, counterWord = 0;
            uint64_t slot[7]{};
        };
        Seen g_seen;
        bool g_spyChangesCounter = false;

        void noop(uint8_t *, R5900Context *ctx, PS2Runtime *) { ctx->pc = static_cast<uint32_t>(get(*ctx, 31u)); }

        // Stands in for the formatter: records what it was given and returns kSpyResult.
        void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_seen.called = true;
            g_seen.a0 = get(*ctx, 4u); g_seen.a1 = get(*ctx, 5u); g_seen.a2 = get(*ctx, 6u); g_seen.a3 = get(*ctx, 7u);
            g_seen.t0 = get(*ctx, 8u); g_seen.sp = get(*ctx, 29u); g_seen.ra = get(*ctx, 31u);
            g_seen.s0 = get(*ctx, 16u); g_seen.s1 = get(*ctx, 17u);
            g_seen.status = ctx->cop0_status;
            g_seen.counterWord = get32(kCounter);
            for (unsigned i = 0; i < 7u; ++i)
                g_seen.slot[i] = static_cast<uint64_t>(get32(static_cast<uint32_t>(g_seen.t0) + i * 8u)) |
                                 (static_cast<uint64_t>(get32(static_cast<uint32_t>(g_seen.t0) + i * 8u + 4u)) << 32u);
            if (g_spyChangesCounter)
                put32(kCounter, 0x00000050u); // what an emitter that adjusts the count would do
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
            GA2T_CHECK(get(ctx, 31u) == kReturn && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
            if (guestEntry)
            {
                GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == entry + jrOffset && !ctx.in_delay_slot);
            }
            else
            {
                GA2T_CHECK(ctx.pc == 0x00400100u && ctx.branch_pc == 0x123450u && !ctx.in_delay_slot);
            }
        }

        struct Args
        {
            uint64_t emit, context, format;
            uint64_t v[4];
        };
        constexpr uint32_t kEntry44 = kAddr__sceSnprintf_pf;

        // One call of _sceSnprintf_pf as a guest entry or a C++ call; returns v0.
        int64_t callPf(R5900Context &ctx, PS2Runtime &runtime, uint64_t counterRegister, const Args &args, bool guestEntry)
        {
            if (guestEntry)
            {
                set(ctx, 4u, args.emit);
                set(ctx, 5u, args.context);
                set(ctx, 6u, counterRegister);
                set(ctx, 7u, args.format);
                for (unsigned reg = 8u; reg <= 11u; ++reg)
                    set(ctx, reg, args.v[reg - 8u]);
                ctx.pc = kEntry44;
                ::ga2::abi::runNative<&_sceSnprintf_pf>(::ga2::g_arena, &ctx, &runtime);
                return static_cast<int64_t>(get(ctx, 2u));
            }
            ctx.pc = 0x00400100u; // not the entry: a C++ call
            return _sceSnprintf_pf(args.emit, args.context, counterRegister, args.format, args.v[0],
                                   args.v[1], args.v[2], args.v[3]);
        }
    }

    // ------------------------------------------------------------------------------------------------ C05844, the wrapper
    int runW91PfWrapper()
    {
        std::fprintf(stderr, "[t91] runW91PfWrapper %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        const Args args{0x7766554400000abcull, 0x1100ffee00900500ull, 0x5566778800900200ull,
                        {0x1111222233334444ull, 0x5555666677778888ull, 0x99aabbccddeeff00ull, 0x0123456789abcdefull}};
        for (const bool guestEntry : {true, false})
            for (const bool interrupts : {true, false})
                for (const bool changesCounter : {false, true})
                    for (const uint32_t limit : {0x100u, 0u, 0x80000000u})
                    for (const uint64_t counterUpper : {0ull, 0x1234567800000000ull})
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
                        g_spyChangesCounter = changesCounter;
                        put32(kCounter, limit);
                        prepareRegisters(ctx, interrupts);
                        std::memset(mem(kStack - 0x200u), 0xa5, 0x200u);
                        const uint32_t frame = kStack - 0x80u;
                        const int64_t result = callPf(ctx, scope.runtime, counterUpper | kCounter, args, guestEntry);
                        GA2T_CHECK(g_seen.called);
                        // the formatter's inputs: emitter and context and format as the whole registers, the limit word sign-extended,
                        // the argument list in the frame; s0 is the counter pointer
                        GA2T_CHECK(g_seen.a0 == args.emit && g_seen.a1 == args.context && g_seen.a3 == args.format);
                        GA2T_CHECK(g_seen.a2 == sx(limit));
                        GA2T_CHECK(g_seen.t0 == frame + 0x60u && g_seen.sp == frame);
                        GA2T_CHECK(g_seen.ra == kEntry44 + 0x2cu); // the jal at entry + 0x24 links to entry + 0x2c
                        GA2T_CHECK(g_seen.s0 == (counterUpper | kCounter) && g_seen.s1 == kS1); // s0 is the whole register (daddu s0, a2, zero)
                        GA2T_CHECK(g_seen.counterWord == limit);
                        for (unsigned i = 0; i < 4u; ++i)
                            GA2T_CHECK(g_seen.slot[i] == args.v[i]);
                        GA2T_CHECK(((g_seen.status & kEie) != 0u) == interrupts); // no interrupt masking in this function
                        // the frame the original wrote: s0 at +0, ra at +0x10, t0..t3 at +0x60 (and nothing else of the frame)
                        GA2T_CHECK(::ga2::load<uint64_t>(frame) == kS0);
                        GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == kReturn);
                        for (unsigned i = 0; i < 4u; ++i)
                            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x60u + i * 8u) == args.v[i]);
                        for (const uint32_t offset : {8u, 0xcu, 0x18u, 0x1cu, 0x20u, 0x58u, 0x5cu})
                            GA2T_CHECK(::ga2::load<uint32_t>(frame + offset) == 0xa5a5a5a5u);
                        // the counter is lowered by the low word of the result (32 bit subtraction); the word is read again
                        const uint32_t reread = changesCounter ? 0x50u : limit;
                        GA2T_CHECK(get32(kCounter) == reread - 0x55667788u);
                        GA2T_CHECK(result == static_cast<int64_t>(kSpyResult));
                        GA2T_CHECK(get(ctx, 4u) == kSpyResult && get(ctx, 3u) == sx(reread - 0x55667788u));
                        checkRestored(ctx, guestEntry, kEntry44, 0x44u);
                    }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91PfWrapper);

    // ------------------------------------------------------------------------------------------------ C05844, with the formatter
    int runW91PfFormatted()
    {
        std::fprintf(stderr, "[t91] runW91PfFormatted %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        struct Case
        {
            const char *format;
            uint32_t limit;
            uint64_t v[4];
            std::string expected; // the full formatted text (before truncation)
        };
        const uint64_t minusFive = static_cast<uint64_t>(static_cast<int64_t>(-5));
        const Case cases[]{
            {"hello", 64, {}, "hello"},
            {"n=%d s=%s c=%c x=%x|", 64, {minusFive, kString, 'Z', 0xbeefu}, "n=-5 s=ok c=Z x=beef|"},
            {"hello world", 6, {}, "hello world"},   // truncated: "hello" and the terminator; the count goes below 0
            {"hello world", 12, {}, "hello world"},  // exactly fits
            {"abc", 0, {}, "abc"},                   // nothing written at all
            {"v=%d", 100, {77u, 0, 0, 0}, "v=77"},
        };
        for (const Case &c : cases)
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
                GA2T_CHECK(table.bind(kMemoryEmit, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                GA2T_CHECK(table.bind(kMemoryEmit + 0x14u, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                GA2T_CHECK(table.bind(kMemoryEmit + 0x4cu, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                seedFormatTable();
                std::memcpy(mem(kFormat), c.format, std::strlen(c.format) + 1u);
                std::memcpy(mem(kString), "ok", 3u);
                std::memset(mem(kBuffer - 8u), 0xa5, 0x80u);
                put32(kContext, kBuffer); // the in-memory emitter's cursor word
                put32(kCounter, c.limit);
                prepareRegisters(ctx, true);
                const Args args{kMemoryEmit, kContext, kFormat, {c.v[0], c.v[1], c.v[2], c.v[3]}};
                const int64_t result = callPf(ctx, scope.runtime, kCounter, args, guestEntry);

                // snprintf's buffer: at most limit - 1 characters and the terminator; nothing at all for a limit of 0
                std::vector<uint8_t> want(0x80u, 0xa5u);
                if (c.limit != 0)
                {
                    const size_t room = static_cast<size_t>(c.limit) - 1u;
                    const size_t chars = std::min(room, c.expected.size());
                    std::memcpy(&want[8], c.expected.data(), chars);
                    want[8 + chars] = 0;
                }
                GA2T_CHECK(std::vector<uint8_t>(mem(kBuffer - 8u), mem(kBuffer - 8u) + 0x80u) == want);
                // the formatter counts every character it handed to the emitter, written or not; the limit word goes down by that
                GA2T_CHECK(result == static_cast<int64_t>(c.expected.size()));
                GA2T_CHECK(get32(kCounter) == c.limit - static_cast<uint32_t>(c.expected.size()));
                checkRestored(ctx, guestEntry, kEntry44, 0x44u);
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91PfFormatted);

    // ------------------------------------------------------------------------------------------------ C05285
    namespace
    {
        // the format address of each listing: lui + addiu (zettai 0x2f0000 - 0x1920, mugen-1 0x310000 - 0x4180, mugen-2 0x2f0000 +
        // 0x380, eigou-1 0x320000 - 0x5910, eigou-2 0x310000 - 0x2cf0)
        constexpr uint32_t kMpegFormats[]{0x2ee6e0u, 0x30be80u, 0x2f0380u, 0x31a6f0u, 0x30d310u};
        constexpr uint32_t kEntry85 = kAddr_Sce_PrintMpegError_C05285;

        int64_t callMpeg(R5900Context &ctx, PS2Runtime &runtime, uint64_t message, const uint64_t (&rest)[7], bool guestEntry)
        {
            if (guestEntry)
            {
                set(ctx, 4u, message);
                for (unsigned reg = 5u; reg <= 11u; ++reg)
                    set(ctx, reg, rest[reg - 5u]); // a1 is overwritten by the original; a2..t3 are passed on
                ctx.pc = kEntry85;
                ::ga2::abi::runNative<&Sce_PrintMpegError_C05285>(::ga2::g_arena, &ctx, &runtime);
                return static_cast<int64_t>(get(ctx, 2u));
            }
            ctx.pc = 0x00400100u;
            return Sce_PrintMpegError_C05285(message, rest[0], rest[1], rest[2], rest[3], rest[4], rest[5], rest[6]);
        }
    }

    int runW91MpegErrorSpy()
    {
        std::fprintf(stderr, "[t91] runW91MpegErrorSpy %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        GA2T_CHECK(kData_Str_2ee6e0_t91 == kMpegFormats[GA2_DISC]);
        const uint64_t message = 0xfedc000000900300ull; // the whole register goes on as the first argument
        const uint64_t rest[7]{0x0badc0de0badc0deull, 0x1111222233334444ull, 0x5555666677778888ull, 0x99aabbccddeeff00ull,
                               0x0123456789abcdefull, 0xfedcba9876543210ull, 0x0f1e2d3c4b5a6978ull};
        for (const bool guestEntry : {true, false})
            for (const bool interrupts : {true, false})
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
                g_spyChangesCounter = false;
                prepareRegisters(ctx, interrupts);
                const int64_t result = callMpeg(ctx, scope.runtime, message, rest, guestEntry);
                GA2T_CHECK(g_seen.called);
                // C05848 hands the formatter its format in a3 (from s0) and the argument list: a1 (the message), then a2..t3 of the
                // call (the a1 of the call is gone)
                GA2T_CHECK(g_seen.a3 == sx(kMpegFormats[GA2_DISC]));
                GA2T_CHECK(g_seen.slot[0] == message);
                for (unsigned i = 1; i < 7u; ++i)
                    GA2T_CHECK(g_seen.slot[i] == rest[i]);
                GA2T_CHECK(((g_seen.status & kEie) == 0u)); // the printer masks interrupts around the formatter
                // the result: EIntr's when the interrupts were on, else the formatter's
                GA2T_CHECK(result == (interrupts ? 0 : static_cast<int64_t>(kSpyResult)));
                GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
                GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == interrupts);
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91MpegErrorSpy);

    int runW91MpegErrorFormatted()
    {
        std::fprintf(stderr, "[t91] runW91MpegErrorFormatted %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        const uint64_t rest[7]{1, 2, 3, 4, 5, 6, 7};
        for (const char *text : {"boom", "", "invalid motion_type(3)-1"})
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
                    std::memcpy(mem(kMpegFormats[GA2_DISC]), "[MPEG ERROR]%s\n", 16u); // the program's own string
                    std::memcpy(mem(kString), text, std::strlen(text) + 1u);
                    prepareRegisters(ctx, interrupts);
                    int64_t result;
                    if (guestEntry)
                    {
                        set(ctx, 4u, kString);
                        for (unsigned reg = 5u; reg <= 11u; ++reg)
                            set(ctx, reg, rest[reg - 5u]);
                        ctx.pc = kEntry85;
                        ::ga2::abi::callin<&Sce_PrintMpegError_C05285, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                        result = static_cast<int64_t>(get(ctx, 2u));
                        GA2T_CHECK(ctx.pc == kReturnPc);
                    }
                    else
                    {
                        ctx.pc = 0x00400100u;
                        result = Sce_PrintMpegError_C05285(kString, 1u, 2u, 3u, 4u, 5u, 6u, 7u);
                        GA2T_CHECK(ctx.pc == 0x00400100u);
                    }
                    const std::string line = std::string("[MPEG ERROR]") + text + "\n";
                    std::vector<uint32_t> want;
                    for (const char c : line)
                        want.push_back(static_cast<uint8_t>(c));
                    want.push_back(0u); // the formatter ends the print with the terminator
                    GA2T_CHECK(g_captured.chars == want);
                    for (const uint32_t status : g_captured.status)
                        GA2T_CHECK((status & kEie) == 0u); // the print runs with interrupts masked
                    GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == interrupts);
                    GA2T_CHECK(result == (interrupts ? 0 : static_cast<int64_t>(line.size())));
                    GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
                }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW91MpegErrorFormatted);
}
GA2_END_DISC_NS
