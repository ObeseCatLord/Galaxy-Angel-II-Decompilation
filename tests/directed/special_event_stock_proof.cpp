#include "ga2gen.h"

#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

#include "ga2_special_event_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = STOCK_SPECIAL_EVENT_TABLE_BASE;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = STOCK_SPECIAL_EVENT_TABLE_SIZE;
const uint32_t g_ps2RecompiledFunctionTableEnd =
    STOCK_SPECIAL_EVENT_TABLE_BASE + STOCK_SPECIAL_EVENT_TABLE_SIZE * 4u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[STOCK_SPECIAL_EVENT_TABLE_SIZE]{};

GA2_BEGIN_DISC_NS
namespace
{
constexpr uint32_t kStack = 0x01fc0000u;
constexpr uint64_t kReturn = 0xadbf123400000000ull | kSpecialEventHalt;
constexpr size_t kGuestContextSize = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);

struct Outcome
{
    R5900Context caller{};
    std::array<uint32_t, 3> eventWindow{};
    std::array<uint64_t, 2> frame{};
    uint64_t ramHash{};
    uint64_t cycles{};
    bool halted{};
};

Outcome *g_outcome{};
uint32_t g_eventWord{};
uint8_t *g_ram{};
uint64_t g_cycleStart{};

uint64_t hashRam(const uint8_t *ram)
{
    uint64_t hash = 14695981039346656037ull;
    for (size_t i = 0; i < PS2_RAM_SIZE; ++i)
    {
        hash ^= ram[i];
        hash *= 1099511628211ull;
    }
    return hash;
}

void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
{
    auto &out = *g_outcome;
    out.caller = *ctx;
    std::memcpy(out.eventWindow.data(), g_ram + g_eventWord - 4u, sizeof(out.eventWindow));
    std::memcpy(out.frame.data(), g_ram + kStack - 0x10u, sizeof(out.frame));
    out.ramHash = hashRam(g_ram);
    out.cycles = runtime->eeScheduler().eeCycleCount() - g_cycleStart;
    out.halted = true;
    runtime->eeScheduler().requestStop();
}

bool run(PS2Runtime &runtime, const std::vector<uint8_t> &baseline,
         const SpecialEventStockCase &event, bool forced, Outcome &out)
{
    std::memcpy(g_ram, baseline.data(), PS2_RAM_SIZE);
    R5900Context initial{};
    for (unsigned i = 1; i < 32; ++i)
        initial.r[i] = _mm_set_epi64x(0xfedc765400000000ull | i, 0x1234abdc00000000ull | i);
    ::ga2::abi::setScalarReg(initial.r[29], kStack);
    ::ga2::abi::setScalarReg(initial.r[31], kReturn);
    initial.pc = event.pc;
    initial.branch_pc = 0x0000ffdcu;
    auto &scheduler = runtime.eeScheduler();
    scheduler.reset(g_ram, initial);
    if (forced)
        scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 12u);
    const std::array<uint32_t, 3> sentinel{0x41234567u, 0x50012345u, 0xe3112233u};
    std::memcpy(g_ram + event.word - 4u, sentinel.data(), sizeof(sentinel));
    std::memset(g_ram + kStack - 0x10u, 0x25, 0x10u);
    g_eventWord = event.word;
    g_cycleStart = scheduler.eeCycleCount();
    g_outcome = &out;
    scheduler.run();
    g_outcome = nullptr;
    return out.halted;
}

bool verify(PS2Runtime &runtime, const std::vector<uint8_t> &baseline,
            const SpecialEventStockCase &event, bool forced)
{
    Outcome stock{}, native{};
    if (!runtime.replaceFunction(event.pc, event.stock) || !run(runtime, baseline, event, forced, stock) ||
        !runtime.replaceFunction(event.pc, event.native) || !run(runtime, baseline, event, forced, native))
        return false;
    const auto expectedWindow = std::array<uint32_t, 3>{0x41234567u, 0u, 0xe3112233u};
    const uint64_t expectedCycles = forced ? 40u : 24u;
    const bool same = std::memcmp(&stock.caller, &native.caller, kGuestContextSize) == 0 &&
        stock.cycles == expectedCycles && native.cycles == stock.cycles &&
        stock.ramHash == native.ramHash && stock.caller.pc == kSpecialEventHalt &&
        stock.caller.branch_pc == event.pc + 0x18u && !stock.caller.in_delay_slot &&
        _mm_cvtsi128_si64(stock.caller.r[29]) == static_cast<int32_t>(kStack) &&
        static_cast<uint64_t>(_mm_cvtsi128_si64(stock.caller.r[31])) == kReturn &&
        _mm_cvtsi128_si64(stock.caller.r[4]) == 1 && _mm_cvtsi128_si64(stock.caller.r[5]) == 0xffff &&
        _mm_cvtsi128_si64(stock.caller.r[2]) == static_cast<int32_t>(event.result) &&
        stock.eventWindow == expectedWindow && native.eventWindow == stock.eventWindow &&
        stock.frame == std::array<uint64_t, 2>{kReturn, 0x2525252525252525ull} && native.frame == stock.frame;
    if (!same)
    {
        std::fprintf(stderr,
                     "%s %s pc=%08x callee=%08x continuation=%08x forced=%d cycles=%llu/%llu "
                     "result=%08llx/%08llx word=%08x/%08x ram=%016llx/%016llx\n",
                     GA2_DISC_NAME, event.cluster, event.pc, event.callee, event.continuation, forced,
                     static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
                     static_cast<unsigned long long>(_mm_cvtsi128_si64(stock.caller.r[2])),
                     static_cast<unsigned long long>(_mm_cvtsi128_si64(native.caller.r[2])), stock.eventWindow[1],
                     native.eventWindow[1], static_cast<unsigned long long>(stock.ramHash),
                     static_cast<unsigned long long>(native.ramHash));
    }
    return same;
}
}

int runSpecialEventStockProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    g_ram = runtime.memory().getRDRAM();
    std::vector<uint8_t> baseline(g_ram, g_ram + PS2_RAM_SIZE);
    for (const auto &binding : kSpecialEventBindings)
        if (!runtime.registerFunction(binding.pc, binding.body))
            return 1;
    if (!runtime.registerFunction(kSpecialEventHalt, &halt))
        return 1;
    size_t failures = 0;
    for (const auto &event : kSpecialEventCases)
    {
        for (const bool forced : {false, true})
            if (!verify(runtime, baseline, event, forced))
                ++failures;
    }
    std::printf("%s special event wrappers: %zu stock comparisons, %zu failed\n",
                GA2_DISC_NAME, 2 * std::size(kSpecialEventCases), failures);
    return failures ? 1 : 0;
}
GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runSpecialEventStockProof();
}
