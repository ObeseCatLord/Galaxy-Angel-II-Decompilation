#include "ga2gen.h"
#include "ga2/ee.h"
#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstring>

struct C05801StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#include "ga2_stock_file_stubs.inc"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u;
    constexpr uint32_t kReent = 0x00900200u, kOther = kReent + 0x100u, kStream = kReent + 0x200u;
    constexpr uint32_t kErrnoSeed = 0x7345062au, kSharedSeed = 0x7334d01au, kOtherSeed = 0x69025849u;
    constexpr uint32_t kPosition = 0x2155a53cu;
    constexpr uint32_t kShared = kC05652SharedErrnoWord;
    constexpr uint16_t kFlags = 0xb563u, kFlagsAfterSeek = 0xa563u;
    using Entry = PS2Runtime::RecompiledFunction;

    constexpr uint32_t kRingStart = kStream + 0x10u, kUntouchedCursor = 0x35b7d912u;

    struct Ring
    {
        uint32_t cursorOffset{}, capacity{}, count{}, cursor{}, finalCount{}, finalCursor{}, result{};
    };

    struct Case
    {
        const char *name;
        uint32_t entry;
        Entry native;
        uint32_t defaultErrno, finalErrno, finalShared, finalOther;
        uint16_t descriptor{}, flags{kFlags}, finalFlags{kFlags};
        uint64_t firstArgument{kReent};
        Ring ring{};
    };

    constexpr Case ringCase(const char *name, Ring ring)
    {
        const bool write = ring.cursorOffset == 0xcu;
        return {name, write ? kC05830StockEntry : kC05831StockEntry,
                write ? &::ga2::abi::callin<&Libc_AdvanceIoRingWrite_C05830, 0u>
                      : &::ga2::abi::callin<&Libc_AdvanceIoRingRead_C05831, 0u>,
                kOther, kErrnoSeed, kSharedSeed, kOtherSeed,
                0u, kFlags, kFlags, 0xfdd9412300000000ull | kStream, ring};
    }

    constexpr Case original[] = {
        {"open writes shared errno and copies it", kC05646StockEntry, &::ga2::abi::callin<&Libc_OpenReentrant_C05646, 0u>,
         kShared, 5u, 5u, kOtherSeed},
        {"open writes the passed reentrant errno directly", kC05646StockEntry, &::ga2::abi::callin<&Libc_OpenReentrant_C05646, 0u>,
         kReent, 5u, 0u, kOtherSeed},
        {"open writes a separate default reentrant errno", kC05646StockEntry, &::ga2::abi::callin<&Libc_OpenReentrant_C05646, 0u>,
         kOther, kErrnoSeed, 0u, 5u},
        {"open stub leaves shared errno alone", kC05798StockEntry, &::ga2::abi::callin<&Libc_OpenStub_C05798, 0u>,
         kOther, kErrnoSeed, kSharedSeed, 5u},
        {"seek clears shared errno", kC05704StockEntry, &::ga2::abi::callin<&Libc_SeekReentrant_C05704, 0u>,
         kShared, kErrnoSeed, 0u, kOtherSeed},
        {"close clears shared errno", kC05695StockEntry, &::ga2::abi::callin<&Libc_CloseReentrant_C05695, 0u>,
         kShared, kErrnoSeed, 0u, kOtherSeed},
        {"close stub has no errno side effects", kC05799StockEntry, &::ga2::abi::callin<&ReturnConstant_C05799, 0u>,
         kOther, kErrnoSeed, kSharedSeed, kOtherSeed},
        {"seek with signed descriptor invalidates cached position", kC05666StockEntry, &::ga2::abi::callin<&Libc_StreamSeek_C05666, 0u>,
         kShared, kErrnoSeed, 0u, kOtherSeed, 0xfffeu, kFlags, kFlagsAfterSeek, kStream},
        {"seek preserves flags when position is already invalid", kC05666StockEntry, &::ga2::abi::callin<&Libc_StreamSeek_C05666, 0u>,
         kOther, kErrnoSeed, 0u, kOtherSeed, 7u, kFlagsAfterSeek, kFlagsAfterSeek, kStream},
        {"stream close tail forwards signed descriptor", kC05667StockEntry, &::ga2::abi::callin<&Libc_StreamClose_C05667, 0u>,
         kShared, kErrnoSeed, 0u, kOtherSeed, 0x8001u, kFlags, kFlags, kStream},

        ringCase("write cursor advances", {0xcu, 8u, 3u, kRingStart + 3u, 4u, kRingStart + 4u, 4u}),
        ringCase("write cursor wraps at the limit", {0xcu, 8u, 7u, kRingStart + 7u, 8u, kRingStart, kRingStart}),
        ringCase("write cursor beyond the limit still advances", {0xcu, 8u, 2u, kRingStart + 8u, 3u, kRingStart + 9u, 3u}),
        ringCase("write count crosses the sign bit", {0xcu, 8u, 0x7fffffffu, kRingStart,
                 0x80000000u, kRingStart + 1u, 0x80000000u}),
        ringCase("write count wraps to zero", {0xcu, 8u, UINT32_MAX, kRingStart, 0u, kRingStart + 1u, 0u}),
        ringCase("write cursor crosses the sign bit", {0xcu, 8u, 3u, 0x7fffffffu, 4u, 0x80000000u, 4u}),
        ringCase("write limit and cursor wrap through zero", {0xcu, 0u - kRingStart, 6u, UINT32_MAX,
                 7u, kRingStart, kRingStart}),

        ringCase("read cursor advances", {8u, 8u, 3u, kRingStart + 3u, 2u, kRingStart + 4u, 2u}),
        ringCase("read cursor wraps at the limit", {8u, 8u, 1u, kRingStart + 7u, 0u, kRingStart, kRingStart}),
        ringCase("read cursor beyond the limit still advances", {8u, 8u, 2u, kRingStart + 8u, 1u, kRingStart + 9u, 1u}),
        ringCase("read count crosses the sign bit", {8u, 8u, 0x80000000u, kRingStart,
                 0x7fffffffu, kRingStart + 1u, 0x7fffffffu}),
        ringCase("empty read count subtracts to minus one", {8u, 8u, 0u, kRingStart,
                 UINT32_MAX, kRingStart + 1u, UINT32_MAX}),
        ringCase("read cursor crosses the sign bit", {8u, 8u, 3u, 0x7fffffffu, 2u, 0x80000000u, 2u}),
        ringCase("read limit and cursor wrap through zero", {8u, 0u - kRingStart, 6u, UINT32_MAX,
                 5u, kRingStart, kRingStart}),
    };

    constexpr auto kCases = [] {
        std::array<Case, std::size(original) + 2 * 4 * 16 + 2 * 5 * 5 * 3> cases{};
        auto out = std::copy(std::begin(original), std::end(original), cases.begin());

        // A failed seek clears only the cached-position bit. Closing the
        // same descriptor must leave the entire flags halfword untouched.
        for (bool seek : {false, true})
            for (uint16_t fd : {0u, 0x7fffu, 0x8000u, 0xffffu})
                for (unsigned bit = 0; bit < 16; ++bit)
                {
                    const uint16_t flags = 1u << bit;
                    *out++ = {seek ? "seek flags" : "close flags", seek ? kC05666StockEntry : kC05667StockEntry,
                              seek ? &::ga2::abi::callin<&Libc_StreamSeek_C05666, 0u>
                                   : &::ga2::abi::callin<&Libc_StreamClose_C05667, 0u>,
                              kShared, kErrnoSeed, 0u, kOtherSeed, fd, flags,
                              static_cast<uint16_t>(seek ? flags & ~0x1000u : flags), kStream};
                }

        // Wrap on equality only. Count arithmetic is independent of the
        // cursor and may cross either the signed or unsigned boundary.
        for (uint32_t offset : {8u, 12u})
            for (uint32_t capacity : {0u, 1u, 2u, 7u, 0x80000000u})
                for (uint32_t count : {0u, 1u, 0x7fffffffu, 0x80000000u, UINT32_MAX})
                    for (uint32_t distance : {0u, 1u, 2u})
                    {
                        const uint32_t cursor = kRingStart + capacity - distance;
                        const uint32_t after = offset == 8u ? count - 1u : count + 1u;
                        *out++ = ringCase("cursor relative to limit", {offset, capacity, count, cursor, after,
                                          distance == 1u ? kRingStart : cursor + 1u,
                                          distance == 1u ? kRingStart : after});
                    }
        return cases;
    }();

    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0x80> stack{};
        std::array<uint8_t, 0x260> records{};
        uint64_t cycles{};
        uint32_t shared{};
        bool halted{};
    };

    struct Capture
    {
        uint8_t *ram;
        uint64_t start;
        Outcome &out;
    };

    Capture *capture{};

    void stockEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        for (const auto &binding : kC05801StockBindings)
            if (binding.pc == ctx->pc)
            {
                binding.function(ram, ctx, runtime);
                return;
            }
        std::fprintf(stderr, "Unbound stdio stock PC %08x\n", ctx->pc);
        runtime->eeScheduler().requestStop();
    }

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &out = capture->out;
        out.ctx = *ctx;
        out.cycles = runtime->eeScheduler().eeCycleCount() - capture->start;
        std::memcpy(out.stack.data(), capture->ram + kStack - out.stack.size(), out.stack.size());
        std::memcpy(out.records.data(), capture->ram + kReent, out.records.size());
        out.shared = ::ga2::load<uint32_t>(kShared);
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    bool run(PS2Runtime &runtime, uint8_t *ram, const Case &input, bool native, Outcome &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        std::memset(ram, 0, PS2_RAM_SIZE);
        std::memset(ram + kStack - out.stack.size(), 0x9c, out.stack.size());
        std::memset(ram + kReent, 0xa5, out.records.size());
        ::ga2::store<uint32_t>(kReent, kErrnoSeed);
        ::ga2::store<uint32_t>(kOther, kOtherSeed);
        ::ga2::store<uint32_t>(kShared, kSharedSeed);
        ::ga2::store<uint32_t>(kC05801ErrnoPointerWord, input.defaultErrno);
        ::ga2::store<uint16_t>(kStream + 0xcu, input.flags);
        ::ga2::store<uint16_t>(kStream + 0xeu, input.descriptor);
        ::ga2::store<uint32_t>(kStream + 0x50u, kPosition);
        ::ga2::store<uint32_t>(kStream + 0x54u, kReent);

        if (const auto &ring = input.ring; ring.cursorOffset)
        {
            ::ga2::store<uint32_t>(kStream, ring.capacity);
            ::ga2::store<uint32_t>(kStream + 4u, ring.count);
            ::ga2::store<uint32_t>(kStream + (0x14u - ring.cursorOffset), kUntouchedCursor);
            ::ga2::store<uint32_t>(kStream + ring.cursorOffset, ring.cursor);
        }

        if (native)
        {
            if (!runtime.registerFunction(input.entry, input.native))
                return false;
        }
        else
        {
            for (const auto &binding : kC05801StockBindings)
                if (!runtime.registerFunction(binding.pc, &stockEntry))
                    return false;
        }
        if (!runtime.registerFunction(kReturn, &halt))
            return false;

        R5900Context ctx{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[4], input.firstArgument);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = input.entry;
        ctx.branch_pc = 0x123300u;
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        Capture current{ram, scheduler.eeCycleCount(), out};
        capture = &current;
        scheduler.run();
        capture = nullptr;
        return out.halted;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        const auto record = [&](uint32_t address) {
            uint32_t value;
            std::memcpy(&value, out.records.data() + (address - kReent), sizeof(value));
            return value;
        };
        if (const auto &ring = input.ring; ring.cursorOffset)
        {
            const auto result = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(ring.result)));
            return static_cast<uint64_t>(_mm_cvtsi128_si64(out.ctx.r[2])) == result &&
                   static_cast<uint64_t>(_mm_cvtsi128_si64(out.ctx.r[5])) == input.firstArgument &&
                   out.ctx.branch_pc == input.entry + 0x24u &&
                   record(kStream) == ring.capacity && record(kStream + 4u) == ring.finalCount &&
                   record(kStream + ring.cursorOffset) == ring.finalCursor &&
                   record(kStream + (0x14u - ring.cursorOffset)) == kUntouchedCursor &&
                   record(kRingStart) == 0xa5a5a5a5u && out.shared == kSharedSeed;
        }
        return static_cast<uint64_t>(_mm_cvtsi128_si64(out.ctx.r[2])) == UINT64_MAX &&
               record(kReent) == input.finalErrno && record(kOther) == input.finalOther &&
               out.shared == input.finalShared && record(kStream + 0x50u) == kPosition &&
               record(kStream + 0xcu) == ((static_cast<uint32_t>(input.descriptor) << 16) | input.finalFlags);
    }

    bool same(const Outcome &stock, const Outcome &native)
    {
        return stock.cycles == native.cycles && stock.stack == native.stack &&
               stock.records == native.records && stock.shared == native.shared &&
               std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
    }
}

int runFileStockProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram)
        return 1;
    ::ga2::g_arena = ram;
    unsigned failures = 0;
    for (const auto &input : kCases)
    {
        Outcome stock{}, native{};
        if (run(runtime, ram, input, false, stock) && run(runtime, ram, input, true, native) &&
            same(stock, native) && expected(input, native))
            continue;
        std::fprintf(stderr, "%s %s halted=%d/%d cycles=%llu/%llu branch=%08x/%08x expected=%d/%d\n",
                     GA2_DISC_NAME, input.name, stock.halted, native.halted,
                     static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
                     stock.ctx.branch_pc, native.ctx.branch_pc, expected(input, stock), expected(input, native));
        for (unsigned reg = 1u; reg < 32u; ++reg)
            if (std::memcmp(&stock.ctx.r[reg], &native.ctx.r[reg], sizeof(stock.ctx.r[reg])))
                std::fprintf(stderr, "  GPR %u differs\n", reg);
        ++failures;
    }
    std::printf("%s I/O ring and file stubs stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, std::size(kCases), failures);
    return failures != 0;
}

GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runFileStockProof();
}
