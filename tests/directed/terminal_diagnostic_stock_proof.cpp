#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <span>
#include <string>
#include <string_view>
#include <vector>

struct C05801StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#include "ga2_stock_file_stubs.inc"

GA2_BEGIN_DISC_NS
int64_t Libc_EmitDiagnosticMemoryChar(uint64_t, uint64_t, int64_t);
void Libc_EmitDiagnosticMemoryEntry();
void Libc_ParseDiagnosticDirective();
void Libc_AdvanceDiagnosticDirectiveFragment();
void Libc_ConvertDiagnosticRadix();
void Libc_ConvertDiagnosticText();
void Libc_PrepareDiagnosticPadding();
void Libc_PrepareDiagnosticEmitCall();
void Libc_ResumeDiagnosticEmission();
void Libc_AdvanceDiagnosticFormat();
bool Libc_YieldDiagnosticLiteralContinuation();
std::span<const ::ga2::native::Fragment> Libc_DiagnosticFormatter_C05841_Fragments();
void Libc_AdvanceDiagnosticNullStringFragment();
void Libc_AdvanceDiagnosticStringFragment();
void Libc_AdvanceDiagnosticPaddingFragment();
void Libc_ConvertDiagnosticUnsignedDecimal();
void Libc_AdvanceDiagnosticSignedDecimal();
void Libc_PrepareDiagnosticDecimalCall(uint32_t);
void Libgcc_UdivWordGuestEffects_C06055();
void Libgcc_UmodGuestEffects_C06056();
void Libgcc_DiagnosticSignedQuotient10(uint32_t);
void Libgcc_DiagnosticSignedRemainder10(uint32_t);
void Libc_AdvanceDiagnosticFloat();
void Libc_AdvanceDiagnosticFloatOutput();
void Libc_PrepareDiagnosticFloatOutputCall();
void Libc_DiagnosticFloatOutputGuest(uint8_t *, R5900Context *, PS2Runtime *);
void Libc_DiagnosticFloatArgsGuest(uint8_t *, R5900Context *, PS2Runtime *);
void Libgcc_Extendsfdf2GuestEffects();
void Libgcc_Truncdfsf2GuestEffects();

namespace
{
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u;
    constexpr uint32_t kStatus = 0x1000f130u, kTransmit = 0x1000f180u;
    constexpr uint8_t kGuard = 0xa5u;
    constexpr uint32_t kFormat = 0x00900200u, kString = 0x00900300u, kEie = 0x10000u;
    constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
    constexpr uint32_t kBufferedCounts[]{0x2d2528u, 0x2eeb28u, 0x2d4028u, 0x2fcc28u, 0x2efbe8u};
    constexpr uint32_t kBufferedTexts[]{0x830880u, 0x54e3c0u, 0x832500u, 0x55cc40u, 0x54f840u};
    constexpr uint32_t kBufferedCount = kBufferedCounts[GA2_DISC];
    constexpr uint32_t kBufferedText = kBufferedTexts[GA2_DISC];
    constexpr uint32_t kMemoryCallback = kC05841StockEntry + 0xd18u;
    constexpr uint32_t kMemoryCursor = 0x00900500u, kMemoryRemaining = 0x00900504u, kMemoryText = 0x00900510u;
    constexpr uint32_t kFormatArgs = 0x00900600u;
    constexpr uint32_t kDirectiveStart = kC05841StockEntry + 0x80u;

    struct DirectiveCase
    {
        const char *format;
        uint32_t offset, cursor, flags, width;
        int32_t precision{}, argument{};
        bool consumedArgument{};
    };
    constexpr DirectiveCase directiveCases[]{
        {"%o", 0x1c4, 1, 0, 0}, {"%x", 0x278, 1, 0, 0}, {"%X", 0x2a4, 1, 0, 0},
        {"%d", 0x364, 1, 0, 0}, {"%i", 0x364, 1, 0, 0}, {"%u", 0x47c, 1, 0, 0},
        {"%e", 0x540, 1, 0, 0}, {"%f", 0x540, 1, 0, 0}, {"%s", 0x5a4, 1, 0, 0},
        {"%c", 0x6e8, 1, 0, 0}, {"%p", 0x720, 1, 0, 0}, {"%F", 0x7cc, 1, 0, 0},
        {"% -+0#lh17.3s", 0x5a4, 12, 0xff, 17, 3},
        {"%.*u", 0x47c, 3, 0x20, 0, -1, -2, true},
        {"%.*u", 0x47c, 3, 0x20, 0, -1, -1, true},
        {"%.*s", 0x5a4, 3, 0x20, 0, 0, 0, true},
        {"%.*d", 0x364, 3, 0x20, 0, 7, 7, true},
        {"%*d", 0x7cc, 1, 0, 0}, {"%0", 0x7cc, 2, 4, 0},
        {"%24", 0xcac, 3, 0, 24}, {"%.", 0xcac, 2, 0x20, 0},
        {"%4294967296u", 0x47c, 11, 0, 0}, {"%.\xff", 0x7cc, 2, 0x20, 0},
    };

    struct RadixCase
    {
        const char *format;
        uint64_t value;
        std::string_view digits, prefix;
    };
    constexpr RadixCase radixCases[]{
        {"%o", 511u, "777", ""}, {"%#o", 8u, "010", ""},
        {"%#.0o", 0u, "", ""}, {"%#o", 0u, "0", ""},
        {"%ho", 0x1234567880010007ull, "7", ""},
        {"%lo", UINT64_MAX, "1777777777777777777777", ""},
        {"%x", 0x12345678deadbeefull, "deadbeef", ""},
        {"%#x", 0xabcu, "abc", "0x"}, {"%#X", 0xabcu, "ABC", "0X"},
        {"%#x", 0u, "0", ""}, {"%#.0X", 0u, "", ""},
        {"%lX", 0xfedcba9876543210ull, "FEDCBA9876543210", ""},
        {"%hx", 0x123456789abcull, "9abc", ""},
        {"%lp", 0x123456789abcdef0ull, "9abcdef0", "0x"},
        {"%p", 0u, "0", "0x"}, {"%.0p", 0u, "", "0x"},
    };

    struct TextCase
    {
        const char *format;
        const char *text;
        uint64_t value;
        std::string_view span;
        uint32_t offset{0x800u};
    };
    constexpr TextCase textCases[]{
        {"%s", "wave", 0u, "wave"}, {"%s", "", 0u, ""},
        {"%-8.3s", "wave", 0u, "wav"}, {"%.8s", "wave", 0u, "wave"},
        {"%.3s", "", 0u, ""}, {"%.0s", "wave", 0u, ""},
        {"%.*s", "wave", 2u, "wa"}, {"%.*s", "wave", static_cast<uint64_t>(-9), ""},
        {"%s", "\xff" "x", 0u, "\xff" "x"}, {"%s", nullptr, 0u, "", 0x5b4u},
        {"%c", nullptr, 0x10000005aull, "Z"}, {"%c", nullptr, 0xffu, "\xff"},
        {"%c", nullptr, 0u, std::string_view("\0", 1)},
        {"%%", nullptr, 0u, "%"}, {"%Q", nullptr, 0u, "Q"},
        {"%\xff", nullptr, 0u, "\xff"}, {"%", nullptr, 0u, "", 0xca8u},
    };

    struct PaddingCase
    {
        const char *format;
        uint64_t value;
        uint32_t offset;
        int32_t width;
        unsigned zeroes, byte;
        std::string_view emitted;
    };
    constexpr PaddingCase paddingCases[]{
        {"%-#7x", 42u, 0x8a0, 3, 0, '0', "0x2a   "}, {"%-6.4x", 10u, 0x8f0, 2, 3, '0', "000a  "},
        {"%-4x", 11u, 0x920, 3, 0, 'b', "b   "}, {"%-4.0x", 0u, 0x958, 4, 0, ' ', "    "},
        {"%-.0x", 0u, 0x59c, 0, 0, 0, ""}, {"%#08x", 11u, 0x9bc, 5, 0, '0', "0x00000b"},
        {"%08x", 11u, 0xa18, 7, 0, '0', "0000000b"}, {"%08.4x", 11u, 0xa68, 4, 3, ' ', "    000b"},
        {"%0#x", 11u, 0xac8, -3, 0, '0', "0xb"}, {"%0.4x", 11u, 0xb08, -4, 3, '0', "000b"},
        {"%0x", 11u, 0xb38, -1, 0, 'b', "b"}, {"%0.0x", 0u, 0xcac, 0, 0, 0, ""},
        {"%8x", 11u, 0xb88, 7, 0, ' ', "       b"}, {"%#x", 11u, 0xbe8, -3, 0, '0', "0xb"},
        {"%.4x", 11u, 0xc28, -4, 3, '0', "000b"}, {"%x", 11u, 0xc58, -1, 0, 'b', "b"},
        {"%.0x", 0u, 0xcac, 0, 0, 0, ""}, {"%05.2c", 'Q', 0xa18, 4, 0, '0', "0000Q"},
    };

    enum class Output { Serial, MemoryList, MemoryVariadic, BufferedList, BufferedVariadic };

    struct Case
    {
        const char *name;
        uint64_t value;
        std::array<uint8_t, 2> bytes;
        unsigned count;
        const char *format{};
        std::string_view characters{};
        bool interrupts{};
        bool parkBeforeFormatter{};
        Output output{Output::Serial};
    };

    constexpr Case cases[]{
        {"zero is suppressed", 0u, {}, 0},
        {"ordinary byte", 'Q', {'Q'}, 1},
        {"LF emits CR followed by LF", '\n', {'\r', '\n'}, 2},
        {"a wide value ending in LF emits only one byte", 0x10000000aull, {'\n'}, 1},
        {"high-bit byte retains its low bits", 0xffffffffffffff80ull, {0x80u}, 1},
    };

    constexpr Case formatterCases[]{
        {"real diagnostic formatter emits literal and LF", 0u, {}, 0, "Diag\n", "Diag\n", true},
        {"real diagnostic formatter fills string and character arguments", 0u, {}, 0, "[%s] %c", "[ok] Z", false},
    };

    constexpr Case parkCase{
        "diagnostic wrapper resumes after the formatter call checkpoint", 0u, {}, 0, "Diag\n", "Diag\n", true, true};

    constexpr Case outputCases[]{
        {"memory argument list", 0u, {}, 12, "[%s] %c", "[ok] Z", false, false, Output::MemoryList},
        {"memory variadic arguments", 0u, {}, 12, "[%s] %c", "[ok] Z", false, false, Output::MemoryVariadic},
        {"truncated memory output", 0u, {}, 2, "abc", "abc", false, false, Output::MemoryList},
        {"zero memory capacity", 0u, {}, 0, "abc", "abc", false, false, Output::MemoryVariadic},
        {"empty memory output", 0u, {}, 1, "", "", false, false, Output::MemoryList},
        {"buffered argument list flushes a line", 0u, {}, 0, "[%s] %c\n", "[ok] Z\n", true, false, Output::BufferedList},
        {"buffered variadic arguments remain pending", 0u, {}, 0, "[%s] %c", "[ok] Z", false, false, Output::BufferedVariadic},
    };

    struct FractionCase
    {
        uint64_t bits;
        int64_t digits;
    };
    constexpr FractionCase fractionCases[]{
        {0x3fd0000000000000ull, 0}, // Too small for the rounding path.
        {0x3fe0000000000000ull, 0}, // 0.5
        {0x3fe8000000000000ull, 1}, // 0.75
        {0x3ff8000000000000ull, 1}, // 1.5
        {0x3ffc000000000000ull, 2}, // 1.75
        {0xbffc000000000000ull, 2}, // The sign is ignored.
        {0x4320000000000004ull, 0}, // A shift of -1 uses the R5900 low-six-bit mask.
        {0x4330000080000000ull, -2147483648ll}, // Low word is sign-extended.
        {0x43f0000000000001ull, 4096}, // Largest non-saturating shift.
        {0x4400000000000000ull, 9999},
    };

    struct BufferedCase
    {
        uint64_t value;
        int32_t initialCount, endCount;
        int32_t characterOffset, terminatorOffset;
        std::array<unsigned, 2> lengths;
        unsigned sends;
    };
    constexpr BufferedCase bufferedCases[]{
        {0u, 126, 126, -2, -2, {}, 0},
        {'Q', 3, 4, 3, -2, {}, 0},
        {0x10000000aull, 3, 4, 3, -2, {}, 0},
        {'\n', 3, 0, 3, 4, {4}, 1},
        {'R', 126, 1, 0, 127, {127}, 1},
        {'\n', 126, 0, 0, 1, {127, 1}, 2},
        {'S', -1, 0, -1, -2, {}, 0},
    };

    struct MemoryCase
    {
        uint64_t value;
        int32_t remaining;
        int32_t advance;
        uint64_t result;
        uint8_t written;
    };
    constexpr MemoryCase memoryCases[]{
        {'Q', 0, 0, 1u, kGuard},
        {256u, 0, 0, 1u, kGuard},
        {'Q', 1, 1, 1u, 0u},
        {'Q', 3, 1, 1u, 'Q'},
        {0u, 3, 1, 1u, 0u},
        {256u, 3, 0, 0u, 0u},
        {0x100000051ull, 3, 0, 0u, 0u},
        {0xffffffffffffff81ull, -1, 1, 1u, 0x81u},
    };

