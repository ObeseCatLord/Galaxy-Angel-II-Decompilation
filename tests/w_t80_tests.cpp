// Art-free test of t80 C05848 and C05849 (variadic diagnostic printer with the Deci2-buffered callback). Each case runs twice: as a
// guest entry (registers set, ctx->pc == entry, through the call-in body that unpacks a0..t3) and as a C++ call (the
// registers hold garbage, the arguments are only the parameters). Expected values come from the listing: the variadic
// area at sp+0x88 holds the eight-register spill of a1..t3, the callee-saved s0/s1/ra land at +0x10/+0x20/+0x30, the
// formatter runs with interrupts masked and the callback receives the formatted characters plus the terminator.
#include "ga2gen.h"

#include "w_t36_support.h"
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
        constexpr uint32_t kStack = 0x01fc0000u, kFormat = 0x00900200u, kString = 0x00900300u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint64_t kReturn = 0xabcdef0000401230ull; // upper bits set: only the low word is the jump target
        constexpr uint32_t kReturnPc = 0x00401230u;

        struct Captured
        {
            std::vector<uint32_t> chars;
            std::vector<uint32_t> status; // Status at each callback (interrupts must be masked)
        };
        Captured g_captured;

        // The callback of the formatter: records the character (a2) and the interrupt state, returns 1.
        void captureEmit(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_captured.chars.push_back(static_cast<uint32_t>(get(*ctx, 6u)) & 0xffu);
            g_captured.status.push_back(ctx->cop0_status);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void seedFormatTable()
        {
            const uint32_t base = kFormatTables[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                put32(base + index * 4u, kFormatter + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        struct Outcome
        {
            int64_t result = 0;
            uint32_t status = 0;
        };

        constexpr uint64_t kArgs[7]{kString, 'Z', 0x1111222233334444ull, 0x5555666677778888ull,
                                    0x99aabbccddeeff00ull, 0x0123456789abcdefull, 0xfedcba9876543210ull};
        constexpr uint64_t kS0 = 0x1111aaaa2222bbbbull, kS1 = 0x3333cccc4444ddddull;

        // Runs the printer once; checks everything but the result, which it returns for the cross-mode comparison.
        template <auto Printer>
        Outcome runCase(uint32_t entry, uint32_t kEmit, const char *format, const std::string &expected, bool interrupts,
                        bool guestEntry)
        {
            Outcome out;
            installArena();
            auto &ctx = installContext();
            RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return out;
            auto &runtime = scope.runtime;
            const auto previous = [&](uint32_t address) {
                return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
            };
            const auto oldFormatter = previous(kFormatter), oldEmit = previous(kEmit);
            const auto oldProbe = previous(kFormatter + 0x59cu);
            // the formatter looks this address up to see whether its continuation owners are installed; a no-op keeps
            // the lookup quiet and is not the owner, so the formatter runs unsplit
            GA2T_CHECK(runtime.registerFunction(kFormatter + 0x59cu, &captureEmit));
            GA2T_CHECK(runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
            GA2T_CHECK(runtime.registerFunction(kEmit, &captureEmit));
            g_captured = Captured{};
            seedFormatTable();
            std::memcpy(mem(kFormat), format, std::strlen(format) + 1u);
            std::memcpy(mem(kString), "ok", 3u);
            const uint32_t frame = kStack - 0xc0u;
            std::memset(mem(frame - 0x200u), 0xa5, 0x400u);

            ctx.cop0_status = interrupts ? (ctx.cop0_status | kEie) : (ctx.cop0_status & ~kEie);
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 16u, kS0);
            set(ctx, 17u, kS1);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.branch_pc = 0x123450u;
            ctx.in_delay_slot = false;
            if (guestEntry)
            {
                set(ctx, 4u, kFormat);
                for (unsigned reg = 5u; reg <= 11u; ++reg)
                    set(ctx, reg, kArgs[reg - 5u]);
                ctx.pc = entry;
                ::ga2::abi::runNative<Printer>(::ga2::g_arena, &ctx, &runtime);
                out.result = static_cast<int64_t>(get(ctx, 2u));
            }
            else
            {
                ctx.pc = 0x00400100u; // not the entry: a C++ call
                out.result = Printer(gptr<const char>(kFormat), kArgs[0], kArgs[1], kArgs[2], kArgs[3], kArgs[4], kArgs[5],
                                     kArgs[6]);
            }
            out.status = ctx.cop0_status;

            // the formatted characters and the terminator, delivered with interrupts masked
            std::vector<uint32_t> want;
            for (const char c : expected)
                want.push_back(static_cast<uint8_t>(c));
            want.push_back(0u);
            GA2T_CHECK(g_captured.chars == want);
            for (const uint32_t status : g_captured.status)
                GA2T_CHECK((status & kEie) == 0u);
            // the variadic area is the eight-register spill from the parameters
            for (unsigned arg = 0; arg < 7u; ++arg)
                GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x88u + arg * 8u) == kArgs[arg]);
            GA2T_CHECK(::ga2::load<uint32_t>(frame) == 0u);
            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x10u) == kS0);
            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x20u) == kS1);
            GA2T_CHECK(::ga2::load<uint64_t>(frame + 0x30u) == kReturn);
            // callee-saved registers and the stack pointer are the caller's again
            GA2T_CHECK(get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1 && get(ctx, 31u) == kReturn);
            GA2T_CHECK(get(ctx, 29u) == kStack);
            if (guestEntry)
            {
                GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == entry + 0x78u && !ctx.in_delay_slot);
            }
            else
            {
                GA2T_CHECK(ctx.pc == 0x00400100u && ctx.branch_pc == 0x123450u && !ctx.in_delay_slot);
            }
            // interrupts are back on exactly when they were on at entry
            GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == interrupts);

            GA2T_CHECK(runtime.registerFunction(kFormatter, oldFormatter));
            GA2T_CHECK(runtime.registerFunction(kEmit, oldEmit));
            GA2T_CHECK(runtime.registerFunction(kFormatter + 0x59cu, oldProbe));
            return out;
        }
    }

    int runWT80DiagnosticPrintTests()
    {
        std::fprintf(stderr, "[t80] runWT80DiagnosticPrintTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        uint8_t *const oldRdram = ::ga2::g_env.rdram;
        struct Case
        {
            const char *format;
            const char *expected;
        };
        const Case cases[]{{"ab", "ab"}, {"<%s|%c>", "<ok|Z>"}};
        for (const Case &c : cases)
            for (const bool interrupts : {true, false})
                for (const bool buffered : {true, false})
            {
                const uint32_t entry = buffered ? kAddr_Libc_PrintBufferedDiagnostic_C05848 : kAddr_Libc_PrintDiagnostic_C05849;
                const uint32_t emit = buffered ? kAddr_Libc_EmitBufferedDiagnosticChar_C05842 : kAddr_Libc_EmitDiagnosticChar_C05843;
                const Outcome guest = buffered
                    ? runCase<&Libc_PrintBufferedDiagnostic_C05848>(entry, emit, c.format, c.expected, interrupts, true)
                    : runCase<&Libc_PrintDiagnostic_C05849>(entry, emit, c.format, c.expected, interrupts, true);
                const Outcome native = buffered
                    ? runCase<&Libc_PrintBufferedDiagnostic_C05848>(entry, emit, c.format, c.expected, interrupts, false)
                    : runCase<&Libc_PrintDiagnostic_C05849>(entry, emit, c.format, c.expected, interrupts, false);
                GA2T_CHECK(guest.result == native.result);
                GA2T_CHECK(guest.status == native.status);
                if (interrupts)
                    GA2T_CHECK(guest.result == 0); // EIntr ran last and reports that DIntr had left them off
                else
                    GA2T_CHECK(guest.result == static_cast<int64_t>(std::strlen(c.expected))); // the formatter's count
            }
        ::ga2::g_env.ctx = oldCtx;
        ::ga2::g_env.rdram = oldRdram;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT80DiagnosticPrintTests);
}
GA2_END_DISC_NS
