#include "ga2gen.h"
#include "runtime/ga2_abi.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

struct LinkOrderBinding { uint32_t pc; PS2Runtime::RecompiledFunction function; };
#include "ga2_stock_link_order.inc"

namespace {
constexpr uint32_t kHaltPc = 0x00100500u;
constexpr uint32_t kStack = 0x01fe0000u;
constexpr uint32_t kList = 0x00710000u;
constexpr uint32_t kPointers = 0x00710100u;
constexpr uint32_t kEntry = 0x00710200u;
constexpr uint32_t kSecondEntry = kEntry + 0x20u;
constexpr uint32_t kInput = 0x00710300u;
constexpr uint32_t kEntryKey = 0x00710400u;
constexpr uint32_t kQuery = 0x00710500u;
constexpr uint64_t kGprHigh = 0x4231000000000000ull;
constexpr uint64_t kGprLow = 0x0bad000000000000ull;
constexpr uint32_t kUnwrittenValue = 0xdecafbadu;

struct Outcome {
    R5900Context context{};
    uint64_t cycles{};
    std::vector<uint8_t> ram;
    bool halted{};
};
Outcome *g_outcome{};

enum class Entry { CompareKeys, Direct, ScalarWrapper, FloatWrapper };
struct TestCase {
    const char *name;
    Entry entry;
    int32_t kind;
    uint32_t inputBits;
    uint32_t lowerBits;
    uint32_t upperBits;
    uint32_t expectedBits;
    bool matchingKey;
    bool duplicateEntry{};
    bool empty{};
};
constexpr std::array<TestCase, 18> kCases{{
    {"empty-list", Entry::Direct, 1, 5, 2, 10, kUnwrittenValue, false, false, true},
    {"two-misses", Entry::Direct, 1, 5, 2, 10, kUnwrittenValue, false, true},
    {"raw-word", Entry::Direct, 0, 0x81452367u, 2, 10, 0x81452367u, true},
    {"negative-kind", Entry::Direct, -1, 5, 2, 10, kUnwrittenValue, true},
    {"unknown-kind", Entry::Direct, 3, 5, 2, 10, kUnwrittenValue, true},
    {"int-below", Entry::Direct, 1, 0xffffffffu, 2, 10, 10, true},
    {"float-above", Entry::Direct, 2, 0x41400000u, 0x40000000u, 0x41200000u, 0x41200000u, true},
    {"float-inverted", Entry::Direct, 2, 0x41400000u, 0x41200000u, 0x40000000u, 0x41200000u, true},
    {"float-at-upper", Entry::FloatWrapper, 2, 0x41200000u, 0x40000000u, 0x41200000u, 0x41200000u, true},
    {"direct-int-match", Entry::Direct, 1, 12, 2, 10, 2, true},
    {"first-of-two-matches", Entry::Direct, 1, 12, 2, 10, 2, true, true},
    {"direct-int-missing", Entry::Direct, 1, 12, 2, 10, 0xdecafbadu, false},
    {"direct-float-match", Entry::Direct, 2, 0x3f800000u, 0x40000000u, 0x41200000u, 0x40000000u, true},
    {"direct-float-missing", Entry::Direct, 2, 0x3f800000u, 0x40000000u, 0x41200000u, 0xdecafbadu, false},
    {"scalar-wrapper-match", Entry::ScalarWrapper, 1, 5, 2, 10, 5, true},
    {"scalar-wrapper-missing", Entry::ScalarWrapper, 1, 5, 2, 10, 0xdecafbadu, false},
    {"float-wrapper-match", Entry::FloatWrapper, 2, 0x40a00000u, 0x40000000u, 0x41200000u, 0x40a00000u, true},
    {"float-wrapper-missing", Entry::FloatWrapper, 2, 0x40a00000u, 0x40000000u, 0x41200000u, 0xdecafbadu, false},
}};

uint64_t low64(const __m128i &v) { return static_cast<uint64_t>(_mm_cvtsi128_si64(v)); }
uint64_t high64(const __m128i &v) { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(v, 8))); }
void setLow(__m128i &v, uint64_t x) {
    const __m128i hi = _mm_and_si128(v, _mm_set_epi64x(-1, 0));
    v = _mm_or_si128(hi, _mm_cvtsi64_si128(static_cast<int64_t>(x)));
}
uint64_t signWord(uint32_t value) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

