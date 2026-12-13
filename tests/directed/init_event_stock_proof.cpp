#include "ga2gen.h"

#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"

#include "ga2/data_addr_wave_t19.h"
#include <vector>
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

#include "ga2_init_event_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = STOCK_EVENT_TABLE_BASE;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = STOCK_EVENT_TABLE_SIZE;
const uint32_t g_ps2RecompiledFunctionTableEnd = STOCK_EVENT_TABLE_BASE + STOCK_EVENT_TABLE_SIZE * 4u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[STOCK_EVENT_TABLE_SIZE]{};

GA2_BEGIN_DISC_NS
namespace {
constexpr uint32_t kStack = 0x01fc0000u;
constexpr uint64_t kReturn = 0xadbf123400000000ull | kHalt;
constexpr size_t kGuestContextSize = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);


struct Handler {
    uint32_t wrapper;
    uint32_t pc;
    PS2Runtime::RecompiledFunction native;
};
constexpr Handler kHandlers[] = {
    {kAddr_Game_RunEventInit_C00991, kAddr_Game_ClearWordOnEvent1FFFF_7eb380, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb380, 0u>},
    {kAddr_Game_RunEventInit_C00994, kAddr_Game_ClearWordOnEvent1FFFF_7eb388, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb388, 0u>},
    {kAddr_Game_RunEventInit_C01025, kAddr_Game_ClearWordOnEvent1FFFF_7eb390, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb390, 0u>},
    {kAddr_Game_RunEventInit_C01098, kAddr_Game_ClearWordOnEvent1FFFF_7eb398, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb398, 0u>},
    {kAddr_Game_RunEventInit_C01232, kAddr_Game_ClearWordOnEvent1FFFF_7eb3a0, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3a0, 0u>},
    {kAddr_Game_RunEventInit_C01266, kAddr_Game_ClearWordsOnEvent1FFFF_7eb3b0, &::ga2::abi::callin<&Game_ClearWordsOnEvent1FFFF_7eb3b0, 0u>},
    {kAddr_Game_RunEventInit_C01308, kAddr_Game_ClearWordOnEvent1FFFF_7eb3b8, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3b8, 0u>},
    {kAddr_Game_RunEventInit_C01338, kAddr_Game_ClearWordOnEvent1FFFF_7eb3c0, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3c0, 0u>},
    {kAddr_Game_RunEventInit_C01389, kAddr_Game_ClearWordOnEvent1FFFF_7eb3c8, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3c8, 0u>},
    {kAddr_Game_RunEventInit_C01434, kAddr_Game_ClearWordOnEvent1FFFF_7eb3d0, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3d0, 0u>},
    {kAddr_Game_RunEventInit_C01464, kAddr_Game_ClearWordOnEvent1FFFF_7eb3d8, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3d8, 0u>},
    {kAddr_Game_RunEventInit_C01471, kAddr_Game_ClearWordOnEvent1FFFF_7eb3e0, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3e0, 0u>},
    {kAddr_Game_RunEventInit_C01507, kAddr_Game_ClearWordOnEvent1FFFF_7eb3e8, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3e8, 0u>},
    {kAddr_Game_RunEventInit_C01524, kAddr_Game_ClearWordOnEvent1FFFF_7eb3f0, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3f0, 0u>},
    {kAddr_Game_RunEventInit_C01543, kAddr_Game_ClearWordOnEvent1FFFF_7eb3f8, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb3f8, 0u>},
    {kAddr_Game_RunEventInit_C01757, kAddr_Game_ClearFlagAndCopyWords1685, &::ga2::abi::callin<&Game_ClearFlagAndCopyWords1685, 0u>},
    {kAddr_Game_RunEventInit_C01914, kAddr_Game_ClearFlag1906, &::ga2::abi::callin<&Game_ClearFlag1906, 0u>},
    {kAddr_Game_RunEventInit_C02043, kAddr_Game_ClearFlagAndSetFloats2028, &::ga2::abi::callin<&Game_ClearFlagAndSetFloats2028, 0u>},
    {kAddr_Game_RunEventInit_C02743, kAddr_Game_ClearWordOnEvent1FFFF_7eb7b8, &::ga2::abi::callin<&Game_ClearWordOnEvent1FFFF_7eb7b8, 0u>},
    {kAddr_Game_RunEventInit_C03496, kAddr_Game_ClearFlag3492, &::ga2::abi::callin<&Game_ClearFlag3492, 0u>},
    {kAddr_Game_RunEventInit_C03865, kAddr_Game_ClearFlag3856, &::ga2::abi::callin<&Game_ClearFlag3856, 0u>},
};
static_assert(std::size(kHandlers) == 21 && std::size(kEvents) == 21);

struct Outcome {
    R5900Context caller{};
    std::vector<uint8_t> ram;
    uint64_t cycles{};
    bool halted{};
};
Outcome *g_outcome{};

void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
{
    auto &out = *g_outcome;
    out.caller = *ctx;
    out.ram.assign(ram, ram + PS2_RAM_SIZE);
    out.cycles = runtime->eeScheduler().eeCycleCount();
    out.halted = true;
    runtime->eeScheduler().requestStop();
}