    enum class Arm { Stock, Native, Lockstep, WrapperLockstep };
    struct Outcome
    {
        struct Emission
        {
            uint64_t context{}, remaining{}, character{};
            uint32_t link{}, branch{};
            bool operator==(const Emission &) const = default;
        };
        R5900Context ctx{};
        std::array<uint8_t, 0x800> frame{};
        std::array<uint8_t, 130> buffer{};
        int32_t bufferedCount{};
        std::array<uint8_t, 4> memoryBytes{};
        std::array<uint8_t, 18> outputBytes{};
        uint32_t memoryCursor{};
        int32_t memoryRemaining{};
        uint64_t cycles{}, parks{};
        std::array<Emission, 24> emitted{};
        std::vector<R5900Context> signedCalls;
        unsigned emissionCount{};
        bool halted{};
    };
    Outcome *capture{};
    uint64_t start{};
    bool literalBackedgeProof{};

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        capture->ctx = *ctx;
        capture->cycles = runtime->eeScheduler().eeCycleCount() - start;
        capture->parks = runtime->eeScheduler().fiberEpoch();
        std::memcpy(capture->frame.data(), ram + kStack - capture->frame.size(), capture->frame.size());
        std::memcpy(&capture->bufferedCount, ram + kBufferedCount, sizeof(capture->bufferedCount));
        std::memcpy(capture->buffer.data(), ram + kBufferedText - 1u, capture->buffer.size());
        std::memcpy(capture->memoryBytes.data(), ram + kMemoryText - 1u, capture->memoryBytes.size());
        std::memcpy(capture->outputBytes.data(), ram + kMemoryText - 1u, capture->outputBytes.size());
        std::memcpy(&capture->memoryCursor, ram + kMemoryCursor, sizeof(capture->memoryCursor));
        std::memcpy(&capture->memoryRemaining, ram + kMemoryRemaining, sizeof(capture->memoryRemaining));
        capture->halted = true;
        runtime->eeScheduler().requestStop();
    }

    void stockMemorySample(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        // A sample must reach the guest return. Follow the same generated
        // continuations and dispatch charges as the ordinary scheduler arm.
        kTerminalStockMemory(ram, ctx, runtime);
        for (uint32_t continuation : {kMemoryCallback + 0x14u, kMemoryCallback + 0x4cu})
        {
            if (ctx->pc != continuation)
                continue;
            if (runtime->eeCheckpointDue(EeScheduler::kGuestDispatchCycles))
                return;
            runtime->lookupFunction(continuation)(ram, ctx, runtime);
        }
    }

    void stockDirective(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        diagnosticDirectiveProof = true;
        kTerminalStockDirective(ram, ctx, runtime);
        diagnosticDirectiveProof = false;
        halt(ram, ctx, runtime);
    }

    void nativeDirective(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::runNative<&Libc_ParseDiagnosticDirective>(ram, ctx, runtime);
        halt(ram, ctx, runtime);
    }

    void stockRadix(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        diagnosticRadixProof = true;
        kTerminalStockDirective(ram, ctx, runtime);
        diagnosticRadixProof = false;
        halt(ram, ctx, runtime);
    }

    void nativeRadix(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::runNative<&Libc_ParseDiagnosticDirective>(ram, ctx, runtime);
        ::ga2::abi::runNative<&Libc_ConvertDiagnosticRadix>(ram, ctx, runtime);
        halt(ram, ctx, runtime);
    }

    void stockText(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        diagnosticTextProof = true;
        kTerminalStockDirective(ram, ctx, runtime);
        diagnosticTextProof = false;
        halt(ram, ctx, runtime);
    }

    void nativeText(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::runNative<&Libc_ParseDiagnosticDirective>(ram, ctx, runtime);
        ::ga2::abi::runNative<&Libc_ConvertDiagnosticText>(ram, ctx, runtime);
        halt(ram, ctx, runtime);
    }

    void stockPadding(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        diagnosticPaddingProof = true;
        kTerminalStockDirective(ram, ctx, runtime);
        diagnosticPaddingProof = false;
        halt(ram, ctx, runtime);
    }

    void prepareNativePadding(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::runNative<&Libc_ParseDiagnosticDirective>(ram, ctx, runtime);
        if (ctx->pc == kC05841StockEntry + 0x6e8u)
            ::ga2::abi::runNative<&Libc_ConvertDiagnosticText>(ram, ctx, runtime);
        else
            ::ga2::abi::runNative<&Libc_ConvertDiagnosticRadix>(ram, ctx, runtime);
        ::ga2::abi::runNative<&Libc_PrepareDiagnosticPadding>(ram, ctx, runtime);
    }

    void nativePadding(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        prepareNativePadding(ram, ctx, runtime);
        halt(ram, ctx, runtime);
    }

    void captureEmission(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (capture->emissionCount == capture->emitted.size())
        {
            runtime->requestStop();
            return;
        }
        const auto index = capture->emissionCount++;
        const uint32_t link = static_cast<uint32_t>(low(*ctx, 31u));
        capture->emitted[index] = {low(*ctx, 4u), low(*ctx, 5u), low(*ctx, 6u), link, ctx->branch_pc};
        ::ga2::abi::setScalarReg(ctx->r[2], index % 2u == 0u ? 2u : static_cast<uint64_t>(-1));
        ctx->r[7] = _mm_set_epi64x(0x1be7, 0x2a31);
        ctx->r[8] = _mm_set_epi64x(0x6c23, 0x4220);
        ctx->pc = link;
        ctx->branch_pc = kMemoryCallback;
    }

    void stockEmission(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        diagnosticEmissionProof = true;
        kTerminalStockDirective(ram, ctx, runtime);
        diagnosticEmissionProof = false;
        halt(ram, ctx, runtime);
    }

    void nativeEmission(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        prepareNativePadding(ram, ctx, runtime);
        while (ctx->pc != kC05841StockEntry + 0xcacu)
        {
            const uint32_t site = ctx->pc;
            if (site != kC05841StockEntry + 0x59cu)
            {
                {
                    ::ga2::abi::CallScope scope(ram, ctx, runtime);
                    Libc_PrepareDiagnosticEmitCall();
                }
                if (!runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u,
                                                  PS2Runtime::GuestBranchKind::IndirectCall, "diagnostic proof emitter"))
                    break;
            }
            ::ga2::abi::runNative<&Libc_ResumeDiagnosticEmission>(ram, ctx, runtime);
        }
        halt(ram, ctx, runtime);
    }

    void seedDiagnosticTable(uint8_t *ram)
    {
        const uint32_t base = kFormatTables[GA2_DISC];
        for (unsigned index = 0u; index < 89u; ++index)
            ::ga2::store<uint32_t>(base + index * 4u, kC05841StockEntry + 0x7ccu);
        const auto bind = [&](std::string_view chars, uint32_t offset) {
            for (const auto c : chars)
                ::ga2::store<uint32_t>(base + 4u * (c - ' '), kC05841StockEntry + offset);
        };
        bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
        bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
        bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
        bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
        std::memcpy(ram + base - 0x30u, "0123456789abcdef", 16u);
        std::memcpy(ram + base - 0x18u, "0123456789ABCDEF", 16u);
    }

    bool registerDirectiveFragments(PS2Runtime &runtime)
    {
        for (const uint32_t offset : {0x80u, 0xbcu, 0xc4u, 0xccu, 0xd4u, 0xe0u, 0x10cu, 0x11cu,
                                      0x150u, 0x168u, 0x190u, 0x1a4u, 0x1acu, 0x1b4u, 0x1bcu})
            if (!runtime.registerFunction(kC05841StockEntry + offset,
                    &::ga2::abi::runNative<&Libc_AdvanceDiagnosticDirectiveFragment>))
                return false;
        return true;
    }

    bool runDirective(PS2Runtime &runtime, uint8_t *ram, const DirectiveCase &input, bool native, Outcome &out,
                      const RadixCase *radix = nullptr, const TextCase *text = nullptr, bool padding = false,
                      bool emission = false, bool fragments = false, bool parkScan = false)
    {
        seedDiagnosticTable(ram);
        std::memset(ram + kStack - out.frame.size(), kGuard, out.frame.size());
        ::ga2::store<uint32_t>(kStack - 0x120u + 0x44u, kMemoryCallback);
        ::ga2::store<uint32_t>(kStack - 0x120u + 0x48u, kMemoryCursor);
        ::ga2::store<uint32_t>(kStack - 0x120u + 0x4cu, kStack - 0x120u + 0x1fu);
        ::ga2::store<uint32_t>(kStack - 0x120u + 0x50u, 0u);
        ::ga2::store<uint32_t>(kStack - 0x120u + 0x54u, 0u);
        ::ga2::store<uint32_t>(kStack - 0x120u + 0x58u, 0u);
        ::ga2::store<uint32_t>(kStack - 0x120u + 0x5cu, kStack - 0x120u + 0x40u);
        ::ga2::store<uint64_t>(kFormatArgs, radix ? radix->value : static_cast<uint64_t>(input.argument));
        if (text)
        {
            const bool string = std::string_view(input.format).ends_with('s');
            const bool star = std::string_view(input.format).find('*') != std::string_view::npos;
            const uint64_t stringAddress = text->text ? kString : 0u;
            if (text->text)
                std::memcpy(ram + kString, text->text, std::strlen(text->text) + 1u);
            ::ga2::store<uint64_t>(kFormatArgs, string && !star ? stringAddress : text->value);
            if (star)
                ::ga2::store<uint64_t>(kFormatArgs + 8u, stringAddress);
        }
        std::memcpy(ram + kFormat, input.format, std::strlen(input.format) + 1u);
        const auto function = text ? (native ? &nativeText : &stockText) :
                              (radix ? (native ? &nativeRadix : &stockRadix) : (native ? &nativeDirective : &stockDirective));
        if (emission && !runtime.registerFunction(kMemoryCallback, &captureEmission))
            return false;
        const auto entry = emission ? (native ? &nativeEmission : &stockEmission) :
                           (padding ? (native ? &nativePadding : &stockPadding) : function);
        if (fragments)
        {
            std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
            for (const auto &binding : kC05801StockBindings)
                if (!runtime.registerFunction(binding.pc, binding.function))
                    return false;
            if (native && !registerDirectiveFragments(runtime))
                return false;
            if (text)
            {
                if (!runtime.registerFunction(kC05841StockEntry + 0x800u, &halt))
                    return false;
                if (native)
                {
                    if (!runtime.registerFunction(kC05841StockEntry + 0x5a4u,
                            &::ga2::abi::runNative<&Libc_AdvanceDiagnosticNullStringFragment>))
                        return false;
                    for (const uint32_t offset : {0x638u, 0x660u, 0x684u, 0x698u, 0x6b0u, 0x6d4u, 0x6e0u})
                        if (!runtime.registerFunction(kC05841StockEntry + offset,
                                &::ga2::abi::runNative<&Libc_AdvanceDiagnosticStringFragment>))
                            return false;
                }
            }
            else
            {
                for (const uint32_t offset : {0x1c4u, 0x278u, 0x2a4u, 0x364u, 0x47cu, 0x540u,
                                              0x5a4u, 0x6e8u, 0x720u, 0x7ccu, 0xcacu})
                    if (!runtime.registerFunction(kC05841StockEntry + offset, &halt))
                        return false;
            }
        }
        else if (!runtime.registerFunction(kDirectiveStart, entry))
            return false;
        R5900Context ctx{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        // C05841 has already allocated its 0x120-byte frame and initialized the current directive.
        ::ga2::abi::setScalarReg(ctx.r[8], 0u);
        ::ga2::abi::setScalarReg(ctx.r[21], 0u);
        ::ga2::abi::setScalarReg(ctx.r[22], kFormat);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack - 0x120u);
        ::ga2::abi::setScalarReg(ctx.r[30], kFormatArgs);
        ctx.pc = kDirectiveStart;
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        if (parkScan)
            scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, text ? 52u : 44u);
        start = scheduler.eeCycleCount();
        capture = &out;
        scheduler.run();
        capture = nullptr;
        return out.halted;
    }

    bool dispatchFloatCall(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime, PS2Runtime::GuestBranchKind kind)
    {
        const uint32_t site = ctx->pc;
        {
            ::ga2::abi::CallScope scope(ram, ctx, runtime);
            Libc_PrepareDiagnosticFloatOutputCall();
        }
        return runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u, kind, "diagnostic float call");
    }

    void nativeCompleteFormatter(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        const auto link = static_cast<uint32_t>(low(*ctx, 31u));
        while (ctx->pc != link)
        {
            const uint32_t site = ctx->pc;
            if (literalBackedgeProof && site == kC05841StockEntry + 0xc98u)
            {
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                if (Libc_YieldDiagnosticLiteralContinuation())
                    return;
                continue;
            }
            switch (site - kC05841StockEntry)
            {
            case 0x80u:
                ::ga2::abi::runNative<&Libc_ParseDiagnosticDirective>(ram, ctx, runtime);
                break;
            case 0x1c4u: case 0x278u: case 0x2a4u: case 0x720u:
                ::ga2::abi::runNative<&Libc_ConvertDiagnosticRadix>(ram, ctx, runtime);
                break;
            case 0x47cu:
                {
                    ::ga2::abi::CallScope scope(ram, ctx, runtime);
                    Libc_ConvertDiagnosticUnsignedDecimal();
                }
                break;
            case 0x540u: case 0x590u:
                {
                    ::ga2::abi::CallScope scope(ram, ctx, runtime);
                    Libc_AdvanceDiagnosticFloat();
                }
                break;
            case 0x588u:
                if (diagnosticFloatCallProof)
                {
                    halt(ram, ctx, runtime);
                    return;
                }
                if (!dispatchFloatCall(ram, ctx, runtime, PS2Runtime::GuestBranchKind::DirectCall))
                    return;
                break;
            case 0x364u: case 0x428u: case 0x438u: case 0x450u:
                {
                    ::ga2::abi::CallScope scope(ram, ctx, runtime);
                    Libc_AdvanceDiagnosticSignedDecimal();
                }
                break;
            case 0x430u: case 0x448u:
                {
                    const uint32_t target = site == kC05841StockEntry + 0x430u ?
                        kTerminalStockSignedRemainderEntry : kTerminalStockSignedQuotientEntry;
                    {
                        ::ga2::abi::CallScope scope(ram, ctx, runtime);
                        Libc_PrepareDiagnosticDecimalCall(target);
                    }
                    if (!runtime->dispatchGuestBranch(ram, ctx, target, site, site + 8u,
                                                      PS2Runtime::GuestBranchKind::DirectCall, "diagnostic signed division"))
                        return;
                }
                break;
            case 0x5a4u: case 0x6e8u: case 0x7ccu:
                ::ga2::abi::runNative<&Libc_ConvertDiagnosticText>(ram, ctx, runtime);
                break;
            case 0x800u:
                ::ga2::abi::runNative<&Libc_PrepareDiagnosticPadding>(ram, ctx, runtime);
                break;
            case 0x8a0u: case 0x8f0u: case 0x920u: case 0x958u: case 0x9bcu: case 0xa18u: case 0xa68u:
            case 0xac8u: case 0xb08u: case 0xb38u: case 0xb88u: case 0xbe8u: case 0xc28u: case 0xc58u:
            case 0x5c4u: case 0x5d8u: case 0x5ecu: case 0x600u: case 0x614u: case 0x628u:
            case 0xc90u: case 0xcd8u:
                {
                    ::ga2::abi::CallScope scope(ram, ctx, runtime);
                    Libc_PrepareDiagnosticEmitCall();
                }
                if (!runtime->dispatchGuestBranch(ram, ctx, ctx->pc, site, site + 8u,
                                                  PS2Runtime::GuestBranchKind::IndirectCall, "diagnostic proof emitter"))
                    return;
                break;
            case 0x8a8u: case 0x8f8u: case 0x928u: case 0x960u: case 0x9c4u: case 0xa20u: case 0xa70u:
            case 0xad0u: case 0xb10u: case 0xb40u: case 0xb90u: case 0xbf0u: case 0xc30u: case 0xc60u: case 0x59cu:
                ::ga2::abi::runNative<&Libc_ResumeDiagnosticEmission>(ram, ctx, runtime);
                break;
            default:
                ::ga2::abi::CallScope scope(ram, ctx, runtime);
                Libc_AdvanceDiagnosticFormat();
                break;
            }
        }
        runtime->observeGuestReturn(ctx, link);
    }

    struct CompleteCase
    {
        const char *format;
        std::string_view output;
        std::array<uint64_t, 3> args{};
        unsigned nullStart{UINT32_MAX};
        uint32_t helperWake{};
    };

    template <auto StockFunction>
    void captureSignedCall(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        capture->signedCalls.push_back(*ctx);
        StockFunction(ram, ctx, runtime);
    }

    template <auto Function, uint32_t Entry>
    void captureNativeSignedCall(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        capture->signedCalls.push_back(*ctx);
        {
            ::ga2::abi::CallScope scope(ram, ctx, runtime);
            Function(Entry);
        }
        runtime->observeGuestReturn(ctx, ctx->pc);
    }

    bool registerSignedDivision(PS2Runtime &runtime, bool native)
    {
        const auto quotient = native ? &captureNativeSignedCall<&Libgcc_DiagnosticSignedQuotient10, kTerminalStockSignedQuotientEntry> :
                                        &captureSignedCall<kTerminalStockSignedQuotient>;
        const auto remainder = native ? &captureNativeSignedCall<&Libgcc_DiagnosticSignedRemainder10, kTerminalStockSignedRemainderEntry> :
                                         &captureSignedCall<kTerminalStockSignedRemainder>;
        return runtime.registerFunction(kTerminalStockSignedQuotientEntry, quotient) &&
               runtime.registerFunction(kTerminalStockSignedRemainderEntry, remainder);
    }

    void stockBeforeFloatCall(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        kTerminalStockDirective(ram, ctx, runtime);
        if (ctx->pc == kC05841StockEntry + 0x588u)
            halt(ram, ctx, runtime);
    }

    const ::ga2::native::Entry formatterEntry{
        "Libc_DiagnosticFormatter_C05841", 5841u, kC05841StockEntry, 0u,
        &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>,
        reinterpret_cast<void *>(&Libc_DiagnosticFormatter_C05841), "", true};
    const ::ga2::native::Table formatterTable{GA2_DISC_NAME, "diagnostic-formatter.elf", 0u, &formatterEntry, 1u};
    const ::ga2::native::Entry formatterFragmentEntry = [] {
        auto entry = formatterEntry;
        entry.fragments = &Libc_DiagnosticFormatter_C05841_Fragments;
        return entry;
    }();
    const ::ga2::native::Table formatterFragmentTable{
        GA2_DISC_NAME, "diagnostic-formatter.elf", 0u, &formatterFragmentEntry, 1u};
    enum class FormatterEntry { Stages, Registered, Lockstep };
    enum class FormatterWake { None, Emitter, Backedge };

    bool registerFormatterStockBindings(PS2Runtime &runtime)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        for (const auto &binding : kC05801StockBindings)
            if (!runtime.registerFunction(binding.pc, binding.function))
                return false;

        // These aliases are in the game's registration table but outside the fixture's selected entries.
        const auto floatOutput = runtime.lookupFunction(kTerminalStockFloatOutput);
        const auto floatArgs = runtime.lookupFunction(kTerminalStockFloatArgs);
        for (uint32_t offset : {0x84u, 0x16cu, 0x1a8u})
            if (!floatOutput || !runtime.registerFunction(kTerminalStockFloatOutput + offset, floatOutput))
                return false;
        return floatArgs && runtime.registerFunction(kTerminalStockFloatArgs + 0x2cu, floatArgs);
    }

    bool runCompleteFormatter(PS2Runtime &runtime, uint8_t *ram, const CompleteCase &input, bool native, Outcome &out,
                              bool stopBeforeFloat = false, uint64_t count = UINT64_MAX,
                              FormatterEntry entry = FormatterEntry::Stages, FormatterWake wake = FormatterWake::None)
    {
        seedDiagnosticTable(ram);
        std::memset(ram + kStack - out.frame.size(), kGuard, out.frame.size());
        std::memcpy(ram + kFormat, input.format, std::strlen(input.format) + 1u);
        std::memcpy(ram + kString, "ok", 3u);
        std::memcpy(ram + kFormatArgs, input.args.data(), sizeof(input.args));
        constexpr uint8_t floatConstants[]{
            '0', '.', '%', 'd', 0, 0, 0, 0, 'e', '+', '%', 'd', 0, 0, 0, 0, 'e', '%', 'd', 0, 0, 0, 0, 0,
            0x9a, 0x99, 0x99, 0x99, 0x99, 0x99, 0xb9, 0x3f, 0x9a, 0x99, 0x99, 0x99, 0x99, 0x99, 0xb9, 0x3f,
            0, 0, 0, 0, 0x80, 0x84, 0x2e, 0x41,
        };
        std::memcpy(ram + kFormatTables[GA2_DISC] - 0x60u, floatConstants, sizeof(floatConstants));
        for (unsigned value = 0; value < 256u; ++value)
        {
            ram[kTerminalStockQuotientTable + value] = static_cast<uint8_t>(std::bit_width(value));
            ram[kTerminalStockRemainderTable + value] = static_cast<uint8_t>(std::bit_width(value));
            ram[kTerminalStockSignedQuotientTable + value] = static_cast<uint8_t>(std::bit_width(value));
            ram[kTerminalStockSignedRemainderTable + value] = static_cast<uint8_t>(std::bit_width(value));
        }

        if (!registerFormatterStockBindings(runtime))
            return false;
        const bool literalFragments = native && wake == FormatterWake::Backedge;
        if (native && !literalFragments &&
            (!runtime.registerFunction(kTerminalStockFloatOutput, &Libc_DiagnosticFloatOutputGuest) ||
             !runtime.registerFunction(kTerminalStockFloatArgs, &Libc_DiagnosticFloatArgsGuest)))
            return false;
        const auto formatter = stopBeforeFloat ? &stockBeforeFloatCall : kTerminalStockDirective;
        const bool stages = native && entry == FormatterEntry::Stages;
        if (!runtime.registerFunction(kC05841StockEntry, stages ? &nativeCompleteFormatter : formatter) ||
            !runtime.registerFunction(kMemoryCallback, &captureEmission) || !runtime.registerFunction(kReturn, &halt) ||
            !runtime.registerFunction(kAddr_Libgcc_udivdi3, kTerminalStockQuotient) ||
            !runtime.registerFunction(kAddr_Libgcc_umoddi3, kTerminalStockRemainder) ||
            ((!literalFragments || stages) && !registerSignedDivision(runtime, stages)))
            return false;
        if (literalFragments && stages)
            for (const auto &fragment : Libc_DiagnosticFormatter_C05841_Fragments())
                if (!runtime.registerFunction(fragment.address, fragment.thunk))
                    return false;

        constexpr std::array helperAddresses{
            kTerminalStockSignedRemainderEntry, kTerminalStockSignedQuotientEntry,
            kAddr_Libgcc_umoddi3, kAddr_Libgcc_udivdi3, kAddr_Libgcc_truncdfsf2, kAddr_Libgcc_extendsfdf2,
            kTerminalStockFloatOutput, kTerminalStockFloatArgs,
        };
        const auto readHelperBindings = [&] {
            std::array<PS2Runtime::RecompiledFunction, helperAddresses.size()> bindings;
            std::transform(helperAddresses.begin(), helperAddresses.end(), bindings.begin(), [&](uint32_t pc) {
                return runtime.lookupFunction(pc);
            });
            return bindings;
        };
        const bool checkBindings = literalFragments && entry == FormatterEntry::Registered;
        const auto helperBindings = checkBindings ? readHelperBindings() : decltype(readHelperBindings()){};
        if (checkBindings)
        {
            if (std::find(helperBindings.begin(), helperBindings.end(), nullptr) != helperBindings.end())
                return false;
        }
        R5900Context ctx{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[4], kMemoryCallback);
        ::ga2::abi::setScalarReg(ctx.r[5], kMemoryCursor);
        ::ga2::abi::setScalarReg(ctx.r[6], count);
        ::ga2::abi::setScalarReg(ctx.r[7], kFormat);
        ::ga2::abi::setScalarReg(ctx.r[8], kFormatArgs);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = kC05841StockEntry;
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        if (entry != FormatterEntry::Stages)
        {
            const auto &table = literalFragments ? formatterFragmentTable : formatterTable;
            const auto result = ::ga2::native::install(runtime, table, {.spec = formatterEntry.name, .fibers = true});
            if (result.installed != 1u)
                return false;
        }
        if (entry == FormatterEntry::Lockstep)
        {
            ::ga2::diff::Config cfg;
            cfg.quiet = true;
            cfg.atExit = false;
            cfg.hold = true;
            cfg.exactCharge = true;
            std::string error;
            ::ga2::diff::resetResults();
            if (!::ga2::diff::activate(runtime, cfg, &error))
            {
                std::fprintf(stderr, "cannot configure formatter lockstep: %s\n", error.c_str());
                ::ga2::native::clearInstalledForTest(runtime);
                return false;
            }
        }
        if (wake == FormatterWake::Emitter)
            // The first dispatch to the emitter crosses this deadline (entry
            // dispatch at 8 cycles, callback dispatch at 16 cycles).
            scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 12u);
        if (wake == FormatterWake::Backedge)
            scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 20u);
        if (input.helperWake)
            scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, input.helperWake);
        start = scheduler.eeCycleCount();
        capture = &out;
        diagnosticFloatCallProof = stopBeforeFloat;
        literalBackedgeProof = stages && literalFragments;
        scheduler.run();
        literalBackedgeProof = false;
        diagnosticFloatCallProof = false;
        capture = nullptr;
        bool exact = true;
        if (entry == FormatterEntry::Lockstep)
        {
            const auto stats = ::ga2::diff::stats();
            const auto stat = std::find_if(stats.begin(), stats.end(), [&](const auto &r) { return r.name == formatterEntry.name; });
            exact = ::ga2::diff::mismatches().empty() && stat != stats.end() && stat->passed == 1u && stat->nativeCharged == 0u;
            if (!exact)
            {
                std::fputs(::ga2::diff::summaryText().c_str(), stderr);
                for (const auto &mismatch : ::ga2::diff::mismatches())
                    std::fprintf(stderr, "%s\n", mismatch.text.c_str());
            }
            ::ga2::diff::deactivate();
        }
        if (entry != FormatterEntry::Stages)
            ::ga2::native::clearInstalledForTest(runtime);
        return out.halted && exact && (!checkBindings || helperBindings == readHelperBindings());
    }

    bool checkFormatterFragmentInstall(PS2Runtime &runtime)
    {
        using namespace ::ga2::native;
        if (!registerFormatterStockBindings(runtime))
            return false;

        const auto continuations = Libc_DiagnosticFormatter_C05841_Fragments();
        std::vector<Fragment> originals{{formatterEntry.address, runtime.lookupFunction(formatterEntry.address)}};
        for (const auto &fragment : continuations)
            originals.push_back({fragment.address, runtime.lookupFunction(fragment.address)});
        const auto restored = [&] {
            return !findInstalled(formatterEntry.address) &&
                   std::all_of(originals.begin(), originals.end(), [&](const auto &entry) {
                       return entry.thunk && runtime.lookupFunction(entry.address) == entry.thunk;
                   });
        };

        const auto skipped = install(runtime, formatterFragmentTable, {.spec = "none", .fibers = true});
        if (!skipped.errors.empty() || skipped.installed || !restored())
            return false;

        const auto selected = install(runtime, formatterFragmentTable, {.spec = formatterEntry.name, .fibers = true});
        if (!selected.errors.empty() || selected.installed != 1u)
            return false;
        const bool bound = findInstalled(formatterEntry.address) &&
                           runtime.lookupFunction(formatterEntry.address) == formatterEntry.thunk &&
                           std::all_of(continuations.begin(), continuations.end(), [&](const auto &fragment) {
                               return runtime.lookupFunction(fragment.address) == fragment.thunk;
                           });
        clearInstalledForTest(runtime);
        if (!bound || !restored())
            return false;

        auto invalidEntry = formatterFragmentEntry;
        invalidEntry.fragments = []() -> std::span<const Fragment> {
            static const Fragment invalid[]{
                Libc_DiagnosticFormatter_C05841_Fragments().front(),
                {UINT32_MAX, &halt},
            };
            return invalid;
        };
        const Table invalid{GA2_DISC_NAME, "diagnostic-formatter.elf", 0u, &invalidEntry, 1u};
        const auto rejected = install(runtime, invalid, {.spec = formatterEntry.name, .fibers = true});
        if (rejected.errors.empty() || rejected.installed || !restored())
            return false;

        Entry entries[]{formatterFragmentEntry, formatterEntry};
        entries[1].name = "overlapping formatter continuation";
        entries[1].address = continuations.front().address;
        const Table conflicting{GA2_DISC_NAME, "diagnostic-formatter.elf", 0u, entries, std::size(entries)};
        const auto overlap = install(runtime, conflicting, {.spec = "all", .fibers = true});
        return !overlap.errors.empty() && !overlap.installed && restored();
    }

    bool checkRegisteredFormatter(PS2Runtime &runtime, uint8_t *ram)
    {
        constexpr CompleteCase inputs[]{
            {"registered", "registered"},
            {"[%#09x]/%c", "[0x000002a]/Z", {42u, 'Z'}},
            {"%+ld/%.0u", "+9223372036854775807/", {0x7fffffffffffffffull, 0u}},
            {"a%f/end", "", {std::bit_cast<uint64_t>(-0.005)}},
            {"%s(%p)", "ok(0x1234)", {kString, 0x1234u}},
            {"start:%s:%", "start:(null):", {}},
        };
        unsigned passed = 0u;
        for (const auto &input : inputs)
        {
            const bool park = std::string_view(input.format) == "registered";
            const auto wake = park ? FormatterWake::Emitter : FormatterWake::None;
            Outcome stock{}, native{}, checked{};
            const bool ran = runCompleteFormatter(runtime, ram, input, false, stock, false, UINT64_MAX, FormatterEntry::Stages, wake) &&
                             runCompleteFormatter(runtime, ram, input, true, native, false, UINT64_MAX, FormatterEntry::Registered, wake);
            const bool lockstep = park || runCompleteFormatter(runtime, ram, input, false, checked, false, UINT64_MAX, FormatterEntry::Lockstep);
            const bool registers = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            const bool emitted = stock.emitted == native.emitted && stock.emissionCount == native.emissionCount;
            const bool checkpoint = !park || (stock.parks > 0u && stock.parks == native.parks);
            if (ran && lockstep && registers && emitted && checkpoint &&
                stock.frame == native.frame && stock.cycles == native.cycles)
                ++passed;
            else
                std::fprintf(stderr, "%s registered formatter %s: ran %d lockstep %d regs %d emitted %d frame %d; parks %llu/%llu; cycles %llu/%llu\n",
                             GA2_DISC_NAME, input.format, ran, lockstep, registers, emitted, stock.frame == native.frame,
                             static_cast<unsigned long long>(stock.parks), static_cast<unsigned long long>(native.parks),
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s registered diagnostic formatter proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(inputs));
        return passed == std::size(inputs);
    }

    // Cross the payload length and the first padding byte on both sides.
    // The brackets expose missing or misplaced padding independently of the
    // stock/native comparison. A final integer checks the argument cursor.
    bool checkStringBoundaries(PS2Runtime &runtime, uint8_t *ram)
    {
        unsigned passed = 0;
        for (bool left : {false, true})
            for (unsigned width = 1; width <= 5; ++width)
                for (unsigned precision = 0; precision <= 4; ++precision)
                {
                    const std::string format = std::string(left ? "[%-" : "[%") + std::to_string(width) +
                                               "." + std::to_string(precision) + "s]/%u";
                    // Retail applies precision zero-fill even to strings. For
                    // example, "%.3s" emits "0ok" before field alignment.
                    const std::string text = std::string("ok").substr(0, precision);
                    const std::string value = std::string(precision - text.size(), '0') + text;
                    const std::string pad(width > value.size() ? width - value.size() : 0, ' ');
                    const std::string expected = "[" + (left ? value + pad : pad + value) + "]/7";
                    const CompleteCase input{format.c_str(), expected, {kString, 7u}};
                    Outcome stock{}, native{}, checked{};
                    const bool ran = runCompleteFormatter(runtime, ram, input, false, stock) &&
                        runCompleteFormatter(runtime, ram, input, true, native, false, UINT64_MAX, FormatterEntry::Registered) &&
                        runCompleteFormatter(runtime, ram, input, false, checked, false, UINT64_MAX, FormatterEntry::Lockstep);
                    bool correct = stock.emissionCount == expected.size() + 1u && stock.ctx.pc == kReturn &&
                                   low(stock.ctx, 29u) == kStack;
                    for (unsigned i = 0; i <= expected.size(); ++i)
                        correct &= static_cast<uint8_t>(stock.emitted[i].character) == static_cast<uint8_t>(expected[i]);
                    if (ran && correct && stock.frame == native.frame && stock.emitted == native.emitted &&
                        stock.emissionCount == native.emissionCount && stock.cycles == native.cycles &&
                        std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                        ++passed;
                    else
                        std::fprintf(stderr, "%s string boundary %s failed (ran %d expected %d)\n",
                                     GA2_DISC_NAME, format.c_str(), ran, correct);
                }
        std::printf("%s registered diagnostic string boundaries: %u/50\n", GA2_DISC_NAME, passed);
        return passed == 50u;
    }

    enum class FragmentProof { Literal, Mixed, LeftField, RightField, RadixCharacter, Decimal, Float, Registered, HelperWake };

    bool checkLiteralFragments(PS2Runtime &runtime, uint8_t *ram, FragmentProof proof = FragmentProof::Literal)
    {
        using namespace std::string_view_literals;
        constexpr CompleteCase literals[]{
            {"registered", "registered"}, {"x", "x"}, {"\xff?", "\xff?"},
        };
        constexpr CompleteCase mixedInputs[]{
            {"x%s", "x(null)", {}, 1u}, {"x%-7.3sY", "x(null)Y", {}, 1u},
            {"a%s:b%s/", "a(null):b(null)/"}, {"A%24", "A"},
        };
        constexpr CompleteCase leftInputs[]{
            {"x%-5sY", "xok   Y", {kString}},
            {"x%-1sY", "xokY", {kString}},
            {"x%-3.0sY", "x   Y", {kString}},
            {"x%-#7xY", "x0x2a   Y", {42u}},
            {"x%-6.4xY", "x000a  Y", {10u}},
            {"x%-.0xY", "xY"},
        };
        constexpr CompleteCase rightInputs[]{
            {"x%#08xY", "x0x00000bY", {11u}},
            {"x%08xY", "x0000000bY", {11u}},
            {"x%08.4xY", "x    000bY", {11u}},
            {"x%0#xY", "x0xbY", {11u}},
            {"x%0.4xY", "x000bY", {11u}},
            {"x%0xY", "xbY", {11u}},
            {"x%0.0xY", "xY"},
            {"x%8xY", "x       bY", {11u}},
            {"x%#xY", "x0xbY", {11u}},
            {"x%.4xY", "x000bY", {11u}},
            {"x%xY", "xbY", {11u}},
            {"x%.0xY", "xY"},
            {"x%05.2cY", "x0000QY", {'Q'}},
            {"x%4sY", "x  okY", {kString}},
            {"x%05.2sY", "x   okY", {kString}},
            {"x%05sY", "x000okY", {kString}},
        };
        constexpr CompleteCase radixCharacterInputs[]{
            {"x%#oY", "x010Y", {8u}},
            {"x%#.0oY", "xY"},
            {"x%hoY", "x7Y", {0x1234567880010007ull}},
            {"x%loY", "x1000000000000Y", {1ull << 36u}},
            {"x%#lXY", "x0XFEDCBA9876543210Y", {0xfedcba9876543210ull}},
            {"x%#hxY", "x0x9abcY", {0x123456789abcull}},
            {"x%#xY", "x0Y"},
            {"x%pY", "x0x89abcdefY", {0x0123456789abcdefull}},
            {"x%.0pY", "x0xY"},
            {"x%pY", "x0x0Y"},
            {"x%cY", std::string_view("x\0Y", 3)},
            {"x%%%Q", "x%Q"},
            {"x%\xff", "x\xff"},
            {"x%", "x"},
        };
        constexpr CompleteCase decimalInputs[]{
            {"x%dY", "x0Y"},
            {"x%.0dY", "xY"},
            {"x%+dY", "x+37Y", {37u}},
            {"x% dY", "x 37Y", {37u}},
            {"x%hdY", "x-7Y", {0xabcdfff9u}},
            // The magnitude still has bit 63 set, so the retail signed remainders are negative.
            {"x%ldY", "x-'..--).0-*(+,))+(0(Y", {0x8000000000000000ull}},
            {"x%+ldY", "x+9223372036854775807Y", {0x7fffffffffffffffull}},
            {"x%+06iY", "x+00012Y", {12u}},
            {"x%-6.4dY", "x-0012 Y", {0xfffffff4u}},
            {"x%uY", "x0Y"},
            {"x%.0uY", "xY"},
            {"x%huY", "x65535Y", {0x1234ffffu}},
            {"x%uY", "x4294967295Y", {UINT32_MAX}},
            {"x%luY", "x18446744073709551615Y", {UINT64_MAX}},
            {"x%06.4uY", "x  0042Y", {42u}},
            {"x%d/%uY", "x-19/26Y", {0xffffffedu, 26u}},
        };
        constexpr CompleteCase floatInputs[]{
            {"x%fY", "x0Y"},
            {"x%eY", "x0Y", {0x8000000000000000ull}},
            {"x%fY", "x0Y", {1u}},
            {"x%fY", "x0.0\0e+0\0Y"sv, {std::bit_cast<uint64_t>(0.5)}},
            {"x%eY", "x-0.0\0e+0\0Y"sv, {std::bit_cast<uint64_t>(-0.5)}},
            {"x%eY", "x0.0\0e-2\0Y"sv, {std::bit_cast<uint64_t>(0.005)}},
            {"x%fY", "x-0.0\0e-2\0Y"sv, {std::bit_cast<uint64_t>(-0.005)}},
            {"x%fY", "x0.0\0e+1\0Y"sv, {std::bit_cast<uint64_t>(1.0)}},
            {"x%eY", "x0.0\0e+5\0Y"sv, {std::bit_cast<uint64_t>(32768.0)}},
            {"x%f/%dY", "x0.0\0e+0\0/37Y"sv, {std::bit_cast<uint64_t>(0.5), 37u}},
            {"x%f:%eY", "x0.0\0e+1\0:-0.0\0e+0\0Y"sv,
             {std::bit_cast<uint64_t>(2.5), std::bit_cast<uint64_t>(-0.5)}},
        };
        constexpr CompleteCase registeredInputs[]{
            {"registered", "registered"},
            {"x%-7.3sY", "x(null)Y", {}, 1u},
            {"x%-5sY", "xok   Y", {kString}},
            {"x%#08xY", "x0x00000bY", {11u}},
            {"x%d/%uY", "x-19/26Y", {0xffffffedu, 26u}},
            {"x%f/%dY", "x0.0\0e+0\0/37Y"sv, {std::bit_cast<uint64_t>(0.5), 37u}},
        };
        constexpr CompleteCase helperWakeInputs[]{
            {"x%+dY", "x+37Y", {37u}, UINT32_MAX, 180u},
            {"x%huY", "x65535Y", {0x1234ffffu}, UINT32_MAX, 156u},
            {"x%fY", "x0Y", {}, UINT32_MAX, 100u},
            {"x%fY", "x0.0\0e+0\0Y"sv, {std::bit_cast<uint64_t>(0.5)}, UINT32_MAX, 100u},
            {"x%eY", "x-0.0\0e+0\0Y"sv, {std::bit_cast<uint64_t>(-0.5)}, UINT32_MAX, 140u},
        };
        std::span<const CompleteCase> inputs = literals;
        const char *name = "literal";
        switch (proof)
        {
        case FragmentProof::Literal: break;
        case FragmentProof::Mixed: inputs = mixedInputs; name = "mixed"; break;
        case FragmentProof::LeftField: inputs = leftInputs; name = "left field"; break;
        case FragmentProof::RightField: inputs = rightInputs; name = "right field"; break;
        case FragmentProof::RadixCharacter: inputs = radixCharacterInputs; name = "radix and character"; break;
        case FragmentProof::Decimal: inputs = decimalInputs; name = "decimal"; break;
        case FragmentProof::Float: inputs = floatInputs; name = "floating-point"; break;
        case FragmentProof::Registered: inputs = registeredInputs; name = "registered backedge"; break;
        case FragmentProof::HelperWake: inputs = helperWakeInputs; name = "registered helper wake"; break;
        }
        unsigned passed = 0u;
        for (const auto &input : inputs)
        {
            Outcome stock{}, native{};
            const auto nativeEntry = proof == FragmentProof::Registered || proof == FragmentProof::HelperWake
                ? FormatterEntry::Registered : FormatterEntry::Stages;
            const bool ran = runCompleteFormatter(runtime, ram, input, false, stock, false, UINT64_MAX,
                                                  FormatterEntry::Stages, FormatterWake::Backedge) &&
                             runCompleteFormatter(runtime, ram, input, true, native, false, UINT64_MAX,
                                                  nativeEntry, FormatterWake::Backedge);
            const bool emitted = stock.emissionCount == input.output.size() + 1u &&
                                 stock.emissionCount == native.emissionCount && stock.emitted == native.emitted;
            bool expected = emitted;
            for (unsigned index = 0; index < input.output.size(); ++index)
                expected &= static_cast<uint8_t>(stock.emitted[index].character) == static_cast<uint8_t>(input.output[index]);
            expected &= stock.emitted[input.output.size()].character == 0u;
            const bool registers = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            if (proof == FragmentProof::Float)
            {
                // The fixture logs nested calls through the staged formatter's table.
                const auto outerCall = [](const auto &ctx) { return low(ctx, 29u) == kStack - 0x120u; };
                std::erase_if(stock.signedCalls, outerCall);
                std::erase_if(native.signedCalls, outerCall);
            }
            const bool calls = proof != FragmentProof::Float || std::equal(stock.signedCalls.begin(), stock.signedCalls.end(),
                native.signedCalls.begin(), native.signedCalls.end(), [](const auto &a, const auto &b) {
                    return std::memcmp(&a, &b, sizeof(a)) == 0;
                });
            if (ran && expected && registers && calls && stock.frame == native.frame &&
                stock.parks > 0u && stock.parks == native.parks && stock.cycles == native.cycles)
                ++passed;
            else
                std::fprintf(stderr, "%s backedge %s fragment %s: ran %d emitted %d regs %d frame %d calls %d; parks %llu/%llu; cycles %llu/%llu\n",
                             GA2_DISC_NAME, name, input.format, ran, emitted, registers, stock.frame == native.frame, calls,
                             static_cast<unsigned long long>(stock.parks), static_cast<unsigned long long>(native.parks),
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic %s fragment proof: %u/%zu\n", GA2_DISC_NAME, name,
                    passed, inputs.size());
        return passed == std::size(inputs);
    }

    bool checkCompleteFormatter(PS2Runtime &runtime, uint8_t *ram)
    {
        constexpr CompleteCase inputs[]{
            {"", ""}, {"abc", "abc"}, {"a%#x:%s/%c", "a0x2a:ok/Z", {42u, kString, 'Z'}},
            {"%%tail", "%tail"}, {"%-#7x!", "0x2a   !", {42u}},
            {"lead/%s/end", "lead/(null)/end", {}, 5u}, {"A%", "A"}, {"%", ""}, {"X%02", "X"},
            {"[%.*s]!", "[ok]!", {2u, kString}}, {"\xff?", "\xff?"},
            {"%u", "0"}, {"%.0u", ""}, {"%u", "9", {9u}}, {"%u", "10", {10u}},
            {"%u", "4294967295", {UINT64_MAX}}, {"%lu", "18446744073709551615", {UINT64_MAX}},
            {"%lu", "42949672960", {42949672960ull}}, {"%hu", "65535", {UINT64_MAX}},
            {"%08u", "00000042", {42u}}, {"%08.5u", "   00042", {42u}},
            {"%-8.5u", "00042   ", {42u}}, {"%u/%#u/%x", "42/123/a", {42u, 123u, 10u}},
            {"%d", "0"}, {"%.0d", ""}, {"%+.0d", "+"}, {"% d", " 42", {42u}},
            {"%+ d", "+42", {42u}}, {"%+d", "-42", {static_cast<uint64_t>(-42ll)}},
            {"%i", "2147483647", {2147483647u}}, {"%d", "-2147483648", {0x80000000u}},
            {"%hd", "-32768", {0x8000u}}, {"%ld", "9223372036854775807", {0x7fffffffffffffffull}},
            {"%ld", "-'..--).0-*(+,))+(0(", {0x8000000000000000ull}},
            {"%+07d", "+000042", {42u}}, {"%-7.4d", "-0042  ", {static_cast<uint64_t>(-42ll)}},
            {"%d/%u/%x", "-42/123/a", {static_cast<uint64_t>(-42ll), 123u, 10u}},
            {"%.*i", "-00042", {5u, static_cast<uint64_t>(-42ll)}},
            {"%f", "0"}, {"%e", "0", {0x8000000000000000ull}},
            {"a%08.3f/%x", "a0/a", {1u, 10u}}, {"[%.0e]", "[0]", {0x0010000000000000ull}},
        };
        unsigned passed = 0u;
        for (const auto &input : inputs)
        {
            Outcome stock{}, native{};
            const bool ran = runCompleteFormatter(runtime, ram, input, false, stock) &&
                             runCompleteFormatter(runtime, ram, input, true, native);
            bool expected = stock.emissionCount == input.output.size() + 1u && stock.ctx.pc == kReturn &&
                            low(stock.ctx, 29u) == kStack;
            int64_t count = 0;
            for (unsigned index = 0u; index <= input.output.size(); ++index)
            {
                const bool terminator = index == input.output.size();
                const auto &event = stock.emitted[index];
                expected &= event.context == kMemoryCursor && event.remaining == kStack - 0x120u + 0x40u &&
                            static_cast<uint8_t>(event.character) == (terminator ? 0u : static_cast<uint8_t>(input.output[index]));
                if (!terminator && (index < input.nullStart || index - input.nullStart >= 6u))
                    count += index % 2u == 0u ? 2 : -1;
            }
            expected &= low(stock.ctx, 2u) == static_cast<uint64_t>(count);
            const bool frameEqual = stock.frame == native.frame;
            const bool emittedEqual = stock.emitted == native.emitted && stock.emissionCount == native.emissionCount;
            const bool contextEqual = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            const bool callsEqual = std::equal(stock.signedCalls.begin(), stock.signedCalls.end(),
                native.signedCalls.begin(), native.signedCalls.end(), [](const auto &a, const auto &b) {
                    return std::memcmp(&a, &b, sizeof(a)) == 0;
                });
            if (ran && expected && frameEqual && emittedEqual && contextEqual && callsEqual && stock.cycles == native.cycles)
                ++passed;
            else
                std::fprintf(stderr, "%s complete format %s: ran %d expected %d frame %d callbacks %d context %d calls %d; cycles %llu/%llu\n",
                             GA2_DISC_NAME, input.format, ran, expected, frameEqual, emittedEqual, contextEqual, callsEqual,
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic complete stock proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(inputs));
        return passed == std::size(inputs);
    }

    bool checkFloatCallBoundary(PS2Runtime &runtime, uint8_t *ram)
    {
        struct Case { uint64_t argument, widened; };
        constexpr Case inputs[]{
            {0x3ff0000010000000ull, 0x3ff0000000000000ull}, {0xc004000000000000ull, 0xc004000000000000ull},
            {0x4004000000000000ull, 0x4004000000000000ull}, {0x7ff0000000000000ull, 0x47f0000000000000ull},
        };
        unsigned passed = 0u;
        for (const auto &input : inputs)
        {
            const CompleteCase format{"A%f!", "A", {input.argument}};
            Outcome stock{}, native{};
            const bool ran = runCompleteFormatter(runtime, ram, format, false, stock, true) &&
                             runCompleteFormatter(runtime, ram, format, true, native, true);
            if (ran && stock.ctx.pc == kC05841StockEntry + 0x588u && low(stock.ctx, 7u) == input.widened &&
                stock.emissionCount == 1u && stock.emitted == native.emitted && stock.emissionCount == native.emissionCount &&
                stock.frame == native.frame && stock.cycles == native.cycles &&
                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
                std::fprintf(stderr, "%s float call input %016llx: ran %d, values %016llx/%016llx, cycles %llu/%llu\n",
                             GA2_DISC_NAME, static_cast<unsigned long long>(input.argument), ran,
                             static_cast<unsigned long long>(low(stock.ctx, 7u)), static_cast<unsigned long long>(low(native.ctx, 7u)),
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic float call proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(inputs));
        return passed == std::size(inputs);
    }

    bool checkSignedDecimalArithmetic(PS2Runtime &runtime, uint8_t *ram)
    {
        constexpr int64_t inputs[]{
            0, 1, 9, 10, -1, -10, -19, INT32_MAX, INT32_MIN, 0x9ffffffffll, 0xa00000000ll,
            -0xa00000000ll, INT64_MAX, INT64_MIN, INT64_MIN + 1,
        };
        const auto runArithmetic = [&](int64_t numerator, bool remainder, bool native, Outcome &out) {
            std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
            if (!registerSignedDivision(runtime, native) || !runtime.registerFunction(kReturn, &halt))
                return false;
            for (unsigned value = 0; value < 256u; ++value)
            {
                ram[kTerminalStockSignedQuotientTable + value] = static_cast<uint8_t>(std::bit_width(value));
                ram[kTerminalStockSignedRemainderTable + value] = static_cast<uint8_t>(std::bit_width(value));
            }
            std::memset(ram + kStack - out.frame.size(), kGuard, out.frame.size());
            R5900Context ctx{};
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
            ctx.hi = 0x9341u;
            ctx.lo = 0x7272u;
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<uint64_t>(numerator));
            ::ga2::abi::setScalarReg(ctx.r[5], 10u);
            ::ga2::abi::setScalarReg(ctx.r[29], kStack);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ctx.pc = remainder ? kTerminalStockSignedRemainderEntry : kTerminalStockSignedQuotientEntry;
            auto &scheduler = runtime.eeScheduler();
            scheduler.reset(ram, ctx);
            scheduler.bindMainContextForSyscall(ctx, ram);
            start = scheduler.eeCycleCount();
            capture = &out;
            scheduler.run();
            capture = nullptr;
            return out.halted;
        };
        unsigned passed = 0u;
        for (const auto numerator : inputs)
        {
            for (const bool remainder : {false, true})
            {
                Outcome stock{}, native{};
                const bool ran = runArithmetic(numerator, remainder, false, stock) &&
                                 runArithmetic(numerator, remainder, true, native);
                const auto expected = static_cast<uint64_t>(remainder ? numerator % 10 : numerator / 10);
                const bool frame = stock.frame == native.frame;
                const bool context = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
                if (ran && low(stock.ctx, 2u) == expected && context && frame && stock.cycles == native.cycles)
                {
                    ++passed;
                    continue;
                }
                std::fprintf(stderr, "%s signed decimal %s %lld: ran %d frame %d context %d; cycles %llu/%llu\n",
                             GA2_DISC_NAME, remainder ? "remainder" : "quotient", static_cast<long long>(numerator),
                             ran, frame, context, static_cast<unsigned long long>(stock.cycles),
                             static_cast<unsigned long long>(native.cycles));
                for (unsigned reg = 0; reg < 32u; ++reg)
                    if (low(stock.ctx, reg) != low(native.ctx, reg))
                        std::fprintf(stderr, " r%u=%llx/%llx", reg, static_cast<unsigned long long>(low(stock.ctx, reg)),
                                     static_cast<unsigned long long>(low(native.ctx, reg)));
                std::fprintf(stderr, "\n");
            }
        }
        std::printf("%s diagnostic signed arithmetic proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(inputs) * 2u);
        return passed == std::size(inputs) * 2u;
    }

    bool checkFloatOutput(PS2Runtime &runtime, uint8_t *ram)
    {
        using namespace std::string_view_literals;
        struct Case { const char *format; double argument; std::string_view output; uint64_t count{UINT64_MAX}; };
        constexpr Case inputs[]{
            {"%f", 0.5, "0.0\0e+0\0\0"sv},
            {"%e", -0.5, "-0.0\0e+0\0\0"sv},
            {"%e", 0.005, "0.0\0e-2\0\0"sv},
            {"%f", -0.005, "-0.0\0e-2\0\0"sv},
            {"%f", 1.0, "0.0\0e+1\0\0"sv},
            {"%e", 32768.0, "0.0\0e+5\0\0"sv},
            {"A%fZ", 2.5, "A0.0\0e+1\0Z\0"sv},
            {"%f", -2.5, "\0"sv, 0u},
        };
        unsigned passed = 0u;
        for (const auto &input : inputs)
        {
            const CompleteCase format{input.format, {}, {std::bit_cast<uint64_t>(input.argument)}};
            Outcome stock{}, native{};
            const bool ran = runCompleteFormatter(runtime, ram, format, false, stock, false, input.count) &&
                             runCompleteFormatter(runtime, ram, format, true, native, false, input.count);
            bool expected = stock.emissionCount == input.output.size() && stock.ctx.pc == kReturn;
            for (unsigned index = 0; index < input.output.size(); ++index)
                expected &= static_cast<uint8_t>(stock.emitted[index].character) == static_cast<uint8_t>(input.output[index]);
            const bool emitted = stock.emissionCount == native.emissionCount && stock.emitted == native.emitted;
            const bool frame = stock.frame == native.frame;
            const bool regs = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            const bool calls = std::equal(stock.signedCalls.begin(), stock.signedCalls.end(),
                native.signedCalls.begin(), native.signedCalls.end(), [](const auto &a, const auto &b) {
                    return std::memcmp(&a, &b, sizeof(a)) == 0;
                });
            if (ran && expected && emitted && frame && regs && calls && stock.cycles == native.cycles)
            {
                ++passed;
                continue;
            }
            std::fprintf(stderr, "%s float output %g: ran %d expected %d emitted %d frame %d regs %d calls %d; cycles %llu/%llu\n",
                         GA2_DISC_NAME, input.argument, ran, expected, emitted, frame, regs, calls,
                         static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
            if (!expected)
                for (unsigned index = 0; index < stock.emissionCount; ++index)
                    std::fprintf(stderr, " %02x", static_cast<uint8_t>(stock.emitted[index].character));
            if (!frame)
            {
                const auto first = std::mismatch(stock.frame.begin(), stock.frame.end(), native.frame.begin());
                std::fprintf(stderr, " frame first at %zx: %02x/%02x",
                             static_cast<size_t>(first.first - stock.frame.begin()), *first.first, *first.second);
            }
            if (!regs)
                for (unsigned reg = 0; reg < 32u; ++reg)
                    if (low(stock.ctx, reg) != low(native.ctx, reg))
                        std::fprintf(stderr, " r%u=%llx/%llx", reg,
                                     static_cast<unsigned long long>(low(stock.ctx, reg)),
                                     static_cast<unsigned long long>(low(native.ctx, reg)));
            std::fprintf(stderr, "\n");
        }
        std::printf("%s diagnostic float output proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(inputs));
        return passed == std::size(inputs);
    }

    bool checkFloatConversions(PS2Runtime &runtime, uint8_t *ram)
    {
        struct CastCase { uint64_t input, expected; bool extend; };
        constexpr CastCase inputs[]{
            {0, 0, true}, {0x80000000u, 0x8000000000000000ull, true},
            {0x3f800000u, 0x3ff0000000000000ull, true}, {0xbf800001u, 0xbff0000020000000ull, true},
            {0x00800000u, 0x3810000000000000ull, true}, {0x00000001u, 0, true},
            {0x7f7fffffu, 0x47efffffe0000000ull, true}, {0x7fc00000u, 0x47f8000000000000ull, true},
            {0, 0, false}, {0x8000000000000000ull, 0x80000000u, false},
            {0x3ff0000010000000ull, 0x3f800000u, false}, {0xbff0000020000000ull, 0xbf800001u, false},
            {0xc004000000000000ull, 0xc0200000u, false}, {0x3810000000000000ull, 0x00800000u, false},
            {0x0010000000000000ull, 0, false}, {0x0000000000000001ull, 0, false},
            {0x7ff0000000000000ull, 0x7f800000u, false}, {0xfff8000000000001ull, 0xff800000u, false},
        };
        const auto runCast = [&](const CastCase &input, Outcome &out, bool native) {
            std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
            for (const auto &binding : kC05801StockBindings)
                if (!runtime.registerFunction(binding.pc, binding.function))
                    return false;
            const uint32_t entry = input.extend ? kAddr_Libgcc_extendsfdf2 : kAddr_Libgcc_truncdfsf2;
            const auto stockFunction = input.extend ? kTerminalStockExtend : kTerminalStockTruncate;
            const auto nativeFunction = input.extend ? &::ga2::abi::runNative<&Libgcc_Extendsfdf2GuestEffects>
                                                      : &::ga2::abi::runNative<&Libgcc_Truncdfsf2GuestEffects>;
            if (!runtime.registerFunction(entry, native ? nativeFunction : stockFunction) ||
                !runtime.registerFunction(kReturn, &halt))
                return false;
            std::memset(ram + kStack - out.frame.size(), kGuard, out.frame.size());
            R5900Context ctx{};
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
            if (input.extend)
                ctx.f[12] = std::bit_cast<float>(static_cast<uint32_t>(input.input));
            else
                ::ga2::abi::setScalarReg(ctx.r[4], input.input);
            ::ga2::abi::setScalarReg(ctx.r[29], kStack);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ctx.pc = entry;
            auto &scheduler = runtime.eeScheduler();
            scheduler.reset(ram, ctx);
            scheduler.bindMainContextForSyscall(ctx, ram);
            start = scheduler.eeCycleCount();
            capture = &out;
            scheduler.run();
            capture = nullptr;
            return out.halted;
        };
        unsigned passed = 0u;
        for (const auto &input : inputs)
        {
            Outcome stock{}, native{};
            const bool ran = runCast(input, stock, false) && runCast(input, native, true);
            const auto value = input.extend ? low(stock.ctx, 2u) : std::bit_cast<uint32_t>(stock.ctx.f[0]);
            if (ran && value == input.expected && stock.frame == native.frame && stock.cycles == native.cycles &&
                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
                std::fprintf(stderr, "%s float %s input %016llx: ran %d, result %016llx expected %016llx, frame %d, cycles %llu/%llu\n",
                             GA2_DISC_NAME, input.extend ? "extend" : "truncate", static_cast<unsigned long long>(input.input),
                             ran, static_cast<unsigned long long>(value), static_cast<unsigned long long>(input.expected),
                             stock.frame == native.frame, static_cast<unsigned long long>(stock.cycles),
                             static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic float conversion proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(inputs));
        return passed == std::size(inputs);
    }

    bool checkDirectives(PS2Runtime &runtime, uint8_t *ram, bool fragments = false)
    {
        unsigned passed = 0u;
        for (unsigned index = 0; index < std::size(directiveCases); ++index)
        {
            const auto &input = directiveCases[index];
            Outcome stock{}, native{};
            const bool parkDigits = fragments && std::string_view(input.format) == "%4294967296u";
            const bool ran = runDirective(runtime, ram, input, false, stock, nullptr, nullptr, false, false, fragments, parkDigits) &&
                             runDirective(runtime, ram, input, true, native, nullptr, nullptr, false, false, fragments, parkDigits);
            uint32_t width{};
            std::memcpy(&width, stock.frame.data() + stock.frame.size() - 0x120u + 0x50u, sizeof(width));
            const bool expected = stock.ctx.pc == kC05841StockEntry + input.offset &&
                                  low(stock.ctx, 22u) == kFormat + input.cursor && low(stock.ctx, 21u) == input.flags &&
                                  low(stock.ctx, 8u) == static_cast<uint64_t>(input.precision) &&
                                  low(stock.ctx, 30u) == kFormatArgs + (input.consumedArgument ? 8u : 0u) &&
                                  width == input.width;
            if (ran && expected && stock.cycles == native.cycles && stock.frame == native.frame &&
                stock.parks == native.parks && (!parkDigits || stock.parks > 0u) &&
                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
                std::fprintf(stderr, "%s diagnostic directive %u: ran %d, expected %d; pc %x/%x, cursor %llu, cycles %llu/%llu\n",
                             GA2_DISC_NAME, index, ran, expected, stock.ctx.pc, native.ctx.pc,
                             static_cast<unsigned long long>(low(stock.ctx, 22u) - kFormat),
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic directive %s proof: %u/%zu\n", GA2_DISC_NAME, fragments ? "fragment" : "stock",
                    passed, std::size(directiveCases));
        return passed == std::size(directiveCases);
    }

    bool checkRadices(PS2Runtime &runtime, uint8_t *ram)
    {
        unsigned passed = 0u;
        for (const auto &input : radixCases)
        {
            Outcome stock{}, native{};
            const DirectiveCase format{input.format, 0u, 0u, 0u, 0u};
            const bool ran = runDirective(runtime, ram, format, false, stock, &input) &&
                             runDirective(runtime, ram, format, true, native, &input);
            const auto *frame = stock.frame.data() + stock.frame.size() - 0x120u;
            const std::string_view digits(reinterpret_cast<const char *>(frame + 0x20u - input.digits.size()), input.digits.size());
            const std::string_view prefix(reinterpret_cast<const char *>(frame + 0x20u), input.prefix.size());
            uint32_t prefixLength{};
            std::memcpy(&prefixLength, frame + 0x54u, sizeof(prefixLength));
            const bool expected = stock.ctx.pc == kC05841StockEntry + 0x800u && digits == input.digits && prefix == input.prefix &&
                                  prefixLength == input.prefix.size() && low(stock.ctx, 4u) == input.digits.size() &&
                                  low(stock.ctx, 18u) == kStack - 0x120u + 0x20u - input.digits.size() &&
                                  low(stock.ctx, 30u) == kFormatArgs + 8u;
            if (ran && expected && stock.cycles == native.cycles && stock.frame == native.frame &&
                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
                std::fprintf(stderr, "%s diagnostic radix %s %016llx: ran %d, expected %d; pc %x/%x, cycles %llu/%llu\n",
                             GA2_DISC_NAME, input.format, static_cast<unsigned long long>(input.value), ran, expected,
                             stock.ctx.pc, native.ctx.pc, static_cast<unsigned long long>(stock.cycles),
                             static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic radix stock proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(radixCases));
        return passed == std::size(radixCases);
    }

    bool checkTextConversions(PS2Runtime &runtime, uint8_t *ram, bool fragments = false)
    {
        unsigned passed = 0u, total = 0u;
        for (unsigned n = 0u; n < std::size(textCases); ++n)
        {
            const auto &input = textCases[n];
            Outcome stock{}, native{};
            const DirectiveCase format{input.format, 0u, 0u, 0u, 0u};
            const auto spec = std::string_view(input.format);
            const bool fromString = spec.ends_with('s');
            if (fragments && (!fromString || !input.text))
                continue;
            ++total;
            const bool parkScan = fragments && n == 0u;
            const unsigned slots = spec.find('*') != std::string_view::npos ? 2u :
                                   (fromString || spec.ends_with('c') ? 1u : 0u);
            const bool ran = runDirective(runtime, ram, format, false, stock, nullptr, &input, false, false, fragments, parkScan) &&
                             runDirective(runtime, ram, format, true, native, nullptr, &input, false, false, fragments, parkScan);
            bool expected = stock.ctx.pc == kC05841StockEntry + input.offset && low(stock.ctx, 30u) == kFormatArgs + 8u * slots;
            if (input.offset == 0x800u)
            {
                constexpr uint32_t scratch = kStack - 0x120u + 0x1fu;
                const auto begin = fromString ? kString : scratch;
                const auto *bytes = fromString ? ram + begin : stock.frame.data() + stock.frame.size() - (kStack - begin);
                const std::string_view actual(reinterpret_cast<const char *>(bytes), input.span.size());
                expected = expected && low(stock.ctx, 4u) == input.span.size() && low(stock.ctx, 18u) == begin &&
                           actual == input.span;
            }
            if (ran && expected && stock.cycles == native.cycles && stock.frame == native.frame &&
                (!fragments || (stock.parks == native.parks && (!parkScan || stock.parks > 0u))) &&
                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
                std::fprintf(stderr, "%s diagnostic text %u: ran %d expected %d pc %x/%x, parks %llu/%llu, cycles %llu/%llu\n",
                             GA2_DISC_NAME, n, ran, expected, stock.ctx.pc, native.ctx.pc,
                             static_cast<unsigned long long>(stock.parks), static_cast<unsigned long long>(native.parks),
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic text %s proof: %u/%u\n", GA2_DISC_NAME, fragments ? "fragment" : "stock", passed, total);
        return passed == total;
    }

    bool checkPadding(PS2Runtime &runtime, uint8_t *ram)
    {
        unsigned passed = 0u;
        for (const auto &input : paddingCases)
        {
            Outcome stock{}, native{};
            const DirectiveCase format{input.format, 0u, 0u, 0u, 0u};
            const RadixCase argument{input.format, input.value, {}, {}};
            const bool ran = runDirective(runtime, ram, format, false, stock, &argument, nullptr, true) &&
                             runDirective(runtime, ram, format, true, native, &argument, nullptr, true);
            int32_t width{};
            std::memcpy(&width, stock.frame.data() + stock.frame.size() - 0x120u + 0x50u, sizeof(width));
            const bool emits = input.offset != 0x59cu && input.offset != 0xcacu;
            const bool callback = !emits || (low(stock.ctx, 6u) == input.byte && low(stock.ctx, 4u) == kMemoryCursor &&
                                             low(stock.ctx, 3u) == kMemoryCallback);
            const bool expected = stock.ctx.pc == kC05841StockEntry + input.offset &&
                                  width == input.width && low(stock.ctx, 8u) == input.zeroes && callback;
            if (ran && expected && stock.cycles == native.cycles && stock.frame == native.frame &&
                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
            {
                std::fprintf(stderr, "%s diagnostic padding %s: ran %d expected %d pc %x/%x, cycles %llu/%llu\n",
                             GA2_DISC_NAME, input.format, ran, expected, stock.ctx.pc, native.ctx.pc,
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
                for (unsigned reg = 1u; reg < 32u; ++reg)
                    if (low(stock.ctx, reg) != low(native.ctx, reg))
                        std::fprintf(stderr, "r%u: %llx/%llx\n", reg, static_cast<unsigned long long>(low(stock.ctx, reg)),
                                     static_cast<unsigned long long>(low(native.ctx, reg)));
            }
        }
        std::printf("%s diagnostic padding stock proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(paddingCases));
        return passed == std::size(paddingCases);
    }

    bool checkPaddingFragments(PS2Runtime &runtime, uint8_t *ram)
    {
        struct RoutingCase
        {
            uint32_t flags, field, length, prefix;
            int32_t precision;
            uint32_t target;
            int32_t width;
            uint32_t padding, zeroes;
        };
        constexpr RoutingCase cases[]{
            {0x01, 7, 2, 2, -1, 0x888, 3, ' ', 0},
            {0x01, 6, 1, 0,  4, 0x8cc, 2, ' ', 3},
            {0x04, 8, 1, 2, -1, 0x9a0, 5, '0', 0},
            {0x04, 8, 1, 0, -1, 0x9ec, 7, '0', 0},
            {0x24, 8, 1, 0,  4, 0xa40, 4, ' ', 3},
            {0x04, 0, 1, 2, -1, 0xa40, -3, ' ', 0},
            {0x00, 8, 1, 0, -1, 0xb5c, 7, ' ', 0},
            {0x00, 0, 0, 0,  0, 0xb5c, 0, ' ', 0},
            {0x124, 5, 1, 0, 1, 0x9ec, 4, '0', 0},
            {0x124, 1, 2, 0, 2, 0xa40, -1, ' ', 0},
            {0x100, 3, 1, 0, 1, 0xb5c, 2, ' ', 0},
            {0x105, 5, 1, 0, 1, 0x8cc, 4, '0', 0},
        };
        const auto run = [&](const RoutingCase &input, bool native, Outcome &out) {
            constexpr uint32_t frame = kStack - 0x120u;
            std::memset(ram + kStack - out.frame.size(), kGuard, out.frame.size());
            ::ga2::store<uint32_t>(frame + 0x50u, input.field);
            ::ga2::store<uint32_t>(frame + 0x54u, input.prefix);
            std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
            for (const auto &binding : kC05801StockBindings)
                if (!runtime.registerFunction(binding.pc, binding.function))
                    return false;
            if (native)
                for (const uint32_t offset : {0x800u, 0x84cu, 0x868u, 0x86cu, 0x978u})
                    if (!runtime.registerFunction(kC05841StockEntry + offset,
                            &::ga2::abi::runNative<&Libc_AdvanceDiagnosticPaddingFragment>))
                        return false;
            for (const uint32_t offset : {0x888u, 0x8ccu, 0x9a0u, 0x9ecu, 0xa40u, 0xb5cu})
                if (!runtime.registerFunction(kC05841StockEntry + offset, &halt))
                    return false;
            R5900Context ctx{};
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
            ::ga2::abi::setScalarReg(ctx.r[4], input.length);
            ::ga2::abi::setScalarReg(ctx.r[8], static_cast<uint64_t>(input.precision));
            ::ga2::abi::setScalarReg(ctx.r[18], kString);
            ::ga2::abi::setScalarReg(ctx.r[19], input.flags & 1u);
            ::ga2::abi::setScalarReg(ctx.r[20], input.flags & 0x100u);
            ::ga2::abi::setScalarReg(ctx.r[21], input.flags);
            ::ga2::abi::setScalarReg(ctx.r[29], frame);
            ctx.pc = kC05841StockEntry + 0x800u;
            auto &scheduler = runtime.eeScheduler();
            scheduler.reset(ram, ctx);
            scheduler.bindMainContextForSyscall(ctx, ram);
            start = scheduler.eeCycleCount();
            capture = &out;
            scheduler.run();
            capture = nullptr;
            return out.halted;
        };
        unsigned passed = 0u;
        for (const auto &input : cases)
        {
            Outcome stock{}, native{};
            const bool ran = run(input, false, stock) && run(input, true, native);
            int32_t width{};
            std::memcpy(&width, stock.frame.data() + stock.frame.size() - 0x120u + 0x50u, sizeof(width));
            const bool expected = stock.ctx.pc == kC05841StockEntry + input.target &&
                                  width == input.width && low(stock.ctx, 7u) == input.padding && low(stock.ctx, 8u) == input.zeroes;
            if (ran && expected && stock.cycles == native.cycles && stock.parks == native.parks &&
                stock.frame == native.frame && std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
                std::fprintf(stderr, "%s padding routing flags %x width %u: ran %d expected %d pc %x/%x, cycles %llu/%llu\n",
                             GA2_DISC_NAME, input.flags, input.field, ran, expected, stock.ctx.pc, native.ctx.pc,
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic padding fragment proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(cases));
        return passed == std::size(cases);
    }

    bool checkEmission(PS2Runtime &runtime, uint8_t *ram)
    {
        unsigned passed = 0u;
        for (const auto &input : paddingCases)
        {
            Outcome stock{}, native{};
            const DirectiveCase format{input.format, 0u, 0u, 0u, 0u};
            const RadixCase argument{input.format, input.value, {}, {}};
            const bool ran = runDirective(runtime, ram, format, false, stock, &argument, nullptr, false, true) &&
                             runDirective(runtime, ram, format, true, native, &argument, nullptr, false, true);
            uint32_t count{};
            std::memcpy(&count, stock.frame.data() + stock.frame.size() - 0x120u + 0x58u, sizeof(count));
            const auto size = input.emitted.size();
            bool expected = stock.ctx.pc == kC05841StockEntry + 0xcacu && stock.emissionCount == size &&
                            count == 2u * ((size + 1u) / 2u) - size / 2u;
            for (unsigned n = 0; n < size; ++n)
            {
                const auto &event = stock.emitted[n];
                expected = expected && event.character == static_cast<uint8_t>(input.emitted[n]) &&
                           event.context == kMemoryCursor && event.remaining == kStack - 0x120u + 0x40u;
            }
            if (ran && expected && stock.cycles == native.cycles && stock.frame == native.frame &&
                stock.emitted == native.emitted && stock.emissionCount == native.emissionCount &&
                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0)
                ++passed;
            else
            {
                std::fprintf(stderr, "%s diagnostic emission %s: ran %d expected %d pc %x/%x, cycles %llu/%llu, calls %u/%u\n",
                             GA2_DISC_NAME, input.format, ran, expected, stock.ctx.pc, native.ctx.pc,
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
                             stock.emissionCount, native.emissionCount);
                for (unsigned reg = 1u; reg < 32u; ++reg)
                    if (low(stock.ctx, reg) != low(native.ctx, reg))
                        std::fprintf(stderr, "r%u: %llx/%llx\n", reg, static_cast<unsigned long long>(low(stock.ctx, reg)),
                                     static_cast<unsigned long long>(low(native.ctx, reg)));
            }
        }
        std::printf("%s diagnostic emission stock proof: %u/%zu\n", GA2_DISC_NAME, passed, std::size(paddingCases));
        return passed == std::size(paddingCases);
    }

    const ::ga2::native::Entry emitEntry{
        "TerminalDiagnosticEmitterProof", 5843u, kC05843StockEntry, 0u,
        &::ga2::abi::callin<&Libc_EmitDiagnosticChar_C05843, 0u>,
        reinterpret_cast<void *>(&Libc_EmitDiagnosticChar_C05843), "", true};
    const ::ga2::native::Entry printEntry{
        "TerminalDiagnosticWrapperProof", 5849u, kC05849StockEntry, 0u,
        &::ga2::abi::callin<&Libc_PrintDiagnostic_C05849, 0u>,
        reinterpret_cast<void *>(&Libc_PrintDiagnostic_C05849), "Libc_DiagnosticFormatter_C05841", true};
    const ::ga2::native::Entry fractionEntry{
        "TerminalDiagnosticFractionProof", 5839u, kC05839StockEntry, 0u,
        &::ga2::abi::callin<&Libc_RoundDiagnosticFraction_C05839, 0u>,
        reinterpret_cast<void *>(&Libc_RoundDiagnosticFraction_C05839), "", true};
    const ::ga2::native::Entry bufferedEntry{
        "TerminalBufferedDiagnosticProof", 5842u, kC05842StockEntry, 0u,
        &::ga2::abi::callin<&Libc_EmitBufferedDiagnosticChar_C05842, 0u>,
        reinterpret_cast<void *>(&Libc_EmitBufferedDiagnosticChar_C05842), "", true};
    const ::ga2::native::Entry memoryEntry{
        "TerminalDiagnosticMemoryProof", 5841u, kMemoryCallback, 0u,
        &::ga2::abi::callin<&Libc_EmitDiagnosticMemoryChar, 0u>,
        reinterpret_cast<void *>(&Libc_EmitDiagnosticMemoryChar), "", true};
    const ::ga2::native::Entry entries[]{emitEntry, printEntry, fractionEntry, bufferedEntry, memoryEntry};
    const ::ga2::native::Table emitTable{GA2_DISC_NAME, "terminal-diagnostic-proof.elf", 0u, entries, std::size(entries)};
    const ::ga2::native::TableRegistrar emitRegistrar(emitTable);

    bool run(PS2Runtime &runtime, uint8_t *ram, const Case &input, Arm arm, Outcome &out,
             const char *root = nullptr, const FractionCase *fraction = nullptr, const BufferedCase *buffered = nullptr,
             const MemoryCase *memory = nullptr)
    {
        const bool memoryOutput = input.output == Output::MemoryList || input.output == Output::MemoryVariadic;
        const bool bufferedOutput = input.output == Output::BufferedList || input.output == Output::BufferedVariadic;
        const auto &leaf = memory || memoryOutput ? memoryEntry : (fraction ? fractionEntry :
                           (buffered || bufferedOutput ? bufferedEntry : emitEntry));
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        for (const auto &binding : kC05801StockBindings)
        {
            auto function = binding.function;
            if (arm == Arm::Native && binding.pc == leaf.address)
                function = leaf.thunk;
            if (arm == Arm::Native && memoryOutput &&
                (binding.pc == kMemoryCallback || binding.pc == kMemoryCallback + 0x14u ||
                 binding.pc == kMemoryCallback + 0x4cu))
                function = &::ga2::abi::runNative<&Libc_EmitDiagnosticMemoryEntry>;
            if (arm == Arm::Lockstep && (memory || memoryOutput) && binding.pc == kMemoryCallback)
                function = &stockMemorySample;
            if (!runtime.registerFunction(binding.pc, function))
                return false;
        }
        const auto diagnostic = arm == Arm::Native ? printEntry.thunk : kTerminalStockDiagnostic;
        if (!runtime.registerFunction(kReturn, &halt) ||
            (input.format && !runtime.registerFunction(kC05849StockEntry, diagnostic)))
            return false;
        std::memset(ram + kStack - out.frame.size(), kGuard, out.frame.size());

        R5900Context ctx{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[6], input.value);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = kC05843StockEntry;
        if (fraction)
        {
            ::ga2::abi::setScalarReg(ctx.r[4], fraction->bits);
            ctx.pc = kC05839StockEntry;
        }
        if (buffered)
        {
            ::ga2::store<int32_t>(kBufferedCount, buffered->initialCount);
            std::memset(ram + kBufferedText - 1u, 'x', out.buffer.size());
            ::ga2::abi::setScalarReg(ctx.r[6], buffered->value);
            ctx.pc = kC05842StockEntry;
        }
        if (memory)
        {
            ::ga2::store<uint32_t>(kMemoryCursor, kMemoryText);
            ::ga2::store<int32_t>(kMemoryRemaining, memory->remaining);
            std::memset(ram + kMemoryText - 1u, kGuard, out.memoryBytes.size());
            ::ga2::abi::setScalarReg(ctx.r[4], kMemoryCursor);
            ::ga2::abi::setScalarReg(ctx.r[5], kMemoryRemaining);
            ::ga2::abi::setScalarReg(ctx.r[6], memory->value);
            ctx.pc = kMemoryCallback;
        }
        if (input.format)
        {
            // Populate the two retail jump table entries used by these format strings.
            const uint32_t table = kFormatTables[GA2_DISC];
            ::ga2::store<uint32_t>(table + 4u * ('s' - ' '), kC05841StockEntry + 0x5a4u);
            ::ga2::store<uint32_t>(table + 4u * ('c' - ' '), kC05841StockEntry + 0x6e8u);
            std::memcpy(ram + kFormat, input.format, std::strlen(input.format) + 1u);
            std::memcpy(ram + kString, "ok", 3u);
            ::ga2::abi::setScalarReg(ctx.r[4], kFormat);
            ::ga2::abi::setScalarReg(ctx.r[5], kString);
            ::ga2::abi::setScalarReg(ctx.r[6], 'Z');
            ctx.cop0_status = input.interrupts ? ctx.cop0_status | kEie : ctx.cop0_status & ~kEie;
            ctx.pc = kC05849StockEntry;
            if (memoryOutput || bufferedOutput)
            {
                ::ga2::store<uint64_t>(kFormatArgs, kString);
                ::ga2::store<uint64_t>(kFormatArgs + 8u, 'Z');
            }
            if (memoryOutput)
            {
                const bool list = input.output == Output::MemoryList;
                std::memset(ram + kMemoryText - 1u, kGuard, out.outputBytes.size());
                ::ga2::abi::setScalarReg(ctx.r[4], kMemoryText);
                ::ga2::abi::setScalarReg(ctx.r[5], input.count);
                ::ga2::abi::setScalarReg(ctx.r[6], kFormat);
                ::ga2::abi::setScalarReg(ctx.r[7], list ? kFormatArgs : kString);
                ::ga2::abi::setScalarReg(ctx.r[8], 'Z');
                ctx.pc = list ? kC05845StockEntry : kC05846StockEntry;
            }
            if (bufferedOutput)
            {
                const bool list = input.output == Output::BufferedList;
                ::ga2::store<int32_t>(kBufferedCount, 0);
                std::memset(ram + kBufferedText - 1u, 'x', out.buffer.size());
                if (list)
                    ::ga2::abi::setScalarReg(ctx.r[5], kFormatArgs);
                ctx.pc = list ? kC05847StockEntry : kC05848StockEntry;
            }
        }
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        const bool compareWrapper = arm == Arm::WrapperLockstep;
        if (arm == Arm::Lockstep || compareWrapper)
        {
            ::ga2::diff::Config cfg;
            cfg.quiet = true;
            cfg.atExit = false;
            cfg.hold = true;
            cfg.exactCharge = true;
            if (root)
            {
                cfg.dir = root;
                cfg.recordPerFunction = input.format ? input.characters.size() + 1u : 1u;
            }
            std::string error;
            ::ga2::diff::resetResults();
            const char *spec = compareWrapper ? "TerminalDiagnosticWrapperProof,TerminalDiagnosticEmitterProof" : leaf.name;
            const auto installed = ::ga2::native::install(runtime, emitTable, {.spec = spec, .fibers = true});
            if (installed.installed != (compareWrapper ? 2u : 1u) || !::ga2::diff::activate(runtime, cfg, &error))
            {
                std::fprintf(stderr, "cannot configure diagnostic lockstep: %s\n", error.c_str());
                ::ga2::diff::deactivate();
                ::ga2::native::clearInstalledForTest(runtime);
                return false;
            }
        }
        if (input.parkBeforeFormatter)
            scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 20u);
        start = scheduler.eeCycleCount();
        capture = &out;
        scheduler.run();
        capture = nullptr;

        if (arm != Arm::Lockstep && !compareWrapper)
            return out.halted;
        const auto stats = ::ga2::diff::stats();
        const auto &entry = compareWrapper ? printEntry : leaf;
        const auto stat = std::find_if(stats.begin(), stats.end(), [&](const auto &row) { return row.name == entry.name; });
        const auto samples = input.format && !compareWrapper ? input.characters.size() + 1u : 1u;
        const bool passed = ::ga2::diff::mismatches().empty() && stat != stats.end() &&
                            stat->passed == samples && stat->nativeCharged == 0u;
        if (!passed)
        {
            std::fputs(::ga2::diff::summaryText().c_str(), stderr);
            for (const auto &mismatch : ::ga2::diff::mismatches())
                std::fprintf(stderr, "%s\n", mismatch.text.c_str());
        }
        ::ga2::diff::deactivate();
        ::ga2::native::clearInstalledForTest(runtime);
        ::ga2::g_arena = ram;
        return out.halted && passed;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        const auto &ctx = out.ctx;
        return low(ctx, 2u) == 1u && low(ctx, 29u) == kStack && ctx.pc == kReturn &&
               ctx.branch_pc == kC05843StockEntry + 0x20u && !ctx.in_delay_slot &&
               low(ctx, 4u) == (input.value == '\n' ? '\n' : input.value) &&
               (!input.count || low(ctx, 3u) == kTransmit);
    }

    bool checkPureReplay(const ::ga2::native::Entry &entry, const std::filesystem::path &directory)
    {
        unsigned count = 0u;
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            if (file.path().extension() != ".ga2fx")
                continue;
            ++count;
            ::ga2::diff::FixtureData fixture;
            if (!::ga2::diff::readFixture(file.path().string(), fixture, nullptr) ||
                fixture.function != entry.name || fixture.address != entry.address ||
                !fixture.reason.empty() || !fixture.effects.empty() ||
                !::ga2::diff::checkFixture(fixture).ok)
                return false;
            fixture.v0 ^= 1u;
            const auto corrupt = ::ga2::diff::checkFixture(fixture);
            if (corrupt.ok || corrupt.text.find("v0") == std::string::npos)
                return false;
        }
        return count == 1u;
    }

    bool checkFractions(PS2Runtime &runtime, uint8_t *ram, const char *root)
    {
        unsigned matched = 0u;
        constexpr Case blank{};
        for (unsigned n = 0u; n < std::size(fractionCases); ++n)
        {
            const auto &input = fractionCases[n];
            Outcome stock{}, native{}, locked{};
            const auto directory = root ? std::filesystem::path(root) / ("fraction-" + std::to_string(n))
                                        : std::filesystem::path{};
            if (root)
                std::filesystem::create_directories(directory);
            const bool direct = run(runtime, ram, blank, Arm::Stock, stock, nullptr, &input) &&
                                run(runtime, ram, blank, Arm::Native, native, nullptr, &input) &&
                                low(stock.ctx, 2u) == static_cast<uint64_t>(input.digits) &&
                                stock.frame == native.frame && stock.cycles == native.cycles &&
                                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            const bool lockstep = run(runtime, ram, blank, Arm::Lockstep, locked, root ? directory.c_str() : nullptr, &input);
            const bool replay = !root || (lockstep && checkPureReplay(fractionEntry, directory));
            ::ga2::g_arena = ram;
            if (direct && lockstep && replay)
                ++matched;
            else
                std::fprintf(stderr, "%s diagnostic fraction %016llx: direct %d, lockstep %d, replay %d (stock %lld, native %lld)\n",
                             GA2_DISC_NAME, static_cast<unsigned long long>(input.bits), direct, lockstep, replay,
                             static_cast<long long>(low(stock.ctx, 2u)), static_cast<long long>(low(native.ctx, 2u)));
        }
        std::printf("%s diagnostic fraction stock proof: %u/%zu\n", GA2_DISC_NAME, matched, std::size(fractionCases));
        return matched == std::size(fractionCases);
    }

    bool checkBufferedReplay(const BufferedCase &input, const std::filesystem::path &directory)
    {
        unsigned count = 0u;
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            if (file.path().extension() != ".ga2fx")
                continue;
            ++count;
            ::ga2::diff::FixtureData fixture;
            if (!::ga2::diff::readFixture(file.path().string(), fixture, nullptr) ||
                fixture.function != bufferedEntry.name || fixture.address != bufferedEntry.address ||
                !fixture.reason.empty() || fixture.effects.size() != input.sends)
                return false;
            for (unsigned index = 0u; index < input.sends; ++index)
            {
                const auto &effect = fixture.effects[index];
                if (effect.kind != ::ga2::diff::Effect::Syscall || effect.addr != 0x7cu ||
                    effect.args.empty() || effect.args[0] != 16u || effect.lo != input.lengths[index])
                    return false;
            }
            if (!::ga2::diff::checkFixture(fixture).ok)
                return false;
            fixture.v0 ^= 1u;
            const auto corrupt = ::ga2::diff::checkFixture(fixture);
            if (corrupt.ok || corrupt.text.find("v0") == std::string::npos)
                return false;
        }
        return count == 1u;
    }

    bool checkBuffered(PS2Runtime &runtime, uint8_t *ram, const char *root)
    {
        unsigned matched = 0u;
        constexpr Case blank{};
        for (unsigned n = 0u; n < std::size(bufferedCases); ++n)
        {
            const auto &input = bufferedCases[n];
            Outcome stock{}, native{}, locked{};
            auto expectedBuffer = stock.buffer;
            expectedBuffer.fill('x');
            if (input.characterOffset >= -1)
                expectedBuffer[input.characterOffset + 1] = static_cast<uint8_t>(input.value);
            if (input.terminatorOffset >= 0)
                expectedBuffer[input.terminatorOffset + 1] = 0u;
            if (input.sends == 2u)
                expectedBuffer[128] = 0u;
            const auto directory = root ? std::filesystem::path(root) / ("buffered-" + std::to_string(n))
                                        : std::filesystem::path{};
            if (root)
                std::filesystem::create_directories(directory);
            const bool direct = run(runtime, ram, blank, Arm::Stock, stock, nullptr, nullptr, &input) &&
                                run(runtime, ram, blank, Arm::Native, native, nullptr, nullptr, &input) &&
                                low(stock.ctx, 2u) == 1u && stock.bufferedCount == input.endCount &&
                                native.bufferedCount == input.endCount && stock.buffer == expectedBuffer &&
                                native.buffer == expectedBuffer && stock.frame == native.frame &&
                                stock.cycles == native.cycles && std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            const bool lockstep = run(runtime, ram, blank, Arm::Lockstep, locked, root ? directory.c_str() : nullptr,
                                      nullptr, &input);
            const bool replay = !root || (lockstep && checkBufferedReplay(input, directory));
            ::ga2::g_arena = ram;
            if (direct && lockstep && replay)
                ++matched;
            else
                std::fprintf(stderr, "%s buffered case %u: direct %d, lockstep %d, replay %d; cycles %llu/%llu\n",
                             GA2_DISC_NAME, n, direct, lockstep, replay, static_cast<unsigned long long>(stock.cycles),
                             static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s buffered diagnostic stock proof: %u/%zu\n", GA2_DISC_NAME, matched, std::size(bufferedCases));
        return matched == std::size(bufferedCases);
    }

    bool checkMemory(PS2Runtime &runtime, uint8_t *ram, const char *root)
    {
        unsigned matched = 0u;
        constexpr Case blank{};
        for (unsigned n = 0u; n < std::size(memoryCases); ++n)
        {
            const auto &input = memoryCases[n];
            Outcome stock{}, native{}, locked{};
            const std::array<uint8_t, 4> expected{kGuard, input.written, kGuard, kGuard};
            const auto matchesMemory = [&](const Outcome &out) {
                return low(out.ctx, 2u) == input.result && out.memoryCursor == kMemoryText + input.advance &&
                       out.memoryRemaining == input.remaining - input.advance && out.memoryBytes == expected;
            };
            const auto directory = root ? std::filesystem::path(root) / ("memory-" + std::to_string(n))
                                        : std::filesystem::path{};
            if (root)
                std::filesystem::create_directories(directory);
            const bool direct = run(runtime, ram, blank, Arm::Stock, stock, nullptr, nullptr, nullptr, &input) &&
                                run(runtime, ram, blank, Arm::Native, native, nullptr, nullptr, nullptr, &input) &&
                                matchesMemory(stock) && matchesMemory(native) && stock.frame == native.frame &&
                                stock.cycles == native.cycles && std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            const bool lockstep = run(runtime, ram, blank, Arm::Lockstep, locked, root ? directory.c_str() : nullptr,
                                      nullptr, nullptr, &input);
            const bool replay = !root || (lockstep && checkPureReplay(memoryEntry, directory));
            ::ga2::g_arena = ram;
            if (direct && lockstep && replay)
                ++matched;
            else
                std::fprintf(stderr, "%s memory case %u: direct %d, lockstep %d, replay %d; cycles %llu/%llu\n",
                             GA2_DISC_NAME, n, direct, lockstep, replay, static_cast<unsigned long long>(stock.cycles),
                             static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic memory stock proof: %u/%zu\n", GA2_DISC_NAME, matched, std::size(memoryCases));
        return matched == std::size(memoryCases);
    }

    bool checkOutputWrappers(PS2Runtime &runtime, uint8_t *ram)
    {
        unsigned matched = 0u;
        for (const auto &input : outputCases)
        {
            Outcome stock{}, native{}, checked{};
            const bool memory = input.output == Output::MemoryList || input.output == Output::MemoryVariadic;
            const auto expected = [&](const Outcome &out) {
                // The buffered wrapper's EIntr call replaces v0 when it restores EIE.
                const auto result = !memory && input.interrupts ? 0u : input.characters.size();
                if (out.ctx.pc != kReturn || low(out.ctx, 29u) != kStack || low(out.ctx, 2u) != result)
                    return false;
                if (memory)
                {
                    auto bytes = out.outputBytes;
                    bytes.fill(kGuard);
                    if (input.count)
                    {
                        const auto written = std::min<size_t>(input.count - 1u, input.characters.size());
                        std::copy_n(input.characters.begin(), written, bytes.begin() + 1u);
                        bytes[written + 1u] = 0u;
                    }
                    return bytes == out.outputBytes;
                }
                auto bytes = out.buffer;
                bytes.fill('x');
                std::copy(input.characters.begin(), input.characters.end(), bytes.begin() + 1u);
                const bool sent = input.characters.ends_with('\n');
                if (sent)
                    bytes[input.characters.size() + 1u] = 0u;
                return bytes == out.buffer && out.bufferedCount == (sent ? 0 : static_cast<int32_t>(input.characters.size())) &&
                       ((out.ctx.cop0_status & kEie) != 0u) == input.interrupts;
            };
            const bool stockOk = run(runtime, ram, input, Arm::Stock, stock) && expected(stock);
            const bool nativeOk = run(runtime, ram, input, Arm::Native, native) && expected(native);
            const bool direct = stockOk && nativeOk && stock.frame == native.frame && stock.cycles == native.cycles &&
                                std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            const bool lockstep = run(runtime, ram, input, Arm::Lockstep, checked) && expected(checked);
            if (direct && lockstep)
                ++matched;
            else
                std::fprintf(stderr, "%s %s: stock %d, native %d, direct %d, lockstep %d; v0 %llu/%llu, cycles %llu/%llu\n",
                             GA2_DISC_NAME, input.name, stockOk, nativeOk, direct, lockstep,
                             static_cast<unsigned long long>(low(stock.ctx, 2u)), static_cast<unsigned long long>(low(native.ctx, 2u)),
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s diagnostic output wrapper stock proof: %u/%zu\n", GA2_DISC_NAME, matched, std::size(outputCases));
        return matched == std::size(outputCases);
    }

    bool checkReplay(const Case &input, const std::filesystem::path &directory)
    {
        unsigned fixtures = 0;
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            if (file.path().extension() != ".ga2fx")
                continue;
            ++fixtures;
            ::ga2::diff::FixtureData fixture;
            std::string error;
            if (!::ga2::diff::readFixture(file.path().string(), fixture, &error))
            {
                std::fprintf(stderr, "%s\n", error.c_str());
                return false;
            }
            if (fixture.function != emitEntry.name || fixture.address != emitEntry.address ||
                !fixture.reason.empty() || fixture.effects.size() != input.count * 2u)
                return false;
            for (unsigned n = 0; n < input.count; ++n)
            {
                const auto &read = fixture.effects[2u * n];
                const auto &write = fixture.effects[2u * n + 1u];
                if (read.kind != ::ga2::diff::Effect::Load || read.addr != kStatus || read.bytes != 4u ||
                    (read.lo & 0x8000u) || write.kind != ::ga2::diff::Effect::Store ||
                    write.addr != kTransmit || write.bytes != 1u || write.lo != input.bytes[n])
                    return false;
            }
            auto result = ::ga2::diff::checkFixture(fixture);
            if (!result.ok)
            {
                std::fprintf(stderr, "%s\n", result.text.c_str());
                return false;
            }
            if (!input.count)
                continue;

            // Model the ready bit after a single busy read using the real
            // fixture's device effects. Both polls must be consumed.
            auto busy = fixture.effects.front();
            busy.lo |= 0x8000u;
            fixture.effects.insert(fixture.effects.begin(), busy);
            result = ::ga2::diff::checkFixture(fixture);
            if (!result.ok)
            {
                std::fprintf(stderr, "%s\n", result.text.c_str());
                return false;
            }
            fixture.effects[2].lo ^= 1u;
            const auto corrupted = ::ga2::diff::checkFixture(fixture);
            if (corrupted.ok || corrupted.text.find("store") == std::string::npos)
            {
                std::fprintf(stderr, "diagnostic output corrupt control: %s\n", corrupted.text.c_str());
                return false;
            }
        }
        return fixtures == 1u;
    }
    bool checkFormatterEffects(std::string_view characters, const std::filesystem::path &directory)
    {
        uint64_t seen = 0u;
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            if (file.path().extension() != ".ga2fx")
                continue;
            ::ga2::diff::FixtureData fixture;
            std::string error;
            if (!::ga2::diff::readFixture(file.path().string(), fixture, &error))
            {
                std::fprintf(stderr, "%s\n", error.c_str());
                return false;
            }
            if (fixture.function != emitEntry.name || fixture.address != emitEntry.address || !fixture.reason.empty() ||
                fixture.call == 0u || fixture.call > characters.size() + 1u)
                return false;
            const uint64_t bit = 1ull << (fixture.call - 1u);
            if (seen & bit)
                return false;
            seen |= bit;
            // The formatter passes its terminator through the emitter too.
            if (fixture.call == characters.size() + 1u)
            {
                if (!fixture.effects.empty())
                    return false;
                continue;
            }
            const uint8_t character = characters[fixture.call - 1u];
            const std::array<uint8_t, 2> bytes{static_cast<uint8_t>(character == '\n' ? '\r' : character), '\n'};
            const unsigned writes = character == '\n' ? 2u : 1u;
            if (fixture.effects.size() != 2u * writes)
                return false;
            for (unsigned n = 0; n < writes; ++n)
            {
                const auto &read = fixture.effects[2u * n];
                const auto &write = fixture.effects[2u * n + 1u];
                if (read.kind != ::ga2::diff::Effect::Load || read.addr != kStatus || read.bytes != 4u ||
                    (read.lo & 0x8000u) || write.kind != ::ga2::diff::Effect::Store ||
                    write.addr != kTransmit || write.bytes != 1u || write.lo != bytes[n])
                    return false;
            }
        }
        return seen == (1ull << (characters.size() + 1u)) - 1u;
    }

}
GA2_END_DISC_NS

int main()
{
    using namespace GA2_DISC_NS;
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    auto *ram = runtime.memory().getRDRAM();
    if (!ram)
        return 1;
    ::ga2::g_arena = ram;
    const char *root = std::getenv("GA2_TERMINAL_DIAGNOSTIC_REPLAY_DIR");
    unsigned failures = 0, matched = 0, replays = 0;
    for (unsigned n = 0; n < std::size(cases); ++n)
    {
        const auto &input = cases[n];
        Outcome stock{}, native{}, checked{};
        const bool stockOk = run(runtime, ram, input, Arm::Stock, stock) && expected(input, stock);
        const bool nativeOk = run(runtime, ram, input, Arm::Native, native) && expected(input, native);
        const bool equal = stock.frame == native.frame && stock.cycles == native.cycles &&
                           std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
        const auto directory = root ? std::filesystem::path(root) / std::to_string(n) : std::filesystem::path{};
        if (root)
            std::filesystem::create_directories(directory);
        const bool lockstep = run(runtime, ram, input, Arm::Lockstep, checked, root ? directory.c_str() : nullptr) &&
                              expected(input, checked);
        matched += lockstep;
        const bool replay = !root || (lockstep && checkReplay(input, directory));
        replays += replay;
        ::ga2::g_arena = ram;
        if (stockOk && nativeOk && equal && lockstep && replay)
            continue;
        ++failures;
        std::fprintf(stderr, "%s %s failed (stock %d, native %d, equal %d, lockstep %d, replay %d; cycles %llu/%llu)\n",
                     GA2_DISC_NAME, input.name, stockOk, nativeOk, equal, lockstep, replay,
                     static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
    }
    std::printf("%s diagnostic emitter stock comparisons: %zu, failures: %u; exact lockstep: %u; isolated replays: %u\n",
                GA2_DISC_NAME, std::size(cases), failures, matched, replays);
    unsigned formats = 0, wrappers = 0;
    for (unsigned n = 0; n < std::size(formatterCases); ++n)
    {
        const auto &input = formatterCases[n];
        Outcome stock{}, native{}, checked{};
        const bool stockOk = run(runtime, ram, input, Arm::Stock, stock);
        const bool nativeOk = run(runtime, ram, input, Arm::Native, native);
        const auto directory = root ? std::filesystem::path(root) / ("format-" + std::to_string(n))
                                    : std::filesystem::path{};
        if (root)
            std::filesystem::create_directories(directory);
        const bool lockstep = run(runtime, ram, input, Arm::Lockstep, checked, root ? directory.c_str() : nullptr);
        const bool effects = !root || (lockstep && checkFormatterEffects(input.characters, directory));
        const bool equal = stock.frame == native.frame && stock.cycles == native.cycles &&
                           std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
        const bool returned = stock.ctx.pc == kReturn && low(stock.ctx, 29u) == kStack &&
                              ((stock.ctx.cop0_status & kEie) != 0u) == input.interrupts;
        Outcome wrapper{};
        const bool wrapperOk = run(runtime, ram, input, Arm::WrapperLockstep, wrapper);
        wrappers += wrapperOk;
        if (stockOk && nativeOk && equal && returned && lockstep && effects && wrapperOk)
        {
            ++formats;
            continue;
        }
        std::fprintf(stderr,
                     "%s %s failed (stock %d, native %d, equal %d, returned %d, lockstep %d, effects %d, wrapper %d)\n",
                     GA2_DISC_NAME, input.name, stockOk, nativeOk, equal, returned, lockstep, effects, wrapperOk);
    }
    std::printf("%s retail diagnostic formatter integrations: %u/%zu\n", GA2_DISC_NAME, formats, std::size(formatterCases));
    Outcome stockPark{}, nativePark{};
    const bool parked = run(runtime, ram, parkCase, Arm::Stock, stockPark) &&
                        run(runtime, ram, parkCase, Arm::Native, nativePark) &&
                        stockPark.parks > 0u && nativePark.parks == stockPark.parks &&
                        stockPark.cycles == nativePark.cycles && stockPark.frame == nativePark.frame &&
                        std::memcmp(&stockPark.ctx, &nativePark.ctx, sizeof(stockPark.ctx)) == 0;
    if (!parked)
        std::fprintf(stderr, "%s parked diagnostic differs (parks %llu/%llu, cycles %llu/%llu)\n", GA2_DISC_NAME,
                     static_cast<unsigned long long>(stockPark.parks), static_cast<unsigned long long>(nativePark.parks),
                     static_cast<unsigned long long>(stockPark.cycles), static_cast<unsigned long long>(nativePark.cycles));
    std::printf("%s diagnostic wrapper exact lockstep: %u/%zu; scheduler checkpoint: %s\n",
                GA2_DISC_NAME, wrappers, std::size(formatterCases), parked ? "pass" : "fail");
    const bool fraction = checkFractions(runtime, ram, root);
    const bool buffered = checkBuffered(runtime, ram, root);
    const bool memory = checkMemory(runtime, ram, root);
    const bool outputs = checkOutputWrappers(runtime, ram);
    const bool directives = checkDirectives(runtime, ram);
    const bool radices = checkRadices(runtime, ram);
    const bool text = checkTextConversions(runtime, ram);
    const bool padding = checkPadding(runtime, ram);
    const bool emission = checkEmission(runtime, ram);
    const bool complete = checkCompleteFormatter(runtime, ram);
    const bool floatCall = checkFloatCallBoundary(runtime, ram);
    const bool floatConversions = checkFloatConversions(runtime, ram);
    const bool floatOutput = checkFloatOutput(runtime, ram);
    const bool signedArithmetic = checkSignedDecimalArithmetic(runtime, ram);
    const bool formatterFragmentInstall = checkFormatterFragmentInstall(runtime);
    std::printf("%s diagnostic formatter fragment registry: %s\n", GA2_DISC_NAME, formatterFragmentInstall ? "pass" : "fail");
    const bool registeredFormatter = checkRegisteredFormatter(runtime, ram);
    const bool boundaries = checkStringBoundaries(runtime, ram);
    const bool literalFragments = checkLiteralFragments(runtime, ram);
    const bool directiveFragments = checkDirectives(runtime, ram, true);
    const bool mixedFragments = checkLiteralFragments(runtime, ram, FragmentProof::Mixed);
    const bool leftFieldFragments = checkLiteralFragments(runtime, ram, FragmentProof::LeftField);
    const bool rightFieldFragments = checkLiteralFragments(runtime, ram, FragmentProof::RightField);
    const bool radixCharacterFragments = checkLiteralFragments(runtime, ram, FragmentProof::RadixCharacter);
    const bool decimalFragments = checkLiteralFragments(runtime, ram, FragmentProof::Decimal);
    const bool floatFragments = checkLiteralFragments(runtime, ram, FragmentProof::Float);
    const bool registeredFragments = checkLiteralFragments(runtime, ram, FragmentProof::Registered);
    const bool helperWakeFragments = checkLiteralFragments(runtime, ram, FragmentProof::HelperWake);
    const bool stringFragments = checkTextConversions(runtime, ram, true);
    const bool paddingFragments = checkPaddingFragments(runtime, ram);
    return failures != 0u || formats != std::size(formatterCases) || !parked || !fraction || !buffered || !memory ||
           !outputs || !directives || !radices || !text || !padding || !emission || !complete ||
           !floatCall || !floatConversions || !floatOutput || !signedArithmetic || !formatterFragmentInstall || !registeredFormatter || !boundaries ||
           !literalFragments || !directiveFragments || !mixedFragments || !leftFieldFragments || !rightFieldFragments ||
           !radixCharacterFragments || !decimalFragments || !floatFragments || !registeredFragments || !helperWakeFragments ||
           !stringFragments || !paddingFragments;
}
