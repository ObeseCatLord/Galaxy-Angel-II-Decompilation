#include "ga2gen.h"
#include "ga2/data_addr_wave_t32.h"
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
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u, kOutput = 0x00900200u;
    constexpr uint32_t kRing = kData_Obj_8304c0, kData = kRing + 0x10u;
    constexpr uint32_t kControlAddresses[]{0x8305d0u, 0x54e110u, 0x832250u, 0x55c990u, 0x54f590u};
    constexpr uint32_t kControl = kControlAddresses[GA2_DISC];
    constexpr uint32_t kWriteStart = kData + 5u;
    constexpr uint32_t kCapacity = 8u;
    constexpr std::array<uint8_t, kCapacity> kBytes{'a', 0x80u, 'b', '\n', 'c', '\r', 'd', 'e'};
    constexpr uint8_t kGuard = 0xa3u;

    struct Case
    {
        const char *name;
        int64_t limit;
        uint32_t reader, count;
        const char *expectedOutput;
        uint32_t expectedBytes, endReader, endCount;
        bool delayed{};
        bool initializer{};
        uint32_t interruptAfterCycles{}, supplied{1u};
    };

    constexpr Case original[] = {
        {"zero length", 0, 2, 4, "", 0, 2, 4},
        {"negative length", -2, 2, 4, "", 0, 2, 4},
        {"one byte requested", 1, 0, 4, "a", 1, 1, 3},
        {"line feed stops the read", 5, 1, 6, "\x80" "b\n", 3, 4, 3},
        {"carriage return stops the read", 5, 4, 5, "c\r", 2, 6, 3},
        {"read across ring wrap", 4, 6, 6, "dea\x80", 4, 2, 2},
        {"consume the last ring byte", 1, 7, 1, "e", 1, 0, 0},
        {"line feed in the first byte", 6, 3, 4, "\n", 1, 4, 3},
        {"read limit uses high word", 0x100000000ll, 5, 2, "\r", 1, 6, 1},
        {"resume the empty-count back edge", 1, 7, 0, "e", 1, 0, 0, true},
        {"resume into a line feed", 3, 3, 0, "\n", 1, 4, 0, true},
        {"resume into a carriage return", 3, 5, 0, "\r", 1, 6, 0, true},
        {"resume and consume multiple bytes", 3, 7, 0, "ea\x80", 3, 2, 0, true, false, 0u, 3u},
        {"resume outer back edge", 3, 0, 4, "a\x80" "b", 3, 3, 1, false, false, 16u},
        {"interrupt before ring-pop dispatch", 1, 0, 4, "a", 1, 1, 3, false, false, 4u},
        {"initialize the fixed ring record", 0x100, 4, 7, "", 0, 0, 0, false, true},
        {"initialize with all capacity bits set", 0xffffffffu, 1, 5, "", 0, 0, 0, false, true},
    };

    // Bytes up to and including the first line ending, by starting cursor.
    constexpr const char *lines[]{"a\x80" "b\n", "\x80" "b\n", "b\n", "\n",
                                  "c\r", "\r", "dea\x80" "b\n", "ea\x80" "b\n"};
    // Each reader reaches a terminator within eight bytes, even when
    // truncating the limit to a guest word would incorrectly return early.
    constexpr int64_t limits[]{INT64_MIN, -0x100000000ll, INT32_MIN, -1, 0, INT32_MAX,
                               0x80000000ll, 0xffffffffll, 0x100000000ll, 0x100000001ll,
                               0x100000002ll, INT64_MAX};
    constexpr auto kCases = [] {
        std::array<Case, std::size(original) + kCapacity * kCapacity + kCapacity - 1 +
                         kCapacity * (std::size(limits) + kCapacity - 1)> cases{};
        auto out = std::copy(std::begin(original), std::end(original), cases.begin());
        for (uint32_t reader = 0; reader < kCapacity; ++reader)
        {
            for (uint32_t limit = 1; limit <= kCapacity; ++limit)
            {
                uint32_t bytes = 0;
                while (bytes < limit && lines[reader][bytes]) ++bytes;
                *out++ = {"full ring read", limit, reader, kCapacity, lines[reader], bytes,
                          (reader + bytes) % kCapacity, kCapacity - bytes};
            }
            uint32_t length = 0;
            while (lines[reader][length]) ++length;
            for (int64_t limit : limits)
            {
                const uint32_t bytes = limit > 0 ? length : 0;
                *out++ = {"signed 64-bit limit", limit, reader, kCapacity, lines[reader], bytes,
                          (reader + bytes) % kCapacity, kCapacity - bytes};
            }
            for (uint32_t limit = 2; limit <= kCapacity; ++limit)
            {
                const uint32_t bytes = std::min(limit, length);
                *out++ = {"refill before multi-byte read", limit, reader, 0, lines[reader], bytes,
                          (reader + bytes) % kCapacity, kCapacity - bytes, true, false, 0u, kCapacity};
            }
            // The original delayed case already covers the last cursor.
            if (reader != kCapacity - 1)
                *out++ = {"delayed first byte", 1, reader, 0, lines[reader], 1, reader + 1, 0, true};
        }
        return cases;
    }();

    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0x80> stack{};
        std::array<uint8_t, 0x20> record{};
        std::array<uint8_t, 8> output{};
        uint64_t cycles{};
        uint32_t pops{}, waits{};
        bool validWait{true}, halted{};
    };

    enum class Arm { Stock, NativeRing, NativeRead };

    struct Capture
    {
        const Case &input;
        Outcome &out;
        uint64_t start;
        Arm arm;
        bool eventScheduled{};
    };

    Capture *capture{};

    void scheduleWake(PS2Runtime &runtime)
    {
        if (capture->eventScheduled || (!capture->input.delayed && !capture->input.interruptAfterCycles))
            return;
        const uint32_t delay = capture->input.delayed ? 16u : capture->input.interruptAfterCycles;
        runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, delay);
        capture->eventScheduled = true;
    }

    void observeReadResume(R5900Context *ctx)
    {
        auto &out = capture->out;
        ++out.waits;
        out.validWait &= capture->input.delayed && out.waits == 1u &&
            static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4])) == kRing &&
            static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2])) == 0u &&
            static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])) == kStack - 0x60u &&
            ctx->branch_pc == kC05834StockEntry + 0x24u && !ctx->in_delay_slot;
        ::ga2::store<uint32_t>(kRing + 4u, capture->input.supplied);
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (ctx->pc == kC05834StockEntry)
            scheduleWake(*runtime);
        if (ctx->pc == kC05834StockEntry + 0x48u && capture->input.delayed && !capture->out.waits)
            observeReadResume(ctx);
        auto &out = capture->out;
        if (ctx->pc == kC05831StockEntry)
            ++out.pops;
        for (const auto &binding : kC05801StockBindings)
            if (binding.pc == ctx->pc)
            {
                binding.function(ram, ctx, runtime);
                return;
            }
        std::fprintf(stderr, "Unbound stock read PC %08x\n", ctx->pc);
        runtime->eeScheduler().requestStop();
    }

    void nativePop(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        ++capture->out.pops;
        ::ga2::abi::callin<&Libc_AdvanceIoRingRead_C05831, 0u>(ram, ctx, runtime);
    }

    ::ga2::abi::CheckpointService stockCheckpoint{};

    bool observeNativeCheckpoint(PS2Runtime &runtime, R5900Context *ctx)
    {
        if (!stockCheckpoint || !stockCheckpoint(runtime, ctx))
            return false;
        if (capture->input.delayed && ctx->pc == kC05834StockEntry + 0x48u)
            observeReadResume(ctx);
        return true;
    }

    void nativeRead(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        struct CheckpointScope
        {
            CheckpointScope()
            {
                stockCheckpoint = ::ga2::abi::g_checkpointService;
                ::ga2::abi::g_checkpointService = &observeNativeCheckpoint;
            }
            ~CheckpointScope() { ::ga2::abi::g_checkpointService = stockCheckpoint; }
        } checkpoint;
        scheduleWake(*runtime);
        ::ga2::abi::callin<&Libc_ReadTerminal_C05834, 0u>(ram, ctx, runtime);
    }

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &out = capture->out;
        out.ctx = *ctx;
        out.cycles = runtime->eeScheduler().eeCycleCount() - capture->start;
        std::memcpy(out.stack.data(), ram + kStack - out.stack.size(), out.stack.size());
        std::memcpy(out.record.data(), ram + kRing, out.record.size());
        std::memcpy(out.output.data(), ram + kOutput, out.output.size());
        if (capture->arm == Arm::NativeRead && !capture->input.initializer)
            out.pops = capture->input.count + out.waits * capture->input.supplied -
                       ::ga2::load<uint32_t>(kRing + 4u);
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    bool run(PS2Runtime &runtime, uint8_t *ram, const Case &input, Arm arm, Outcome &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        std::memset(ram + kStack - out.stack.size(), kGuard, out.stack.size());
        std::memset(ram + kRing, kGuard, out.record.size());
        std::memset(ram + kOutput, kGuard, out.output.size());
        std::memcpy(ram + kData, kBytes.data(), kBytes.size());
        ::ga2::store<uint32_t>(kControl + 0x18u, kRing);
        ::ga2::store<uint32_t>(kRing, kCapacity);
        ::ga2::store<uint32_t>(kRing + 4u, input.count);
        ::ga2::store<uint32_t>(kRing + 8u, kData + input.reader);
        ::ga2::store<uint32_t>(kRing + 0xcu, kWriteStart);

        for (const auto &binding : kC05801StockBindings)
        {
            auto function = &stockFragment;
            if (arm == Arm::NativeRing && binding.pc == kC05831StockEntry)
                function = &nativePop;
            if (arm != Arm::Stock && binding.pc == kC05829StockEntry)
                function = &::ga2::abi::callin<&Game_InitStaticRecord_C05829, 0u>;
            if (arm == Arm::NativeRead && binding.pc == kC05834StockEntry)
                function = &nativeRead;
            if (!runtime.registerFunction(binding.pc, function))
                return false;
        }
        if (!runtime.registerFunction(kReturn, &halt))
            return false;

        R5900Context ctx{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[4], input.initializer ? static_cast<uint64_t>(input.limit) : kOutput);
        ::ga2::abi::setScalarReg(ctx.r[5], static_cast<uint64_t>(input.limit));
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = input.initializer ? kC05829StockEntry : kC05834StockEntry;
        ctx.branch_pc = 0x123300u;

        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        Capture current{input, out, scheduler.eeCycleCount(), arm};
        capture = &current;
        scheduler.run();
        capture = nullptr;
        return out.halted;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        std::array<uint32_t, 4> fields{};
        std::memcpy(fields.data(), out.record.data(), sizeof(fields));
        const std::array<uint32_t, 4> expectedFields{
            input.initializer ? static_cast<uint32_t>(input.limit) : kCapacity,
            input.endCount, kData + input.endReader, input.initializer ? kData : kWriteStart};
        return out.validWait && out.waits == static_cast<unsigned>(input.delayed) &&
               out.pops == input.expectedBytes &&
               static_cast<uint64_t>(_mm_cvtsi128_si64(out.ctx.r[2])) ==
                   (input.initializer ? kRing : input.expectedBytes) &&
               fields == expectedFields &&
               std::equal(kBytes.begin(), kBytes.end(), out.record.begin() + 0x10u) &&
               std::memcmp(out.output.data(), input.expectedOutput, input.expectedBytes) == 0 &&
               std::all_of(out.output.begin() + input.expectedBytes, out.output.end(),
                           [](uint8_t byte) { return byte == kGuard; });
    }

    bool same(const Outcome &a, const Outcome &b)
    {
        return a.cycles == b.cycles && a.stack == b.stack && a.output == b.output &&
               a.record == b.record && std::memcmp(&a.ctx, &b.ctx, sizeof(a.ctx)) == 0;
    }
}