const LinkOrderBinding *binding(uint32_t pc) {
    for (const auto &candidate : GA2_DISC_NS::kLinkOrderBindings)
        if (candidate.pc == pc)
            return &candidate;
    return nullptr;
}

void capture(PS2Runtime &runtime, R5900Context *context) {
    g_outcome->context = *context;
    g_outcome->cycles = runtime.eeScheduler().eeCycleCount();
    const uint8_t *ram = runtime.memory().getRDRAM();
    g_outcome->ram.assign(ram, ram + PS2_RAM_SIZE);
}

void stockEntry(uint8_t *ram, R5900Context *context, PS2Runtime *runtime) {
    if (const auto *entry = binding(context->pc)) {
        entry->function(ram, context, runtime);
        return;
    }
    std::fprintf(stderr, "[%s link-order stock] missing binding for pc=%08x\n", GA2_DISC_NAME, context->pc);
    runtime->eeScheduler().requestStop();
}

void haltEntry(uint8_t *, R5900Context *context, PS2Runtime *runtime) {
    g_outcome->halted = true;
    capture(*runtime, context);
    runtime->eeScheduler().requestStop();
}

void nativeEntry(uint8_t *ram, R5900Context *context, PS2Runtime *runtime) {
    using namespace GA2_DISC_NS;
    if (context->pc == kC05671StockEntry)
        ::ga2::abi::callin<&Libc_strcmp, 0u>(ram, context, runtime);
    else if (context->pc == kC00371StockEntry)
        ::ga2::abi::callin<&Common_C00371, 0u>(ram, context, runtime);
    else if (context->pc == kC00386StockEntry)
        ::ga2::abi::callin<&Common_C00386, 0u>(ram, context, runtime);
    else if (context->pc == kC00387StockEntry)
        ::ga2::abi::callin<&Common_C00387, 0u>(ram, context, runtime);
    else {
        std::fprintf(stderr, "[%s link-order native] unexpected pc=%08x\n", GA2_DISC_NAME, context->pc);
        runtime->eeScheduler().requestStop();
    }
}

void clearDispatchTable() {
    std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
}

R5900Context seed(uint32_t pc, const TestCase &test) {
    R5900Context context{};
    for (unsigned reg = 1; reg < 32; ++reg)
        context.r[reg] = _mm_set_epi64x(static_cast<int64_t>(kGprHigh + reg),
                                        static_cast<int64_t>(kGprLow + reg));
    setLow(context.r[4], signWord(test.entry == Entry::CompareKeys ? kEntryKey : kList));
    setLow(context.r[5], signWord(kQuery));
    if (test.entry == Entry::Direct)
        setLow(context.r[6], signWord(kInput));
    else if (test.entry == Entry::ScalarWrapper)
        setLow(context.r[6], signWord(test.inputBits));
    context.f[12] = test.entry == Entry::FloatWrapper ? [&] {
        float value;
        std::memcpy(&value, &test.inputBits, sizeof(value));
        return value;
    }() : 0.f;
    setLow(context.r[29], kStack);
    setLow(context.r[31], kHaltPc);
    context.pc = pc;
    context.branch_pc = 0x0badc0deu;
    context.in_delay_slot = false;
    context.fcr31 = 0x01000021u;
    return context;
}

