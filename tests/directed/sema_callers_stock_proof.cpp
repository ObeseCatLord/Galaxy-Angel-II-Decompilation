#include "ga2gen.h"

#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

struct SemaCallerStockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};

#include "ga2_stock_sema_callers.inc"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    constexpr uint32_t kObject = 0x00100000u;
    constexpr uint32_t kObjectSize = 0x60u;
    constexpr uint32_t kStack = 0x001ff000u;
    constexpr uint32_t kFrameSize = 0x60u; // Includes the nested DMA wrapper's spill slots.
    constexpr uint32_t kHaltPc = 0x00100500u;
    constexpr uint32_t kSignalWorkerPc = 0x00100520u;
    constexpr uint32_t kSignalWorkerStack = 0x001f0000u;
    constexpr uint32_t kSignalWorkerStackSize = 0x1000u;
    constexpr uint64_t kReturn = 0x4123000000100500ull;
    constexpr uint32_t kInvalidSema = 0xffffffffu;
    constexpr uint32_t kDmaData = 0x00104000u;
    constexpr uint32_t kDmaTags = 0x00106000u;
    constexpr uint32_t kDmaTagSize = 0x40u;
    constexpr uint32_t kIpuChcr = 0x1000b400u;
    constexpr uint32_t kIpuMadr = 0x1000b410u;
    constexpr uint32_t kIpuQwc = 0x1000b420u;
    constexpr uint32_t kIpuTadr = 0x1000b430u;
    constexpr uint64_t kSeedLow = 0x1234000000000000ull;
    constexpr uint64_t kSeedHigh = 0xfedc000000000000ull;

    enum class SemaphoreInput { Invalid, Ready, Blocking };

    struct Case
    {
        const char *name;
        uint32_t entry;
        uint32_t count;
        bool inactive;
        uint32_t expectedCount;
        uint32_t divisor{};
        int32_t blocks{};
        bool initialBreak{};
        SemaphoreInput semaphore = SemaphoreInput::Invalid;
    };

    constexpr std::array<Case, 15> kCases{{
        {"C05084-inactive-early-return", kC05084StockEntry, 0u, true, 0u},
        {"C05084-active-short", kC05084StockEntry, 0x3ffu, false, 0x3ffu, 4u, 0},
        {"C05084-active-one-block", kC05084StockEntry, 0x420u, false, 0x20u, 4u, 1},
        {"C05084-active-three-blocks", kC05084StockEntry, 0xc20u, false, 0x20u, 4u, 3},
        {"C05084-zero-divisor-delay-slot", kC05084StockEntry, 0x20u, false, 0x20u, 0u, 0, true},
        {"C05090-negative-below-boundary", kC05090StockEntry, 0xfffff800u, false, 0xfffffc00u},
        {"C05090-negative-one", kC05090StockEntry, 0xffffffffu, false, 0u},
        {"C05090-zero", kC05090StockEntry, 0u, false, 0u},
        {"C05090-one", kC05090StockEntry, 1u, false, 0x400u},
        {"C05090-positive-below-boundary", kC05090StockEntry, 0x3ffu, false, 0x400u},
        {"C05090-exact-boundary", kC05090StockEntry, 0x400u, false, 0x400u},
        {"C05084-valid-ready", kC05084StockEntry, 0x420u, false, 0x20u, 4u, 1, false, SemaphoreInput::Ready},
        {"C05084-valid-blocking", kC05084StockEntry, 0x420u, false, 0x20u, 4u, 1, false, SemaphoreInput::Blocking},
        {"C05090-valid-ready", kC05090StockEntry, 1u, false, 0x400u, 0u, 0, false, SemaphoreInput::Ready},
        {"C05090-valid-blocking", kC05090StockEntry, 1u, false, 0x400u, 0u, 0, false, SemaphoreInput::Blocking},
    }};

    struct Outcome
    {
        R5900Context context{};
        std::array<uint8_t, kObjectSize> object{};
        std::array<uint8_t, kFrameSize> frame{};
        std::array<uint8_t, kDmaTagSize> tags{};
        std::array<uint32_t, 4> dma{};
        uint64_t cycles{};
        int semaphoreCount{-1};
        int workerSignals{};
        bool mainWaited{};
        bool halted{};
    };

    Outcome *g_outcome{};
    uint8_t *g_ram{};
    uint64_t g_cycleStart{};
    int g_semaphore{-1};

    uint64_t low(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    const SemaCallerStockBinding *bindingAt(uint32_t pc)
    {
        for (const auto &binding : kSemaCallerStockBindings)
            if (binding.pc == pc)
                return &binding;
        return nullptr;
    }

    void capture(PS2Runtime &runtime, R5900Context *ctx)
    {
        g_outcome->context = *ctx;
        std::memcpy(g_outcome->object.data(), g_ram + kObject, g_outcome->object.size());
        std::memcpy(g_outcome->frame.data(), g_ram + kStack - kFrameSize, g_outcome->frame.size());
        std::memcpy(g_outcome->tags.data(), g_ram + kDmaTags, g_outcome->tags.size());
        auto &memory = runtime.memory();
        g_outcome->dma = {memory.read32(kIpuChcr), memory.read32(kIpuMadr),
                          memory.read32(kIpuQwc), memory.read32(kIpuTadr)};
        if (const auto *semaphore = runtime.eeScheduler().semaphore(g_semaphore))
            g_outcome->semaphoreCount = semaphore->count;
        g_outcome->cycles = runtime.eeScheduler().eeCycleCount() - g_cycleStart;
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (ctx->pc == kC05084StockEntry || ctx->pc == kC05090StockEntry)
            g_cycleStart = runtime->eeScheduler().eeCycleCount();
        const auto *binding = bindingAt(ctx->pc);
        if (!binding)
        {
            std::fprintf(stderr, "[sema stock proof] %s unbound PC 0x%08x\n", GA2_DISC_NAME, ctx->pc);
            runtime->eeScheduler().requestStop();
            return;
        }
        binding->function(ram, ctx, runtime);
    }

    void nativeC05084(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_cycleStart = runtime->eeScheduler().eeCycleCount();
        ::ga2::abi::callin<&C05084, 0u>(ram, ctx, runtime);
    }

    void nativeC05090(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_cycleStart = runtime->eeScheduler().eeCycleCount();
        ::ga2::abi::callin<&C05090, 0u>(ram, ctx, runtime);
    }

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_outcome->halted = true;
        capture(*runtime, ctx);
        runtime->eeScheduler().requestStop();
    }

    void signalWorker(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &scheduler = runtime->eeScheduler();
        const auto *semaphore = scheduler.semaphore(g_semaphore);
        const auto *main = scheduler.thread(EeScheduler::kMainThreadId);
        g_outcome->mainWaited = main && main->status == EeThreadStatus::Waiting && semaphore &&
                               semaphore->waiters.size() == 1u &&
                               semaphore->waiters.front() == EeScheduler::kMainThreadId;
        if (scheduler.signalSemaphore(g_semaphore, true) == g_semaphore)
            ++g_outcome->workerSignals;
        ctx->pc = 0u;
    }

    void clearDispatchTable()
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
    }

    void setup(const Case &test, uint8_t *ram, PS2Runtime &runtime)
    {
        std::memset(ram, 0, PS2_RAM_SIZE);
        std::memset(ram + kStack - kFrameSize, 0xc7, kFrameSize);
        ::ga2::store<uint32_t>(kObject + 0x40u, kInvalidSema);
        ::ga2::store<uint32_t>(kObject + 0x44u, test.inactive ? 0u : 1u);
        ::ga2::store<uint32_t>(kObject + 0x14u, test.count);
        std::memset(ram + kDmaTags, 0xac, kDmaTagSize);
        if (test.entry == kC05084StockEntry && !test.inactive)
        {
            ::ga2::store<uint32_t>(kObject, kDmaData);
            ::ga2::store<uint32_t>(kObject + 4u, kDmaTags);
            ::ga2::store<uint32_t>(kObject + 8u, test.divisor);
            const uint32_t pending = test.initialBreak ? 0u : 1u;
            ::ga2::store<uint32_t>(kObject + 0x0cu, pending);
            ::ga2::store<uint32_t>(kObject + 0x10u, pending);
        }
        auto &memory = runtime.memory();
        memory.write32(kIpuChcr, 0);
        memory.write32(kIpuMadr, kDmaData + (test.divisor ? 0x800u : 0));
        memory.write32(kIpuQwc, 0);
        memory.write32(kIpuTadr, kDmaTags);
    }

    void seed(R5900Context &ctx, const Case &test)
    {
        ctx = R5900Context{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kSeedHigh + reg),
                                        static_cast<int64_t>(kSeedLow + reg));
        ::ga2::abi::setScalarReg(ctx.r[4], kObject);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = test.entry;
        ctx.branch_pc = 0x12345678u;
    }

    bool runOne(const Case &test, bool native, Outcome &out)
    {
        clearDispatchTable();
        PS2Runtime runtime;
        if (!runtime.memory().initialize())
            return false;
        uint8_t *const ram = runtime.memory().getRDRAM();
        if (!ram)
            return false;
        struct RestoreArena
        {
            uint8_t *old = ::ga2::g_arena;
            ~RestoreArena() { ::ga2::g_arena = old; }
        } restoreArena;
        ::ga2::g_arena = ram;
        out = Outcome{};
        g_outcome = &out;
        g_ram = ram;
        setup(test, ram, runtime);
        if (native)
        {
            const auto entry = test.entry == kC05084StockEntry ? &nativeC05084 : &nativeC05090;
            if (!runtime.registerFunction(test.entry, entry))
                return false;
        }
        else
        {
            for (const auto &binding : kSemaCallerStockBindings)
                if (!runtime.registerFunction(binding.pc, &stockFragment))
                    return false;
        }
        if (!runtime.registerFunction(kHaltPc, &halt))
            return false;

        R5900Context initial{};
        seed(initial, test);
        runtime.eeScheduler().reset(ram, initial);
        auto &scheduler = runtime.eeScheduler();
        scheduler.bindMainContextForSyscall(initial, ram);
        g_semaphore = -1;
        if (test.semaphore != SemaphoreInput::Invalid)
        {
            g_semaphore = scheduler.createSemaphore(test.semaphore == SemaphoreInput::Ready ? 1 : 0, 1, 0u, 0u);
            if (g_semaphore <= 0)
                return false;
            ::ga2::store<uint32_t>(kObject + 0x40u, static_cast<uint32_t>(g_semaphore));
        }
        if (test.semaphore == SemaphoreInput::Blocking)
        {
            if (!runtime.registerFunction(kSignalWorkerPc, &signalWorker))
                return false;
            EeThreadCreateParams params{};
            params.entry = kSignalWorkerPc;
            params.stack = kSignalWorkerStack;
            params.stackSize = kSignalWorkerStackSize;
            params.priority = 64;
            const int worker = scheduler.createThread(params);
            if (worker <= 0 || scheduler.startThread(worker, 0u, initial, false) != 0)
                return false;
        }
        g_cycleStart = scheduler.eeCycleCount();
        scheduler.run();
        return out.halted;
    }

    bool same(const Outcome &stock, const Outcome &native)
    {
        constexpr size_t guestSize = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);
        return stock.halted && native.halted && stock.cycles == native.cycles &&
               std::memcmp(&stock.context, &native.context, guestSize) == 0 &&
               stock.object == native.object && stock.frame == native.frame &&
               stock.tags == native.tags && stock.dma == native.dma &&
               stock.semaphoreCount == native.semaphoreCount && stock.workerSignals == native.workerSignals &&
               stock.mainWaited == native.mainWaited;
    }

    int runSemaCallerStockProof()
    {
        using namespace ::ga2test;
        const int before = counters().failures;
        for (const Case &test : kCases)
        {
            Outcome stock, native;
            const bool stockRan = runOne(test, false, stock);
            const bool nativeRan = runOne(test, true, native);
            GA2T_CHECK(stockRan && nativeRan);
            if (!stockRan || !nativeRan)
                continue;
            const bool equal = same(stock, native);
            if (!equal)
            {
                std::fprintf(stderr, "[sema stock proof] %s %s diverged cycles=%llu/%llu pc=%08x/%08x\n",
                             GA2_DISC_NAME, test.name,
                             static_cast<unsigned long long>(stock.cycles),
                             static_cast<unsigned long long>(native.cycles),
                             stock.context.pc, native.context.pc);
                for (unsigned reg = 0; reg < 32; ++reg)
                    if (std::memcmp(&stock.context.r[reg], &native.context.r[reg], sizeof(stock.context.r[reg])) != 0)
                        std::fprintf(stderr, "  r%u low lanes %016llx/%016llx\n", reg,
                                     static_cast<unsigned long long>(low(stock.context, reg)),
                                     static_cast<unsigned long long>(low(native.context, reg)));
                std::fprintf(stderr, "  branch pc %08x/%08x delay %d/%d frame match %d object match %d tags match %d DMA match %d\n",
                             stock.context.branch_pc, native.context.branch_pc,
                             stock.context.in_delay_slot, native.context.in_delay_slot,
                             stock.frame == native.frame, stock.object == native.object,
                             stock.tags == native.tags, stock.dma == native.dma);
                std::fprintf(stderr, "  semaphore count %d/%d worker signals %d/%d waiter observed %d/%d\n",
                             stock.semaphoreCount, native.semaphoreCount, stock.workerSignals, native.workerSignals,
                             stock.mainWaited, native.mainWaited);
                for (size_t i = 0; i < stock.dma.size(); ++i)
                    if (stock.dma[i] != native.dma[i])
                        std::fprintf(stderr, "  DMA register %zu stock=%08x native=%08x\n", i, stock.dma[i], native.dma[i]);
            }
            GA2T_CHECK(equal);
            GA2T_CHECK(native.context.pc == kHaltPc);
            GA2T_CHECK(low(native.context, 29u) == kStack && low(native.context, 31u) == kReturn);
            uint32_t count{};
            std::memcpy(&count, native.object.data() + 0x14u, sizeof(count));
            GA2T_CHECK(count == test.expectedCount);
            if (test.entry == kC05084StockEntry)
            {
                GA2T_CHECK(static_cast<int32_t>(low(native.context, 2u)) == test.blocks);
                if (test.initialBreak)
                {
                    GA2T_CHECK(native.context.cop0_epc == test.entry + 0x7cu);
                    GA2T_CHECK((native.context.cop0_cause & 0x8000007cu) == 0x80000024u);
                }
                if (test.blocks > 0)
                {
                    // The read offset is two blocks and the old position is one.
                    // The preamble rewrites tag 1, and the ring starts at tag 2.
                    const auto tag = [](unsigned index, unsigned id) {
                        return (static_cast<uint64_t>(kDmaData + index * 0x400u) << 32) |
                               (static_cast<uint64_t>(id) << 28) | 0x40u;
                    };
                    const auto observedTag = [&](unsigned index) {
                        uint64_t value{};
                        std::memcpy(&value, native.tags.data() + index * 0x10u, sizeof(value));
                        return value;
                    };
                    GA2T_CHECK(observedTag(1u) == tag(1u, 3u));
                    if (test.blocks == 1)
                        GA2T_CHECK(observedTag(2u) == tag(2u, 0u));
                    else
                    {
                        GA2T_CHECK(observedTag(2u) == tag(2u, 3u));
                        GA2T_CHECK(observedTag(3u) == tag(3u, 3u));
                        GA2T_CHECK(observedTag(0u) == tag(0u, 0u));
                    }
                }
            }
            else if (test.semaphore == SemaphoreInput::Invalid)
                GA2T_CHECK(static_cast<int32_t>(low(native.context, 2u)) < 0); // Invalid SignalSema id.
            else
                GA2T_CHECK(static_cast<int32_t>(low(native.context, 2u)) == g_semaphore);
            if (test.semaphore != SemaphoreInput::Invalid)
                GA2T_CHECK(native.semaphoreCount == 1);
            if (test.semaphore == SemaphoreInput::Blocking)
                GA2T_CHECK(native.mainWaited && native.workerSignals == 1);
        }
        g_outcome = nullptr;
        g_ram = nullptr;
        return counters().failures - before;
    }
}

int runSemaCallerStockOracle() { return runSemaCallerStockProof(); }
}
GA2_END_DISC_NS

int main()
{
    // Use the same resumable EE scheduler as the production checkpoint entries.
#ifdef _WIN32
    _putenv_s("GA2_EE_FIBERS", "1");
    _putenv_s("GA2_EE_FIBERS_LEVEL", "3");
#else
    setenv("GA2_EE_FIBERS", "1", 1);
    setenv("GA2_EE_FIBERS_LEVEL", "3", 1);
#endif
    const int failures = GA2_DISC_NS::tests::runSemaCallerStockOracle();
    if (failures == 0)
        std::printf("%s semaphore caller stock/native proof passed\n", GA2_DISC_NAME);
    return failures == 0 ? 0 : 1;
}
