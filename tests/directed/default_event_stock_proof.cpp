#include "ga2gen.h"

#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

GA2_BEGIN_DISC_NS
struct StockBinding {
    uint32_t pc;
    PS2Runtime::RecompiledFunction body;
};

struct StockEvent {
    const char *cluster;
    uint32_t pc;
    uint32_t word;
    uint32_t result;
    PS2Runtime::RecompiledFunction original;
    PS2Runtime::RecompiledFunction native;
};
GA2_END_DISC_NS

#include "ga2_default_event_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = STOCK_EVENT_TABLE_BASE;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = STOCK_EVENT_TABLE_SIZE;
const uint32_t g_ps2RecompiledFunctionTableEnd = STOCK_EVENT_TABLE_BASE + STOCK_EVENT_TABLE_SIZE * 4u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[STOCK_EVENT_TABLE_SIZE]{};

GA2_BEGIN_DISC_NS
namespace {
constexpr uint32_t kStack = 0x01fc0000u;
constexpr uint64_t kReturn = 0xadbf123400000000ull | kHalt;
constexpr size_t kGuestContextSize = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);

struct Outcome {
    R5900Context caller{};
    std::array<uint32_t, 3> data{};
    std::array<uint64_t, 2> frame{};
    uint64_t cycles{};
    bool halted{};
};

Outcome *g_outcome{};
uint32_t g_eventWord{};

void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
{
    auto &out = *g_outcome;
    out.caller = *ctx;
    std::memcpy(out.data.data(), ram + g_eventWord - 4u, sizeof(out.data));
    std::memcpy(out.frame.data(), ram + kStack - 0x10u, sizeof(out.frame));
    out.cycles = runtime->eeScheduler().eeCycleCount();
    out.halted = true;
    runtime->eeScheduler().requestStop();
}

bool run(PS2Runtime &runtime, const StockEvent &event, bool forced, Outcome &out)
{
    uint8_t *const ram = runtime.memory().getRDRAM();
    R5900Context initial{};
    for (unsigned i = 1; i < 32; ++i)
        initial.r[i] = _mm_set_epi64x(0xfedc765400000000ull | i, 0x1234abdc00000000ull | i);
    ::ga2::abi::setScalarReg(initial.r[29], kStack);
    ::ga2::abi::setScalarReg(initial.r[31], kReturn);
    initial.pc = event.pc;
    initial.branch_pc = 0x0000ffdcu;
    auto &scheduler = runtime.eeScheduler();
    scheduler.reset(ram, initial);
    if (forced)
        scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 12u);
    const std::array<uint32_t, 3> sentinel{0x41234567u, 0x50012345u, 0xe3112233u};
    std::memcpy(ram + event.word - 4u, sentinel.data(), sizeof(sentinel));
    std::memset(ram + kStack - 0x10u, 0x25, 0x10u);
    g_eventWord = event.word;
    g_outcome = &out;
    scheduler.run();
    g_outcome = nullptr;
    return out.halted;
}

bool verify(PS2Runtime &runtime, const StockEvent &event, bool forced)
{
    Outcome stock{}, native{};
    if (!runtime.replaceFunction(event.pc, event.original) || !run(runtime, event, forced, stock) ||
        !runtime.replaceFunction(event.pc, event.native) || !run(runtime, event, forced, native))
        return false;
    const bool same = std::memcmp(&stock.caller, &native.caller, kGuestContextSize) == 0 &&
        stock.cycles == (forced ? 40u : 24u) && native.cycles == stock.cycles &&
        stock.caller.pc == kHalt && stock.caller.branch_pc == event.pc + 0x18u && !stock.caller.in_delay_slot &&
        _mm_cvtsi128_si64(stock.caller.r[2]) == static_cast<int32_t>(event.result) &&
        stock.data == std::array<uint32_t, 3>{0x41234567u, 0, 0xe3112233u} && native.data == stock.data &&
        stock.frame == std::array<uint64_t, 2>{kReturn, 0x2525252525252525ull} && native.frame == stock.frame;
    if (!same) {
        std::fprintf(stderr, "%s %s pc=%08x forced=%d cycles=%llu/%llu result=%x/%x expected=%x word=%x/%x\n",
                     GA2_DISC_NAME, event.cluster, event.pc, forced, static_cast<unsigned long long>(stock.cycles),
                     static_cast<unsigned long long>(native.cycles), _mm_cvtsi128_si32(stock.caller.r[2]),
                     _mm_cvtsi128_si32(native.caller.r[2]), event.result, stock.data[1], native.data[1]);
    }
    return same;
}
}

int runDefaultEventProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    for (const auto &binding : kBindings)
        if (!runtime.registerFunction(binding.pc, binding.body))
            return 1;
    if (!runtime.registerFunction(kHalt, &halt))
        return 1;
    size_t failures = 0;
    for (const auto &event : kEvents) {
        for (const bool forced : {false, true})
            if (!verify(runtime, event, forced))
                ++failures;
    }
    std::printf("%s default event wrappers: %zu stock comparisons, %zu failed\n",
                GA2_DISC_NAME, 2 * std::size(kEvents), failures);
    return failures ? 1 : 0;
}
GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runDefaultEventProof();
}
