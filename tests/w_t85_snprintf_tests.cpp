// Art-free tests of sceSnprintf C05846 and the DTS banner C04365 (src/lib/w_t85_snprintf.cpp, src/game/w_t85_game.cpp).
//
// sceSnprintf is tested twice: against a spy standing in for the formatter C05841 (the listing's frame, registers, link and
// restore are checked exactly, with whole-register limit and format) and against the real formatter with its in-memory emitter
// (formatter + 0xd18) on real format strings. Each case runs as a guest entry (registers set, ctx->pc == the entry, through the
// call-in body that unpacks a0..t3) and as a C++ call (the registers hold garbage, the arguments are only the parameters). The
// tests use the t80 sparse function table (tests/w_t80_table.cpp): they register what they need and put the old entries back.
// C04365 is tested against the t80 style output callback: six lines, each followed by the terminator.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "w_t36_support.h"
#include <algorithm>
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
        constexpr uint32_t kStack = 0x01fc0000u, kFormat = 0x00900200u, kString = 0x00900300u, kBuffer = 0x00900400u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kMemoryEmit = kFormatter + 0xd18u;
        constexpr uint32_t kEntry = kAddr_sceSnprintf;
        constexpr uint64_t kReturn = 0xabcdef0000401230ull; // upper bits set: only the low word is the jump target
        constexpr uint32_t kReturnPc = 0x00401230u;
        constexpr uint64_t kS0 = 0x1111aaaa2222bbbbull, kS1 = 0x3333cccc4444ddddull;

        struct Seen
        {
            bool called = false;
            uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0, sp = 0, ra = 0, s0 = 0, s1 = 0;
            uint32_t cursor = 0, status = 0;
            uint64_t slot[5]{};
        };
        Seen g_seen;
        std::vector<uint8_t> snap0(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        constexpr uint64_t kSpyResult = 0x1122334455667788ull;

        void noop(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        // Stands in for the formatter: records what it was given and returns kSpyResult.
        void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_seen.called = true;
            g_seen.a0 = get(*ctx, 4u); g_seen.a1 = get(*ctx, 5u); g_seen.a2 = get(*ctx, 6u); g_seen.a3 = get(*ctx, 7u);
            g_seen.t0 = get(*ctx, 8u); g_seen.sp = get(*ctx, 29u); g_seen.ra = get(*ctx, 31u);
            g_seen.s0 = get(*ctx, 16u); g_seen.s1 = get(*ctx, 17u);
            g_seen.cursor = get32(static_cast<uint32_t>(g_seen.a1));
            g_seen.status = ctx->cop0_status;
            for (unsigned i = 0; i < 5u; ++i)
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
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.branch_pc = 0x123450u;
            ctx.in_delay_slot = false;
        }

        struct Args
        {
            uint64_t limit, format;
            uint64_t v[5];
        };

        // One call of sceSnprintf as a guest entry or a C++ call; returns v0.
        int64_t callSnprintf(R5900Context &ctx, PS2Runtime &runtime, uint32_t buffer, const Args &args, bool guestEntry)
        {
            if (guestEntry)
            {
                set(ctx, 4u, 0xdeadbeef00000000ull | buffer); // only the low word is a pointer
                set(ctx, 5u, args.limit);
                set(ctx, 6u, args.format);
                for (unsigned reg = 7u; reg <= 11u; ++reg)
                    set(ctx, reg, args.v[reg - 7u]);
                ctx.pc = kEntry;
                ::ga2::abi::runNative<&sceSnprintf>(::ga2::g_arena, &ctx, &runtime);
                return static_cast<int64_t>(get(ctx, 2u));
            }
            ctx.pc = 0x00400100u; // not the entry: a C++ call
            return sceSnprintf(gptr<char>(buffer), args.limit, args.format, args.v[0], args.v[1], args.v[2], args.v[3], args.v[4]);
        }

        void checkRestored(const R5900Context &ctx, bool guestEntry)
        {
            GA2T_CHECK(get(ctx, 29u) == kStack);
            GA2T_CHECK(get(ctx, 31u) == kReturn && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
            if (guestEntry)
            {
                GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kEntry + 0x40u && !ctx.in_delay_slot);
            }
            else
            {
                GA2T_CHECK(ctx.pc == 0x00400100u && ctx.branch_pc == 0x123450u && !ctx.in_delay_slot);
            }
        }
    }

    // ------------------------------------------------------------------------------------------------ C05846, the wrapper
    int runW85SnprintfWrapper()
    {
        std::fprintf(stderr, "[t85] runW85SnprintfWrapper %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        const Args args{0xabcdef0000000040ull, 0x5566778800900200ull,
                        {0x1111222233334444ull, 0x5555666677778888ull, 0x99aabbccddeeff00ull, 0x0123456789abcdefull, 0xfedcba9876543210ull}};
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
                prepareRegisters(ctx, interrupts);
                std::memset(mem(kStack - 0x200u), 0xa5, 0x200u);
                const uint32_t frame = kStack - 0x90u;
                const int64_t result = callSnprintf(ctx, scope.runtime, kBuffer, args, guestEntry);
                GA2T_CHECK(g_seen.called);
                // the formatter's inputs: emitter, the frame, limit and format as the whole registers, the argument list
                GA2T_CHECK(g_seen.a0 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kMemoryEmit))));
                GA2T_CHECK(g_seen.a1 == frame && g_seen.sp == frame);
                GA2T_CHECK(g_seen.a2 == args.limit && g_seen.a3 == args.format);
                GA2T_CHECK(g_seen.t0 == frame + 0x68u);
                GA2T_CHECK(g_seen.ra == kEntry + 0x3cu); // the jal at entry + 0x34 links to entry + 0x3c
                GA2T_CHECK(g_seen.cursor == kBuffer);
                for (unsigned i = 0; i < 5u; ++i)
                    GA2T_CHECK(g_seen.slot[i] == args.v[i]);
                GA2T_CHECK(g_seen.s0 == kS0 && g_seen.s1 == kS1);
                GA2T_CHECK(((g_seen.status & kEie) != 0u) == interrupts); // no interrupt masking in this function
                // the frame the original wrote: buffer word, ra, the five argument slots (and nothing else of the frame)
                GA2T_CHECK(::ga2::load<uint32_t>(frame) == kBuffer);
                GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == kReturn);
                for (unsigned i = 0; i < 5u; ++i)
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x68u + i * 8u) == args.v[i]);
                for (const uint32_t offset : {4u, 8u, 0xcu, 0x18u, 0x20u, 0x30u, 0x60u})
                    GA2T_CHECK(::ga2::load<uint32_t>(frame + offset) == 0xa5a5a5a5u);
                GA2T_CHECK(result == static_cast<int64_t>(kSpyResult));
                checkRestored(ctx, guestEntry);
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85SnprintfWrapper);

    // ------------------------------------------------------------------------------------------------ C05846, with the formatter
    int runW85SnprintfFormatted()
    {
        std::fprintf(stderr, "[t85] runW85SnprintfFormatted %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        struct Case
        {
            const char *format;
            uint64_t limit;
            uint64_t v[5];
            std::string expected; // the full formatted text (before truncation)
        };
        const uint64_t minusFive = static_cast<uint64_t>(static_cast<int64_t>(-5));
        const Case cases[]{
            {"hello", 64, {}, "hello"},
            {"n=%d s=%s c=%c x=%x|", 64, {minusFive, kString, 'Z', 0xbeefu, 0}, "n=-5 s=ok c=Z x=beef|"},
            {"%d%%", 64, {123456u, 0, 0, 0, 0}, "123456%"},
            {"hello world", 6, {}, "hello world"},          // truncated: "hello" and the terminator
            {"hello world", 11, {}, "hello world"},         // exactly the text without room for the terminator: "hello worl"
            {"hello world", 12, {}, "hello world"},         // exactly fits
            {"abc", 1, {}, "abc"},                          // only the terminator
            {"abc", 0, {}, "abc"},                          // nothing written at all
            {"v=%d", 3, {77u, 0, 0, 0, 0}, "v=77"},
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
                // the formatter looks this address up to see whether its continuation owners are installed; a no-op is not the
                // owner, so the formatter runs unsplit
                GA2T_CHECK(table.bind(kFormatter + 0x59cu, &noop));
                GA2T_CHECK(table.bind(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
                GA2T_CHECK(table.bind(kMemoryEmit, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                GA2T_CHECK(table.bind(kMemoryEmit + 0x14u, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                GA2T_CHECK(table.bind(kMemoryEmit + 0x4cu, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                seedFormatTable();
                std::memcpy(mem(kFormat), c.format, std::strlen(c.format) + 1u);
                std::memcpy(mem(kString), "ok", 3u);
                std::memset(mem(kBuffer - 8u), 0xa5, 0x80u);
                prepareRegisters(ctx, true);
                const Args args{c.limit, kFormat, {c.v[0], c.v[1], c.v[2], c.v[3], c.v[4]}};
                const int64_t result = callSnprintf(ctx, scope.runtime, kBuffer, args, guestEntry);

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
                // the formatter counts every character it handed to the emitter, written or not
                GA2T_CHECK(result == static_cast<int64_t>(c.expected.size()));
                checkRestored(ctx, guestEntry);
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85SnprintfFormatted);

    // ------------------------------------------------------------------------------------------------ C04365
    namespace
    {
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
    }

    int runW85DtsBanner()
    {
        std::fprintf(stderr, "[t85] runW85DtsBanner %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        struct Line
        {
            uint32_t address;
            const char *text;
        };
        const Line lines[]{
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
                std::vector<uint32_t> want;
                for (const Line &line : lines)
                {
                    std::memcpy(mem(line.address), line.text, std::strlen(line.text) + 1u);
                    for (const char *p = line.text; *p; ++p)
                        want.push_back(static_cast<uint8_t>(*p));
                    want.push_back(0u); // the formatter ends every print with the terminator
                }
                prepareRegisters(ctx, interrupts);
                int64_t result;
                if (guestEntry)
                {
                    ctx.pc = kAddr_Game_SoundInitEeDts_C04365;
                    ::ga2::abi::callin<&Game_SoundInitEeDts_C04365, 0u>(::ga2::g_arena, &ctx, &scope.runtime);
                    result = static_cast<int64_t>(get(ctx, 2u));
                    GA2T_CHECK(ctx.pc == kReturnPc);
                }
                else
                {
                    ctx.pc = 0x00400100u;
                    result = Game_SoundInitEeDts_C04365();
                    GA2T_CHECK(ctx.pc == 0x00400100u);
                }
                GA2T_CHECK(g_captured.chars == want);
                for (const uint32_t status : g_captured.status)
                    GA2T_CHECK((status & kEie) == 0u); // every print runs with interrupts masked
                GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == interrupts); // and gives them back as they were
                // the last print's result: EIntr's (0, DIntr had left them off) when they were on, else the formatter's count
                const int64_t last = static_cast<int64_t>(std::strlen(lines[5].text));
                GA2T_CHECK(result == (interrupts ? 0 : last));
                GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85DtsBanner);

    // ------------------------------------------------------------------------------------------------ C04258
    namespace
    {
        constexpr uint32_t kRecord = 0x00880000u;
        uint8_t B(uint32_t address) { return *mem(address); }
        uint16_t H16(uint32_t address) { uint16_t v; std::memcpy(&v, mem(address), 2); return v; }
        uint32_t W(uint32_t address) { uint32_t v; std::memcpy(&v, mem(address), 4); return v; }

        // The record of the listing for a stream number in range, from the tables as they are in memory (written field by field
        // in a different order than the native, with the time word split through 64 bit arithmetic).
        std::vector<uint8_t> modelRecord(uint32_t i)
        {
            std::vector<uint8_t> r(0x50, 0x6c);
            const auto w32 = [&](unsigned at, uint32_t v) { std::memcpy(&r[at], &v, 4); };
            const auto w16 = [&](unsigned at, uint16_t v) { std::memcpy(&r[at], &v, 2); };
            w32(0x00, W(kData_Word_2ce0ec_t85));
            r[4] = B(kData_Byte_2ce0d0_t85); r[5] = B(kData_Byte_2ce0d2_t85); r[6] = B(kData_Byte_2ce0d1_t85);
            r[7] = B(kData_Byte_2cdc54_t85); r[8] = B(kData_Byte_2cdc44_t85); r[9] = B(kData_Byte_2cdc58_t85);
            w32(0x2c, W(kData_Word_2ce0fc_t85)); w32(0x30, W(kData_Word_2ce100_t85)); w32(0x3c, W(kData_Word_2ce118_t85));
            w32(0x0c, W(kData_Words_7edac0_t85 + 4 * i));
            r[0x10] = B(kData_Bytes_7ed768_t85 + i); r[0x12] = B(kData_Bytes_7ed7c8_t85 + i);
            r[0x13] = B(kData_Bytes_7ed798_t85 + i); r[0x14] = B(kData_Bytes_7ed7f8_t85 + i);
            w16(0x16, H16(kData_Halves_7ed828_t85 + 2 * i));
            w32(0x18, W(kData_Words_7ed588_t85 + 4 * i));
            w32(0x1c, W(kData_Words_7ed888_t85 + 4 * i)); w32(0x24, W(kData_Words_7ed888_t85 + 4 * i));
            w32(0x28, W(kData_Words_7edc40_t85 + 4 * i));
            w32(0x34, W(kData_Words_7edb80_t85 + 4 * i)); w32(0x38, W(kData_Words_7ed9f0_t85 + 4 * i));
            w16(0x40, H16(kData_Halves_2cdcf0_t85 + 2 * i) & 0x7fff);
            const int state = static_cast<int8_t>(B(kData_Bytes_7ed708_t85 + i));
            if (state == 0 || state == 3 || state == 2 || state == 5)
            {
                r[0x11] = (state == 2 || state == 5) ? 6 : 0;
                w32(0x20, 0); r[0x42] = r[0x43] = r[0x44] = 0; w32(0x48, 0);
            }
            else
            {
                const uint64_t t = W(kData_Words_7ed648_t85 + 4 * i);
                r[0x11] = 1;
                w32(0x20, static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(H16(kData_Halves_2cdc90_t85 + 2 * i)))));
                r[0x42] = static_cast<uint8_t>(t - (t / 60) * 60);
                const uint64_t minutes = t / 60;
                r[0x43] = static_cast<uint8_t>(minutes - (minutes / 60) * 60);
                const uint64_t hours = minutes / 60;
                r[0x44] = static_cast<uint8_t>(hours - (hours / 60) * 60);
                w32(0x48, static_cast<uint32_t>((hours / 60) & 0xff));
            }
            return r;
        }
    }

    int runW85SoundGetStreamInfo()
    {
        std::fprintf(stderr, "[t85] runW85SoundGetStreamInfo %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        struct Line
        {
            uint32_t address;
            const char *text;
        };
        const Line lines[]{
            {kData_Str_2e7688_t85, ">>>>>ERROR: SOUND_GetStreamInfo\n"},
            {kData_Str_2e6bf8_t85, "Stream (%d) out of range\n"},
            {kData_Str_2e6c18_t85, "Call SOUND_SetMaxStreamLimit to allow more\n"},
            {kData_Str_2e76b0_t85, "Only NON-STREAM related info is valid\n"},
            {kData_Str_2e76d8_t85, "(such as CD status etc..)\n"},
        };
        constexpr uint32_t kLimit = 6;
        for (const int64_t stream : {int64_t{0}, int64_t{1}, int64_t{2}, int64_t{3}, int64_t{4}, int64_t{5}, int64_t{-1}, int64_t{6},
                                      int64_t{7}, int64_t{12}, int64_t{0x100000001ll}, static_cast<int64_t>(0xffffffff00000002ull),
                                      int64_t{-6}})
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
            // the tables: pseudo-random, state bytes covering every case (0..6 and negative bytes)
            Rng rng(0x4258u + static_cast<uint32_t>(stream));
            const auto fill = [&](uint32_t address, uint32_t bytes) {
                for (uint32_t i = 0; i < bytes; ++i)
                    *mem(address + i - 16u) = static_cast<uint8_t>(rng.next());
            };
            for (const uint32_t address : {kData_Bytes_7ed708_t85, kData_Halves_2cdc90_t85, kData_Words_7ed648_t85, kData_Words_7ed9f0_t85,
                                           kData_Words_7ed888_t85, kData_Halves_2cdcf0_t85, kData_Words_7edac0_t85, kData_Bytes_7ed768_t85,
                                           kData_Bytes_7ed7c8_t85, kData_Bytes_7ed798_t85, kData_Words_7ed588_t85, kData_Bytes_7ed7f8_t85,
                                           kData_Words_7edb80_t85, kData_Halves_7ed828_t85, kData_Words_7edc40_t85})
                fill(address, 0x80u);
            const uint8_t states[] = {0, 1, 2, 3, 4, 5, 6, 0x80, 0xff, 7, 3, 2, 5};
            for (unsigned i = 0; i < sizeof(states); ++i)
                *mem(kData_Bytes_7ed708_t85 + i) = states[i];
            // large time words (days of seconds, beyond 0xff hours worth) and small ones
            const uint32_t times[] = {0u, 59u, 60u, 3599u, 3600u, 216000u, 0xffffffffu, 0xdeadbeefu, 86399u, 55555555u};
            for (unsigned i = 0; i < sizeof(times) / sizeof(times[0]); ++i)
                std::memcpy(mem(kData_Words_7ed648_t85 + 4 * i), &times[i], 4);
            std::memset(mem(kData_Bytes_7ed708_t85 + 1), 1, 1);   // stream 1: a live state with the small times
            std::memcpy(mem(kData_Word_2ce0f4_t85), &kLimit, 4);
            for (const Line &line : lines)
                std::memcpy(mem(line.address), line.text, std::strlen(line.text) + 1u);
            std::memset(mem(kRecord - 0x20u), 0x6c, 0x100u);
            prepareRegisters(ctx, true);
            const auto image = snap0(kRecord - 0x20u, 0x100u);
            const bool inRange = stream < static_cast<int64_t>(kLimit);
            // model first (reads the tables, which the native does not change)
            std::vector<uint8_t> expected(image);
            if (inRange)
            {
                const auto record = modelRecord(static_cast<uint32_t>(stream));
                std::memcpy(&expected[0x20], record.data(), 0x50);
            }
            else
            {
                const auto record = modelRecord(0u);   // only the global words and bytes, which do not depend on the stream
                static const unsigned global[] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 0x2c, 0x2d, 0x2e, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x3c, 0x3d, 0x3e, 0x3f};
                for (const unsigned at : global)
                    expected[0x20 + at] = record[at];
            }
            const int32_t result = Game_SoundGetStreamInfo_C04258(stream, gptr<void>(kRecord));
            GA2T_CHECK(result == (inRange ? 0 : -1));
            GA2T_CHECK(snap0(kRecord - 0x20u, 0x100u) == expected);
            std::vector<uint32_t> want;
            if (!inRange)
            {
                for (const Line &line : lines)
                {
                    std::string text = line.text;
                    const size_t at = text.find("%d");
                    if (at != std::string::npos)
                        text.replace(at, 2, std::to_string(static_cast<int32_t>(static_cast<uint32_t>(stream))));
                    for (const char c : text)
                        want.push_back(static_cast<uint8_t>(c));
                    want.push_back(0u);
                }
            }
            GA2T_CHECK(g_captured.chars == want);
            GA2T_CHECK(get(ctx, 29u) == kStack);
        }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85SoundGetStreamInfo);
}
GA2_END_DISC_NS