void setup(uint8_t *ram, const TestCase &test) {
    const uint32_t end = kPointers + (test.empty ? 0u : test.duplicateEntry ? 8u : 4u);
    std::memcpy(ram + kList + 4u, &kPointers, sizeof(kPointers));
    std::memcpy(ram + kList + 8u, &end, sizeof(end));
    std::memcpy(ram + kPointers, &kEntry, sizeof(kEntry));
    std::memcpy(ram + kEntry, &test.kind, sizeof(test.kind));
    std::memcpy(ram + kEntry + 8u, &kUnwrittenValue, sizeof(kUnwrittenValue));
    std::memcpy(ram + kEntry + 0xcu, &test.lowerBits, sizeof(test.lowerBits));
    std::memcpy(ram + kEntry + 0x10u, &test.upperBits, sizeof(test.upperBits));
    std::memcpy(ram + kInput, &test.inputBits, sizeof(test.inputBits));
    constexpr char key[] = "key";
    constexpr char queryMatch[] = "key";
    constexpr char queryMiss[] = "miss";
    std::memcpy(ram + kEntry + 4u, &kEntryKey, sizeof(kEntryKey));
    std::memcpy(ram + kEntryKey, key, sizeof(key));
    if (test.duplicateEntry) {
        std::memcpy(ram + kPointers + 4u, &kSecondEntry, sizeof(kSecondEntry));
        std::memcpy(ram + kSecondEntry, ram + kEntry, 0x14u);
    }
    const char *query = test.matchingKey ? queryMatch : queryMiss;
    std::memcpy(ram + kQuery, query, std::strlen(query) + 1u);
    if (test.entry == Entry::CompareKeys) {
        constexpr char longKey[] = "0123456789abcdef0123456789abcdefA";
        std::memcpy(ram + kEntryKey, longKey, sizeof(longKey));
        std::memcpy(ram + kQuery, longKey, sizeof(longKey));
        if (!test.matchingKey)
            ram[kQuery + sizeof(longKey) - 2] = 'B';
    }
}

uint32_t entryPc(Entry entry) {
    switch (entry) {
    case Entry::CompareKeys: return GA2_DISC_NS::kC05671StockEntry;
    case Entry::Direct: return GA2_DISC_NS::kC00371StockEntry;
    case Entry::ScalarWrapper: return GA2_DISC_NS::kC00386StockEntry;
    case Entry::FloatWrapper: return GA2_DISC_NS::kC00387StockEntry;
    }
    return 0;
}

bool runOne(const TestCase &test, bool native, Outcome &outcome) {
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return false;
    uint8_t *ram = runtime.memory().getRDRAM();
    if (!ram)
        return false;
    std::memset(ram, 0, PS2_RAM_SIZE);
    setup(ram, test);
    clearDispatchTable();
    g_outcome = &outcome;
    outcome = Outcome{};

    if (native) {
        for (uint32_t pc : {GA2_DISC_NS::kC05671StockEntry, GA2_DISC_NS::kC00371StockEntry, GA2_DISC_NS::kC00386StockEntry,
                            GA2_DISC_NS::kC00387StockEntry})
            if (!runtime.registerFunction(pc, &nativeEntry))
                return false;
    } else {
        for (const auto &entry : GA2_DISC_NS::kLinkOrderBindings)
            if (!runtime.registerFunction(entry.pc, &stockEntry))
                return false;
    }
    if (!runtime.registerFunction(kHaltPc, &haltEntry))
        return false;
    R5900Context initial = seed(entryPc(test.entry), test);
    runtime.eeScheduler().reset(ram, initial);
    runtime.eeScheduler().run();
    g_outcome = nullptr;
    return outcome.halted;
}

void reportFullContextDifference(const TestCase &test, const Outcome &stock, const Outcome &native) {
    if (std::memcmp(&stock.context, &native.context, sizeof(R5900Context)) == 0)
        return;
    std::fprintf(stderr, "[%s link-order] FAIL %s: guest state differs\n",
                 GA2_DISC_NAME, test.name);
    for (unsigned reg = 1; reg < 32; ++reg)
        if (low64(stock.context.r[reg]) != low64(native.context.r[reg]) ||
            high64(stock.context.r[reg]) != high64(native.context.r[reg]))
            std::fprintf(stderr, "  r%u=%016llx:%016llx vs %016llx:%016llx\n", reg,
                         static_cast<unsigned long long>(high64(stock.context.r[reg])),
                         static_cast<unsigned long long>(low64(stock.context.r[reg])),
                         static_cast<unsigned long long>(high64(native.context.r[reg])),
                         static_cast<unsigned long long>(low64(native.context.r[reg])));
    if (stock.context.fcr31 != native.context.fcr31)
        std::fprintf(stderr, "  fcr31=%08x vs %08x\n", stock.context.fcr31, native.context.fcr31);
    for (unsigned reg = 0; reg < 32; ++reg) {
        uint32_t stockBits{}, nativeBits{};
        std::memcpy(&stockBits, &stock.context.f[reg], sizeof(stockBits));
        std::memcpy(&nativeBits, &native.context.f[reg], sizeof(nativeBits));
        if (stockBits != nativeBits)
            std::fprintf(stderr, "  f%u=%08x vs %08x\n", reg, stockBits, nativeBits);
    }
    if (stock.context.branch_pc != native.context.branch_pc)
        std::fprintf(stderr, "  branch_pc=%08x vs %08x\n", stock.context.branch_pc, native.context.branch_pc);
}