void unexpectedDispatch(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
{
    std::fprintf(stderr, "unexpected native dispatch at %08x\n", ctx->pc);
    runtime->eeScheduler().requestStop();
}

struct Case { bool wrapper, wake; uint64_t a0, a1; };
constexpr Case kCases[] = {
    {true, false, 0, 0}, {true, true, 0, 0},
    {false, false, 1, 0xffff}, {false, false, 0, 0xffff}, {false, false, 1, 0},
    {false, false, 0x100000001ull, 0xffff}, {false, false, 1, 0x10000ffffull}
};

bool run(PS2Runtime &runtime, const StockEvent &event, const Handler &handler,
         Case test, bool native, Outcome &out)
{
    const auto pc = test.wrapper ? event.pc : handler.pc;
    for (const auto &b : kBindings)
        if (!runtime.replaceFunction(b.pc, native ? &unexpectedDispatch : b.body))
            return false;
    if (native && !runtime.replaceFunction(pc, test.wrapper ? event.native : handler.native))
        return false;
    auto *ram = runtime.memory().getRDRAM();
    std::memset(ram, 0xa5, PS2_RAM_SIZE);
    const float start = -13.25f;
    std::memcpy(ram + kData_Floats_2cd010, &start, sizeof(start));
    for (unsigned i = 0; i < 7; ++i) {
        const uint32_t word = 0x80010000u + i * 0x10123u;
        std::memcpy(ram + kData_Words_2cca20 + 4 * i, &word, 4);
        std::memcpy(ram + kData_Floats_2cd010 + 0x60 + 4 * i, &word, 4);
    }
    R5900Context initial{};
    for (unsigned i = 1; i < 32; ++i)
        initial.r[i] = _mm_set_epi64x(0xfedc765400000000ull | i, 0x1234abdc00000000ull | i);
    if (!test.wrapper) {
        ::ga2::abi::setScalarReg(initial.r[4], test.a0);
        ::ga2::abi::setScalarReg(initial.r[5], test.a1);
    }
    ::ga2::abi::setScalarReg(initial.r[29], kStack);
    ::ga2::abi::setScalarReg(initial.r[31], kReturn);
    initial.pc = pc;
    initial.branch_pc = 0xffdcu;
    auto &scheduler = runtime.eeScheduler();
    scheduler.reset(ram, initial);
    if (test.wake)
        scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 12u);
    g_outcome = &out;
    scheduler.run();
    g_outcome = nullptr;
    return out.halted;
}

bool verify(PS2Runtime &runtime, const StockEvent &event, const Handler &handler, Case test)
{
    Outcome stock{}, native{};
    if (!run(runtime, event, handler, test, false, stock) ||
        !run(runtime, event, handler, test, true, native))
        return false;
    const bool hit = test.wrapper || (test.a0 == 1 && test.a1 == 0xffff);
    uint32_t word{};
    std::memcpy(&word, stock.ram.data() + event.word, 4);
    const bool same = std::memcmp(&stock.caller, &native.caller, kGuestContextSize) == 0 &&
        stock.ram == native.ram && stock.cycles == native.cycles &&
        stock.cycles == (test.wake ? 40u : test.wrapper ? 24u : 16u) &&
        stock.caller.pc == kHalt && !stock.caller.in_delay_slot &&
        (!test.wrapper || stock.caller.branch_pc == event.pc + 0x18u) &&
        (!hit || _mm_cvtsi128_si64(stock.caller.r[2]) == static_cast<int32_t>(event.result)) &&
        word == (hit ? 0u : 0xa5a5a5a5u);
    if (!same) {
        std::fprintf(stderr, "%s %s wrapper=%d wake=%d hit=%d word=%x cycles=%llu/%llu branch=%x/%x result=%x/%x expected=%x\n",
                     GA2_DISC_NAME, event.cluster, test.wrapper, test.wake, hit, word,
                     (unsigned long long)stock.cycles, (unsigned long long)native.cycles,
                     stock.caller.branch_pc, native.caller.branch_pc, _mm_cvtsi128_si32(stock.caller.r[2]),
                     _mm_cvtsi128_si32(native.caller.r[2]), event.result);
        for (size_t i = 0; i < kGuestContextSize; ++i)
            if (reinterpret_cast<const uint8_t *>(&stock.caller)[i] != reinterpret_cast<const uint8_t *>(&native.caller)[i])
                std::fprintf(stderr, " context offset %zx\n", i);
    }
    return same;
}
}

int runInitEventProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize() || !runtime.registerFunction(kHalt, &halt))
        return 1;
    unsigned count = 0, failures = 0;
    for (const auto &event : kEvents)
        for (const auto &handler : kHandlers)
            if (handler.wrapper == event.pc)
                for (auto test : kCases) {
                    ++count;
                    if (!verify(runtime, event, handler, test))
                        ++failures;
                }
    std::printf("%s init events: %u stock comparisons, %u failed\n", GA2_DISC_NAME, count, failures);
    return failures || count != 147 ? 1 : 0;
}
GA2_END_DISC_NS

int main() { return GA2_DISC_NS::runInitEventProof(); }
