#include "ga2gen.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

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

// Generated from the disc's exact generated52 dispatch and db/names.tsv, using
// the StockBinding / StockEvent layouts above. One event for each applicable
// cluster address; the halt address is registered separately.
#include "ga2_event_leaf_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = STOCK_EVENT_TABLE_BASE;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = STOCK_EVENT_TABLE_SIZE;
const uint32_t g_ps2RecompiledFunctionTableEnd = STOCK_EVENT_TABLE_BASE + STOCK_EVENT_TABLE_SIZE * 4u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[STOCK_EVENT_TABLE_SIZE]{};

GA2_BEGIN_DISC_NS
namespace {
constexpr uint32_t kStack = 0x01fc0000u;
constexpr uint64_t kReturn = 0xadbf123400000000ull | kHalt;
constexpr size_t kContextBytes = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);
constexpr size_t kRamBytes = PS2_RAM_SIZE;

enum class Variant : unsigned { Exact, A0Zero, A1Zero, A0High, A1High };
constexpr const char *variantName(Variant v)
{
    switch (v) {
    case Variant::Exact: return "exact";
    case Variant::A0Zero: return "a0-zero";
    case Variant::A1Zero: return "a1-zero";
    case Variant::A0High: return "a0-high-alias";
    case Variant::A1High: return "a1-high-alias";
    }
    return "?";
}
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
    out.cycles = runtime->eeScheduler().eeCycleCount();
    out.ram.assign(ram, ram + kRamBytes);
    out.halted = true;
    runtime->eeScheduler().requestStop();
}

struct Args { uint64_t a0, a1; uint32_t expectedResult, expectedWord; };
Args argsFor(Variant v, const StockEvent &e)
{
    switch (v) {
    case Variant::Exact: return {1, 0xffff, e.result, 0};
    case Variant::A0Zero: return {0, 0xffff, e.result, 0x13579bdfu};
    case Variant::A1Zero: return {1, 0, 1, 0x13579bdfu};
    case Variant::A0High: return {0x100000001ull, 0xffff, e.result, 0x13579bdfu};
    case Variant::A1High: return {1, 0x10000ffffull, 1, 0x13579bdfu};
    }
    std::abort();
}

bool run(PS2Runtime &runtime, const StockEvent &event, Variant variant, Outcome &out)
{
    uint8_t *const ram = runtime.memory().getRDRAM();
    std::memset(ram, 0xa5, kRamBytes);
    const Args a = argsFor(variant, event);
    constexpr uint32_t sentinel = 0x13579bdfu;
    std::memcpy(ram + event.word, &sentinel, sizeof(sentinel));

    R5900Context initial{};
    for (unsigned i = 1; i < 32; ++i)
        initial.r[i] = _mm_set_epi64x(0xfedc765400000000ull | i, 0x1234abdc00000000ull | i);
    ::ga2::abi::setScalarReg(initial.r[4], a.a0);
    ::ga2::abi::setScalarReg(initial.r[5], a.a1);
    ::ga2::abi::setScalarReg(initial.r[29], kStack);
    ::ga2::abi::setScalarReg(initial.r[31], kReturn);
    initial.pc = event.pc;
    initial.branch_pc = 0x0000ffdcu;

    auto &scheduler = runtime.eeScheduler();
    scheduler.reset(ram, initial);
    g_outcome = &out;
    scheduler.run();
    g_outcome = nullptr;
    return out.halted;
}

uint32_t readWord(const std::vector<uint8_t> &bytes, uint32_t address)
{
    uint32_t value{};
    std::memcpy(&value, bytes.data() + address, sizeof(value));
    return value;
}

bool verify(PS2Runtime &runtime, const StockEvent &event, Variant variant)
{
    Outcome stock{}, native{};
    const bool stockHalted = runtime.replaceFunction(event.pc, event.original) && run(runtime, event, variant, stock);
    const bool nativeHalted = runtime.replaceFunction(event.pc, event.native) && run(runtime, event, variant, native);
    const Args a = argsFor(variant, event);
    if (!stockHalted || !nativeHalted) {
        std::fprintf(stderr, "%s %s %s halt failure %d/%d\n", GA2_DISC_NAME,
                     event.cluster, variantName(variant), stockHalted, nativeHalted);
        return false;
    }
    uint32_t stockWord{}, nativeWord{};
    std::memcpy(&stockWord, stock.ram.data() + event.word, sizeof(stockWord));
    std::memcpy(&nativeWord, native.ram.data() + event.word, sizeof(nativeWord));
    const bool equal = stockWord == a.expectedWord && nativeWord == a.expectedWord &&
        std::memcmp(&stock.caller, &native.caller, kContextBytes) == 0 &&
        stock.cycles == native.cycles && stock.ram == native.ram &&
        stock.caller.pc == kHalt && !stock.caller.in_delay_slot &&
        static_cast<uint32_t>(_mm_cvtsi128_si64(stock.caller.r[2])) == a.expectedResult &&
        stock.caller.branch_pc == event.pc + (a.a1 == 0xffffu ? 0xcu : 4u);
    if (!equal) {
        std::fprintf(stderr,
            "%s event leaf %s pc=%08x variant=%s halted=%d/%d cycles=%llu/%llu branch=%08x/%08x r2=%08x/%08x word=%08x/%08x\n",
            GA2_DISC_NAME, event.cluster, event.pc, variantName(variant), stockHalted, nativeHalted,
            static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
            stock.caller.branch_pc, native.caller.branch_pc,
            _mm_cvtsi128_si32(stock.caller.r[2]), _mm_cvtsi128_si32(native.caller.r[2]),
            readWord(stock.ram, event.word), readWord(native.ram, event.word));
    }
    return equal;
}
}

int runEventLeafStockProof()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    for (const auto &binding : kBindings)
        if (!runtime.registerFunction(binding.pc, binding.body))
            return 1;
    if (!runtime.registerFunction(kHalt, &halt))
        return 1;

    constexpr std::array variants{Variant::Exact, Variant::A0Zero, Variant::A1Zero,
                                  Variant::A0High, Variant::A1High};
    size_t comparisons = 0, failures = 0;
    for (const auto &event : kEvents)
        for (Variant variant : variants) {
            ++comparisons;
            if (!verify(runtime, event, variant))
                ++failures;
        }
    std::printf("%s event leaves: %zu stock comparisons, %zu failed\n",
                GA2_DISC_NAME, comparisons, failures);
    return failures || comparisons != 5 * std::size(kEvents) ? 1 : 0;
}
GA2_END_DISC_NS

int main() { return GA2_DISC_NS::runEventLeafStockProof(); }