int runIoReadStockProof()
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
        Outcome stock{}, hybrid{}, native{};
        if (run(runtime, ram, input, Arm::Stock, stock) &&
            run(runtime, ram, input, Arm::NativeRing, hybrid) &&
            run(runtime, ram, input, Arm::NativeRead, native) &&
            expected(input, stock) && expected(input, hybrid) && expected(input, native) &&
            same(stock, hybrid) && same(stock, native))
            continue;
        std::fprintf(stderr, "%s %s halt=%d/%d/%d expected=%d/%d/%d waits=%u/%u/%u valid=%d/%d/%d "
                             "pops=%u/%u/%u cycles=%llu/%llu/%llu branch=%08x/%08x/%08x\n",
                     GA2_DISC_NAME, input.name, stock.halted, hybrid.halted, native.halted,
                     expected(input, stock), expected(input, hybrid), expected(input, native),
                     stock.waits, hybrid.waits, native.waits, stock.validWait, hybrid.validWait, native.validWait,
                     stock.pops, hybrid.pops, native.pops, static_cast<unsigned long long>(stock.cycles),
                     static_cast<unsigned long long>(hybrid.cycles), static_cast<unsigned long long>(native.cycles),
                     stock.ctx.branch_pc, hybrid.ctx.branch_pc, native.ctx.branch_pc);
        ++failures;
    }
    std::printf("%s I/O read and ring init stock comparisons: %zu, failures: %u\n",
                GA2_DISC_NAME, std::size(kCases), failures);
    return failures != 0;
}

GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runIoReadStockProof();
}
