#include "ga2gen.h"
#include "ga2_stock_umod.inc"

#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS

void Libgcc_UmodGuestEffects_C06056();

namespace
{
    constexpr uint32_t kStack = 0x1ff000u, kReturn = 0x2b0000u;

    struct Case
    {
        uint64_t numerator;
        uint64_t divisor;
    };

    constexpr std::array<Case, 62> kDirected{{
        {0u, 1u}, {1u, 1u}, {0xffffffffffffffffull, 1u},
        {0x87654321u, 255u}, {0x87654321u, 256u},
        {0x1234567887654321ull, 0xffffu}, {0x1234567887654321ull, 0x10000u},
        {0x1234567887654321ull, 0xffffffu}, {0x1234567887654321ull, 0x1000000u},
        {0x1234567887654321ull, 0x7fffffffu}, {0x1234567887654321ull, 0x80000000u},
        {0xfedcba9876543210ull, 0x80000000u}, {0xffffffffffffffffull, 0xffffffffu},
        {0x0123456789abcdefull, 0x123456789abcdef0ull}, {0x100000000ull, 0x100000000ull},
        {0x100000001ull, 0x100000002ull}, {0x100000002ull, 0x100000001ull},
        {0x8000000000000000ull, 0x8000000000000001ull},
        {0xffffffffffffffffull, 0x8000000000000001ull},
        {0xffffffffffffffffull, 0xffffffffffffffffull},
        {0xfedcba9876543210ull, 0x100000001ull},
        {0xfedcba9876543210ull, 0x100000000ffffull},
        {0xfedcba9876543210ull, 0x1000000ffffffffull},
        {0xfedcba9876543210ull, 0x7fffffffffffffffull},
        {0x00000000000000feull, 0x00000000000000ffull},
        {0x00000000000000ffull, 0x00000000000000ffull},
        {0x0000000000000100ull, 0x00000000000000ffull},
        {0x00000000000000ffull, 0x0000000000000100ull},
        {0x0000000000000100ull, 0x0000000000000100ull},
        {0x0000000000000101ull, 0x0000000000000100ull},
        {0x000000000000fffeull, 0x000000000000ffffull},
        {0x000000000000ffffull, 0x000000000000ffffull},
        {0x0000000000010000ull, 0x000000000000ffffull},
        {0x000000000000ffffull, 0x0000000000010000ull},
        {0x0000000000010000ull, 0x0000000000010000ull},
        {0x0000000000010001ull, 0x0000000000010000ull},
        {0x0000000000fffffeull, 0x0000000000ffffffull},
        {0x0000000000ffffffull, 0x0000000000ffffffull},
        {0x0000000001000000ull, 0x0000000000ffffffull},
        {0x0000000000ffffffull, 0x0000000001000000ull},
        {0x0000000001000000ull, 0x0000000001000000ull},
        {0x0000000001000001ull, 0x0000000001000000ull},
        {0x000000007ffffffeull, 0x000000007fffffffull},
        {0x000000007fffffffull, 0x000000007fffffffull},
        {0x0000000080000000ull, 0x000000007fffffffull},
        {0x000000007fffffffull, 0x0000000080000000ull},
        {0x0000000080000000ull, 0x0000000080000000ull},
        {0x0000000080000001ull, 0x0000000080000000ull},
        {0x00000000fffffffeull, 0x00000000ffffffffull},
        {0x00000000ffffffffull, 0x00000000ffffffffull},
        {0x0000000100000000ull, 0x00000000ffffffffull},
        {0x00000000ffffffffull, 0x0000000100000000ull},
        {0x0000000100000001ull, 0x0000000100000000ull},
        {0x0000000100000000ull, 0x0000000100000001ull},
        {0x0000000100000001ull, 0x0000000100000001ull},
        {0x7fffffffffffffffull, 0x8000000000000000ull},
        {0x8000000000000000ull, 0x8000000000000000ull},
        {0x8000000000000001ull, 0x8000000000000000ull},
        {0xfffffffffffffffeull, 0xffffffffffffffffull},
        {0x1000000000000000ull, 0x0000000100000001ull},
        {0x8000000000000000ull, 0x7fffffffffffffffull},
        {0xffffffff00000000ull, 0x00000000ffffffffull},
    }};

    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0x40> stack{};
        uint64_t cycles{};
        bool halted{};
    };

    struct Capture
    {
        Outcome *out;
        uint64_t firstCycle;
    };

    Capture *g_capture{};

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &out = *g_capture->out;
        out.ctx = *ctx;
        std::memcpy(out.stack.data(), ram + kStack - 0x20u, out.stack.size());
        out.cycles = runtime->eeScheduler().eeCycleCount() - g_capture->firstCycle;
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ::ga2::abi::callin<&Libgcc_UmodGuestEffects_C06056, 0u>(ram, ctx, runtime);
    }

    bool runOne(PS2Runtime &runtime, uint8_t *ram, const Case &input, bool native, Outcome &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        std::memset(ram + kStack - 0x20u, 0xa7, out.stack.size());
        if (!runtime.registerFunction(kC06056StockEntry, native ? &nativeEntry : &c06056_stock_entry) ||
            !runtime.registerFunction(kReturn, &halt))
            return false;

        R5900Context initial{};
        for (unsigned i = 1u; i < 32u; ++i)
            initial.r[i] = _mm_set_epi64x(0x19d42e6800000000ll + i, 0x2ac1305e00000000ll + i);
        ::ga2::abi::setScalarReg(initial.r[4], input.numerator);
        ::ga2::abi::setScalarReg(initial.r[5], input.divisor);
        ::ga2::abi::setScalarReg(initial.r[29], kStack);
        ::ga2::abi::setScalarReg(initial.r[31], kReturn);
        initial.hi = 0x269daeb72bafed31ull;
        initial.lo = 0x51c6c1bc8c107471ull;
        initial.pc = kC06056StockEntry;
        initial.branch_pc = 0x123300u;
        initial.cop0_status = 0x4a030003u;

        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        scheduler.bindMainContextForSyscall(initial, ram);
        Capture capture{&out, scheduler.eeCycleCount()};
        g_capture = &capture;
        scheduler.run();
        g_capture = nullptr;
        return out.halted;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        const uint64_t expectedResult = input.numerator % input.divisor;
        uint64_t stored;
        std::memcpy(&stored, out.stack.data() + 0x10u, sizeof(stored));
        for (size_t i = 0; i < out.stack.size(); ++i)
            if ((i < 0x10u || i >= 0x18u) && out.stack[i] != 0xa7u)
                return false;
        return out.ctx.pc == kReturn && out.ctx.branch_pc == kC06056StockEntry + 0x560u &&
               static_cast<uint64_t>(_mm_cvtsi128_si64(out.ctx.r[2])) == expectedResult && stored == expectedResult;
    }

    bool compare(PS2Runtime &runtime, uint8_t *ram, const Case &input)
    {
        Outcome stock{}, native{};
        if (runOne(runtime, ram, input, false, stock) && runOne(runtime, ram, input, true, native) &&
            stock.cycles == native.cycles && stock.stack == native.stack &&
            std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0 && expected(input, native))
            return true;
        std::fprintf(stderr, "%s n=%016llx d=%016llx halted=%d/%d cycles=%llu/%llu expected=%d/%d\n",
                     GA2_DISC_NAME, static_cast<unsigned long long>(input.numerator),
                     static_cast<unsigned long long>(input.divisor), stock.halted, native.halted,
                     static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
                     expected(input, stock), expected(input, native));
        for (unsigned i = 1u; i < 32u; ++i)
            if (std::memcmp(&stock.ctx.r[i], &native.ctx.r[i], sizeof(stock.ctx.r[i])) != 0)
                std::fprintf(stderr, "  r%u=%016llx/%016llx\n", i,
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(stock.ctx.r[i])),
                             static_cast<unsigned long long>(_mm_cvtsi128_si64(native.ctx.r[i])));
        std::fprintf(stderr, "  hi=%016llx/%016llx lo=%016llx/%016llx\n",
                     static_cast<unsigned long long>(stock.ctx.hi), static_cast<unsigned long long>(native.ctx.hi),
                     static_cast<unsigned long long>(stock.ctx.lo), static_cast<unsigned long long>(native.ctx.lo));
        return false;
    }
}

int runUmodStockProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram)
        return 1;
    ::ga2::g_arena = ram;
    for (uint32_t i = 0; i < 256u; ++i)
        ram[kC06056StockTable + i] = static_cast<uint8_t>(std::bit_width(i));

    unsigned failures = 0;
    for (const auto &input : kDirected)
        failures += !compare(runtime, ram, input);

    uint64_t state = 0xd2ac87b55a5a09d5ull;
    const auto next = [&] {
        state ^= state << 13;
        state ^= state >> 7;
        state ^= state << 17;
        return state;
    };
    constexpr unsigned samples = 160u;
    for (unsigned i = 0; i < samples; ++i)
    {
        const uint64_t n = next();
        const uint64_t raw = next();
        const uint64_t d = i < samples / 2u ? (raw & 0xffffffffu) | 1u : raw | 0x100000000ull;
        failures += !compare(runtime, ram, {n, d});
    }
    std::printf("%s C06056 stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, kDirected.size() + samples, failures);
    return failures != 0;
}

GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runUmodStockProof();
}