void expect(bool condition, const TestCase &test, const char *what, int &failures) {
    if (condition)
        return;
    ++failures;
    std::fprintf(stderr, "[%s link-order] FAIL %s: %s\n", GA2_DISC_NAME, test.name, what);
}

int runProof() {
    int failures = 0;
    constexpr TestCase dependencyCases[]{
        {"strcmp-equal", Entry::CompareKeys, 0, 0, 0, 0, 0, true},
        {"strcmp-different", Entry::CompareKeys, 0, 0, 0, 0, 0, false},
    };
    for (const TestCase &test : dependencyCases) {
        Outcome stock{}, native{};
        const bool ran = runOne(test, false, stock) && runOne(test, true, native);
        expect(ran, test, "C05671 did not return", failures);
        if (!ran)
            continue;
        expect((low64(stock.context.r[2]) == 0) == test.matchingKey, test, "stock key equality", failures);
        expect(stock.context.pc == kHaltPc && native.context.pc == kHaltPc, test, "C05671 halt PC", failures);
        expect(std::memcmp(&stock.context, &native.context, sizeof(R5900Context)) == 0, test, "C05671 context", failures);
        expect(stock.ram == native.ram && stock.cycles == native.cycles, test, "C05671 RAM or cycles", failures);
        reportFullContextDifference(test, stock, native);
    }
    for (const TestCase &test : kCases) {
        Outcome stock{}, native{};
        const bool stockRan = runOne(test, false, stock);
        const bool nativeRan = runOne(test, true, native);
        expect(stockRan && nativeRan, test, "stock/native did not reach halt", failures);
        if (!stockRan || !nativeRan)
            continue;
        expect(stock.context.pc == kHaltPc && native.context.pc == kHaltPc, test, "halt PC differs", failures);
        expect(std::memcmp(&stock.context, &native.context, sizeof(R5900Context)) == 0, test, "guest context differs", failures);
        expect(low64(stock.context.r[2]) == (test.matchingKey ? 1u : 0u),
               test, "stock did not report the expected match result", failures);
        expect(stock.ram == native.ram, test, "guest RAM differs including stack", failures);
        uint32_t stockValue{};
        std::memcpy(&stockValue, stock.ram.data() + kEntry + 8u, sizeof(stockValue));
        expect(stockValue == test.expectedBits, test, "stock did not produce the expected value", failures);
        if (test.duplicateEntry) {
            uint32_t secondValue{};
            std::memcpy(&secondValue, stock.ram.data() + kSecondEntry + 8u, sizeof(secondValue));
            expect(secondValue == kUnwrittenValue, test, "stock changed the second matching entry", failures);
        }
        expect(stock.cycles == native.cycles, test, "cycle count differs", failures);
        if (stock.cycles != native.cycles)
            std::fprintf(stderr,
                         "[%s link-order] FAIL %s: stock/native cycles %llu/%llu\n",
                         GA2_DISC_NAME, test.name, static_cast<unsigned long long>(stock.cycles),
                         static_cast<unsigned long long>(native.cycles));
        reportFullContextDifference(test, stock, native);
    }
    if (failures == 0)
        std::printf("%s C05671 2 direct comparisons, 0 failed\n", GA2_DISC_NAME);
    if (failures == 0)
        std::printf("%s C00371/C00386/C00387 %zu stock comparisons, 0 failed\n",
                    GA2_DISC_NAME, kCases.size());
    return failures;
}
}

int main() {
    return runProof() == 0 ? 0 : 1;
}
