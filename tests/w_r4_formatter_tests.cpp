// r4 recheck of Libc_DiagnosticFormatter_C05841: every jump-table case of its directive dispatch (`jr a0` at +0xb4, 89 words
// indexed by character - 0x20, read from all five executables: identical on every disc; the table is written below as the
// listing's offsets from the formatter entry). The nineteen distinct targets are +0xbc '-', +0xc4 '+', +0xcc '0', +0xd4 '1'..'9',
// +0x11c '.', +0x1a4 ' ', +0x1ac '#', +0x1b4 'l', +0x1bc 'h', +0x1c4 'o', +0x278 'x', +0x2a4 'X', +0x364 'd' 'i', +0x47c 'u',
// +0x540 'e' 'f', +0x5a4 's', +0x6e8 'c', +0x720 'p' and +0x7cc for every other character (a character is its own text). The
// float case +0x540 is reached only for values that convert to zero (the other values need guest float output routines). The tests run sceSnprintf (C05846) with the real formatter and
// its in-memory emitter on the synthetic table; expected texts are worked out by hand from the listing (C printf behaviour,
// with the 32-bit argument default, `l` for 64 bits and `h` for 16).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "w_strtod_env.h"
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
        constexpr uint32_t kStack = 0x01fc0000u, kFormat = 0x00900200u, kString = 0x00900300u, kBuffer = 0x00900400u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kMemoryEmit = kFormatter + 0xd18u;
        constexpr uint32_t kEntry = kAddr_sceSnprintf;
        constexpr uint64_t kReturn = 0xabcdef0000401230ull;
        constexpr uint32_t kReturnPc = 0x00401230u;
        constexpr uint64_t kS0 = 0x1111aaaa2222bbbbull, kS1 = 0x3333cccc4444ddddull;

        // The jump table of the listing: the target of character 0x20 + i as an offset from the formatter entry.
        constexpr uint32_t kTable[89]{
            0x1a4, 0x7cc, 0x7cc, 0x1ac, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x0c4, 0x7cc, 0x0bc, 0x11c, 0x7cc,
            0x0cc, 0x0d4, 0x0d4, 0x0d4, 0x0d4, 0x0d4, 0x0d4, 0x0d4, 0x0d4, 0x0d4, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc,
            0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc,
            0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x2a4, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc, 0x7cc,
            0x7cc, 0x7cc, 0x7cc, 0x6e8, 0x364, 0x540, 0x540, 0x7cc, 0x1bc, 0x364, 0x7cc, 0x7cc, 0x1b4, 0x7cc, 0x7cc, 0x1c4,
            0x720, 0x7cc, 0x7cc, 0x5a4, 0x7cc, 0x47c, 0x7cc, 0x7cc, 0x278};

        void seedFormatTable()
        {
            const uint32_t base = kFormatTables[GA2_DISC];
            for (unsigned index = 0; index < 89u; ++index)
                put32(base + index * 4u, kFormatter + kTable[index]);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        void noop(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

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

        void prepareRegisters(R5900Context &ctx)
        {
            ctx.cop0_status |= kEie;
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, 0x4b5a690000000000ull + reg);
            set(ctx, 16u, kS0);
            set(ctx, 17u, kS1);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            ctx.branch_pc = 0x123450u;
            ctx.in_delay_slot = false;
        }

        struct Case
        {
            std::string format;
            uint64_t v[5];
            std::string expected;
        };

        int64_t callSnprintf(R5900Context &ctx, PS2Runtime &runtime, const Case &c, bool guestEntry)
        {
            if (guestEntry)
            {
                set(ctx, 4u, 0xdeadbeef00000000ull | kBuffer);
                set(ctx, 5u, 64u);
                set(ctx, 6u, kFormat);
                for (unsigned reg = 7u; reg <= 11u; ++reg)
                    set(ctx, reg, c.v[reg - 7u]);
                ctx.pc = kEntry;
                ::ga2::abi::runNative<&sceSnprintf>(::ga2::g_arena, &ctx, &runtime);
                return static_cast<int64_t>(get(ctx, 2u));
            }
            ctx.pc = 0x00400100u;
            return sceSnprintf(gptr<char>(kBuffer), 64u, kFormat, c.v[0], c.v[1], c.v[2], c.v[3], c.v[4]);
        }

        void runCases(const std::vector<Case> &cases)
        {
            R5900Context *const oldCtx = ::ga2::g_env.ctx;
            uint8_t *const oldRdram = ::ga2::g_env.rdram;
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
                    GA2T_CHECK(table.bind(kFormatter + 0x59cu, &noop)); // not the continuation owner: the formatter runs unsplit
                    GA2T_CHECK(table.bind(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
                    GA2T_CHECK(table.bind(kMemoryEmit, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                    GA2T_CHECK(table.bind(kMemoryEmit + 0x14u, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                    GA2T_CHECK(table.bind(kMemoryEmit + 0x4cu, &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>));
                    seedFormatTable();
                    strtodenv::seedDivisionTables(); // the unsigned decimal digits run the libgcc division bodies
                    std::memcpy(mem(kFormat), c.format.c_str(), c.format.size() + 1u);
                    std::memcpy(mem(kString), "ok", 3u);
                    std::memset(mem(kBuffer - 8u), 0xa5, 0x80u);
                    prepareRegisters(ctx);
                    const int64_t result = callSnprintf(ctx, scope.runtime, c, guestEntry);
                    std::vector<uint8_t> want(0x80u, 0xa5u);
                    std::memcpy(&want[8], c.expected.data(), c.expected.size());
                    want[8 + c.expected.size()] = 0;
                    const bool same = std::vector<uint8_t>(mem(kBuffer - 8u), mem(kBuffer - 8u) + 0x80u) == want;
                    if (!same)
                        std::fprintf(stderr, "[r4] format \"%s\" gave \"%s\" (expected \"%s\")\n", c.format.c_str(),
                                     reinterpret_cast<const char *>(mem(kBuffer)), c.expected.c_str());
                    GA2T_CHECK(same);
                    GA2T_CHECK(result == static_cast<int64_t>(c.expected.size()));
                    GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn && get(ctx, 16u) == kS0 && get(ctx, 17u) == kS1);
                }
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_env.rdram = oldRdram;
        }

        std::vector<Case> flagCases()
        {
            const uint64_t minus19 = static_cast<uint64_t>(static_cast<int64_t>(-19));
            return {
                {"x%-5sY", {kString}, "xok   Y"},                        // '-' (+0xbc), digit (+0xd4)
                {"x%+dY", {37u}, "x+37Y"},                               // '+' (+0xc4)
                {"x%05dY", {37u}, "x00037Y"},                            // '0' (+0xcc)
                {"x%9dY", {5u}, "x        5Y"},                         // '9'
                {"x%1dY", {5u}, "x5Y"},                                  // '1'
                {"x% dY", {37u}, "x 37Y"},                               // ' ' (+0x1a4)
                {"x%#xY", {11u}, "x0xbY"},                               // '#' (+0x1ac)
                {"x%#oY", {8u}, "x010Y"},
                {"x%.4xY", {11u}, "x000bY"},                             // '.' (+0x11c) then digits
                {"x%.*sY", {1u, kString}, "xoY"},                        // '.' then '*': precision from the argument
                {"x%-+6dY", {37u}, "x+37   Y"},                          // flag loops back to the dispatch
                {"x%- #0xY", {11u}, "x0xbY"},
                {"x%hoY", {0x1234567880010007ull}, "x7Y"},               // 'h' (+0x1bc): 16 bits
                {"x%hdY", {0xabcdfff9ull}, "x-7Y"},
                {"x%loY", {1ull << 36u}, "x1000000000000Y"},             // 'l' (+0x1b4): 64 bits
                {"x%luY", {UINT64_MAX}, "x18446744073709551615Y"},
                {"x%huY", {0x1234ffffull}, "x65535Y"},
                {"x%diY", {minus19}, "x-19iY"},                          // 'd' ends the directive; the next 'i' is text
                {"x%iY", {minus19}, "x-19Y"},                            // 'i' (+0x364 as well)
            };
        }

        std::vector<Case> conversionCases()
        {
            return {
                {"x%oY", {64u}, "x100Y"},                                // 'o' (+0x1c4)
                {"x%xY", {0xbeefu}, "xbeefY"},                           // 'x' (+0x278)
                {"x%XY", {0xbeefu}, "xBEEFY"},                           // 'X' (+0x2a4)
                {"x%#lXY", {0xfedcba9876543210ull}, "x0XFEDCBA9876543210Y"},
                {"x%pY", {0x0123456789abcdefull}, "x0x89abcdefY"},       // 'p' (+0x720)
                {"x%uY", {UINT32_MAX}, "x4294967295Y"},                  // 'u' (+0x47c)
                {"x%dY", {0x80000000ull}, "x-2147483648Y"},              // 'd' (+0x364)
                {"x%cY", {'Q'}, "xQY"},                                  // 'c' (+0x6e8)
                {"x%sY", {kString}, "xokY"},                             // 's' (+0x5a4)
                // 'e' / 'f' (+0x540), only the zero classification (the retail stock proof's rows): the converted single is zero or
                // denormal, so the formatter prints "0" without the guest float output routines
                {"x%fY", {}, "x0Y"},
                {"x%eY", {0x8000000000000000ull}, "x0Y"},
                {"x%fY", {1u}, "x0Y"},
                {"x%d/%u/%x/%c/%sY", {7u, 8u, 0xau, 'z', kString}, "x7/8/a/z/okY"},
            };
        }

        std::vector<Case> defaultCases()
        {
            return {
                {"x%%Y", {}, "x%Y"},                                     // '%' is its own text (+0x7cc)
                {"x%QY", {}, "xQY"},
                {"x%gY", {}, "xgY"},                                     // between 'f' and 'h'
                {"x%E%G%D%O%U%n%S%C%L%z%a%AY", {}, "xEGDOUnSCLzaAY"},         // letters with no case
                {"x%*dY", {}, "x*dY"},                                   // '*' is not a width: text, then a literal 'd'
                {"x%ZY", {}, "xZY"},                                     // past the last table character 'x' (0x78)
                {"x%yY", {}, "xyY"},
                {"x%{Y", {}, "x{Y"},                                     // 0x7b, past the table (index 0x5b >= 0x59)
                {"x%\x7fY", {}, "x\x7fY"},
                {"x%\xffY", {}, "x\xffY"},                               // index 0xdf: negative as a signed byte
                {"x%\xa0Y", {}, "x\xa0Y"},
                {"x%\x01Y", {}, "x\x01Y"},                               // below the first table character
                {"x%\x1fY", {}, "x\x1fY"},
                {"x%", {}, "x"},                                         // the format ends after '%'
            };
        }
    }

    int runWR4FormatterFlagCases()
    {
        std::fprintf(stderr, "[r4] runWR4FormatterFlagCases %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        runCases(flagCases());
        return counters().failures - before;
    }
    GA2T_REGISTER(runWR4FormatterFlagCases);

    int runWR4FormatterConversionCases()
    {
        std::fprintf(stderr, "[r4] runWR4FormatterConversionCases %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        runCases(conversionCases());
        return counters().failures - before;
    }
    GA2T_REGISTER(runWR4FormatterConversionCases);

    int runWR4FormatterDefaultCases()
    {
        std::fprintf(stderr, "[r4] runWR4FormatterDefaultCases %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        runCases(defaultCases());
        return counters().failures - before;
    }
    GA2T_REGISTER(runWR4FormatterDefaultCases);
}
GA2_END_DISC_NS
