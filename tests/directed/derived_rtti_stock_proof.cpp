#include "ga2gen.h"

#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "ga2/data_addr_wave_t22.h"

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

struct StockCase {
    const char *cluster;
    uint32_t pc;
    uint32_t object;
    uint32_t name;
    uint32_t parent;
    uint32_t parentName;
    uint32_t grandparent;
    uint32_t grandparentName;
    PS2Runtime::RecompiledFunction stock;
    PS2Runtime::RecompiledFunction native;
    std::array<uint64_t, 3> args{};
    std::array<uint32_t, 4> inputWords{};
};
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
int32_t Axl_CopySelectedWord_C04624(uint64_t selector, ::ga2::gptr<void> out);
int32_t Axl_FrontierFlag_C04989(uint64_t output, uint64_t flags, uint64_t optional);
GA2_END_DISC_NS

#include "ga2_derived_rtti_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = STOCK_RTTI_TABLE_BASE;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = STOCK_RTTI_TABLE_SIZE;
const uint32_t g_ps2RecompiledFunctionTableEnd = STOCK_RTTI_TABLE_BASE + STOCK_RTTI_TABLE_SIZE * 4u;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[STOCK_RTTI_TABLE_SIZE]{};

GA2_BEGIN_DISC_NS
namespace {
    constexpr uint32_t kStack = 0x01fc0000u;
    constexpr uint64_t kReturn = 0xadbf123400000000ull | kHalt;
    constexpr size_t kGuestContextSize = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);
    constexpr uint32_t kChildGuard = 0x817fffffu;
    constexpr uint32_t kParentGuard = 0x44990001u;

    struct Scenario {
        const char *name;
        uint32_t initialGuard;
        uint32_t parentGuard;
        uint32_t grandparentGuard;
        uint32_t checkpointAt;
        uint64_t baseCycles;
    };

    constexpr std::array kScenarios{
        Scenario{"warm guard", kChildGuard, 0, 0, 0, 16},
        Scenario{"cold child, warm parent", 0, kParentGuard, 0, 0, 32},
        Scenario{"cold child and parent", 0, 0, 0, 0, 40},
        Scenario{"checkpoint at parent JAL", 0, 0, 0, 12, 40},
        Scenario{"checkpoint within parent", 0, 0, 0, 20, 40},
        Scenario{"checkpoint at constructor JAL", 0, 0, 0, 28, 40},
    };
    constexpr std::array kCameraScenarios{
        Scenario{"C06188 warm guard", kChildGuard, 0, 0, 0, 16},
        Scenario{"C06188 cold guard", 0, 0, 0, 0, 24},
        Scenario{"C06188 checkpoint at constructor JAL", 0, 0, 0, 12, 24},
    };
    constexpr Scenario kDeepParentWarmGrandparent{
        "cold C06505 and C06427, warm C06188", 0, 0, kParentGuard, 0, 48};

    struct Outcome {
        R5900Context context{};
        std::array<uint32_t, 5> object{};
        std::array<uint32_t, 5> parent{};
        std::array<uint32_t, 5> grandparent{};
        std::array<uint32_t, 4> frontierWords{};
        std::array<uint64_t, 8> frame{};
        uint64_t cycles{};
        bool halted{};
    };

    const StockCase *g_case{};
    Outcome *g_outcome{};

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &out = *g_outcome;
        out.context = *ctx;
        std::memcpy(out.object.data(), ram + g_case->object - 4u, sizeof(out.object));
        if (g_case->parent)
            std::memcpy(out.parent.data(), ram + g_case->parent - 4u, sizeof(out.parent));
        if (g_case->grandparent)
            std::memcpy(out.grandparent.data(), ram + g_case->grandparent - 4u, sizeof(out.grandparent));
        if (std::strcmp(g_case->cluster, "C04989") == 0)
            for (size_t i = 0; i < out.frontierWords.size(); ++i)
                out.frontierWords[i] = ::ga2::load<uint32_t>(kFrontierWordAddresses[i]);
        std::memcpy(out.frame.data(), ram + kStack - sizeof(out.frame), sizeof(out.frame));
        out.cycles = runtime->eeScheduler().eeCycleCount();
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    bool run(PS2Runtime &runtime, const StockCase &test, const Scenario &scenario,
             PS2Runtime::RecompiledFunction entry, Outcome &out)
    {
        if (!runtime.replaceFunction(test.pc, entry))
            return false;
        uint8_t *const ram = runtime.memory().getRDRAM();
        R5900Context initial{};
        for (unsigned i = 1; i < 32; ++i)
            initial.r[i] = _mm_set_epi64x(0xfedc765400000000ull | i, 0x1234abdc00000000ull | i);
        ::ga2::abi::setScalarReg(initial.r[29], kStack);
        ::ga2::abi::setScalarReg(initial.r[31], kReturn);
        initial.pc = test.pc;
        initial.branch_pc = 0x0000ffdcu;
        if (std::strcmp(test.cluster, "C04989") == 0)
        {
            ::ga2::abi::setScalarReg(initial.r[4], test.args[0]);
            ::ga2::abi::setScalarReg(initial.r[5], test.args[1]);
            ::ga2::abi::setScalarReg(initial.r[6], test.args[2]);
        }
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        if (scenario.checkpointAt)
            scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, scenario.checkpointAt);
        const std::array<uint32_t, 5> child{0x12234567u, scenario.initialGuard, 0x20012345u, 0x23112233u, 0x11111222u};
        const std::array<uint32_t, 5> parent{0x32234567u, scenario.parentGuard, 0x40012345u, 0x43112233u, 0x33333444u};
        const std::array<uint32_t, 5> grandparent{0x52234567u, scenario.grandparentGuard,
                                                   0x60012345u, 0x63112233u, 0x55555666u};
        std::memcpy(ram + test.object - 4u, child.data(), sizeof(child));
        if (test.parent)
            std::memcpy(ram + test.parent - 4u, parent.data(), sizeof(parent));
        if (test.grandparent)
            std::memcpy(ram + test.grandparent - 4u, grandparent.data(), sizeof(grandparent));
        std::memset(ram + kStack - sizeof(out.frame), 0x25, sizeof(out.frame));
        if (std::strcmp(test.cluster, "C04989") == 0)
        {
            for (size_t i = 0; i < test.inputWords.size(); ++i)
                ::ga2::store<uint32_t>(kFrontierWordAddresses[i], test.inputWords[i]);
            for (size_t i = 0; i < 15u; ++i)
                ::ga2::store<uint32_t>(kFrontierDispatchTable + static_cast<uint32_t>(i * 4u),
                                       kFrontierDispatchTargets[i]);
        }
        g_case = &test;
        g_outcome = &out;
        scheduler.run();
        g_outcome = nullptr;
        g_case = nullptr;
        return out.halted;
    }

    bool sameResult(const StockCase &test, const Scenario &scenario, const Outcome &stock, const Outcome &native)
    {
        if (std::strcmp(test.cluster, "C04989") == 0)
        {
            const uint64_t flags = test.args[1];
            uint32_t expected = static_cast<uint32_t>(flags);
            if ((flags & 1u) == 0u)
            {
                expected = (expected & ~3u) | 2u;
                if (test.inputWords[0] != 1u)
                    expected = (expected & ~3u) | 1u;
                else if (test.inputWords[1] == 1u)
                    expected |= 4u;
            }
            if (flags & 0x800u)
            {
                expected &= ~0x800u;
                if (test.inputWords[2] == 1u)
                    expected |= 0x800u;
            }
            if (flags & 0x100u)
            {
                expected &= ~0x100u;
                if (test.inputWords[3] == 1u)
                    expected |= 0x100u;
            }
            const uint32_t output = static_cast<uint32_t>(test.args[0]);
            const uint32_t optional = static_cast<uint32_t>(test.args[2]);
            return stock.halted && native.halted &&
                std::memcmp(&stock.context, &native.context, kGuestContextSize) == 0 &&
                stock.frame == native.frame && stock.object == native.object &&
                stock.frontierWords == native.frontierWords && stock.cycles == native.cycles &&
                _mm_cvtsi128_si64(stock.context.r[2]) == 1u && stock.context.pc == kHalt &&
                stock.context.branch_pc == test.pc + 0x100u && !stock.context.in_delay_slot &&
                stock.object[1] == expected &&
                (optional == 0u || (optional == output + 4u && stock.object[2] == 1u));
        }
        if (test.parent == 0u)
            return stock.halted && native.halted &&
                std::memcmp(&stock.context, &native.context, kGuestContextSize) == 0 &&
                stock.frame == native.frame && stock.object == native.object &&
                stock.cycles == native.cycles &&
                (scenario.checkpointAt ? stock.cycles > scenario.baseCycles : stock.cycles == scenario.baseCycles) &&
                _mm_cvtsi128_si64(stock.context.r[2]) == test.object && stock.context.pc == kHalt &&
                stock.context.branch_pc == test.pc + 0x38u && !stock.context.in_delay_slot &&
                stock.object[1] == (scenario.initialGuard ? scenario.initialGuard : test.name) &&
                stock.object[2] == (scenario.initialGuard ? 0x20012345u : kData_VtblUserTypeInfo_2d66e0) &&
                stock.object[3] == 0x23112233u && stock.object[4] == 0x11111222u &&
                stock.object[0] == 0x12234567u;
        if (std::strcmp(test.cluster, "C06505") == 0)
        {
            const bool childCold = scenario.initialGuard == 0u;
            const bool parentCold = childCold && scenario.parentGuard == 0u;
            const bool cameraCold = parentCold && scenario.grandparentGuard == 0u;
            // Both calls in each cold initializer cost eight cycles. The
            // scheduler's outer entry and halt costs are paid once.
            const uint64_t baseCycles = !childCold ? 16u :
                scenario.parentGuard ? 32u : scenario.grandparentGuard ? 48u : 56u;
            return stock.halted && native.halted &&
                std::memcmp(&stock.context, &native.context, kGuestContextSize) == 0 &&
                stock.frame == native.frame && stock.object == native.object &&
                stock.parent == native.parent && stock.grandparent == native.grandparent &&
                stock.cycles == native.cycles &&
                (scenario.checkpointAt ? stock.cycles > baseCycles : stock.cycles == baseCycles) &&
                _mm_cvtsi128_si64(stock.context.r[2]) == test.object && stock.context.pc == kHalt &&
                stock.context.branch_pc == test.pc + 0x48u && !stock.context.in_delay_slot &&
                stock.object[1] == (scenario.initialGuard ? scenario.initialGuard : test.name) &&
                stock.object[3] == (scenario.initialGuard ? 0x23112233u : test.parent) &&
                stock.object.front() == 0x12234567u && stock.object.back() == 0x11111222u &&
                stock.parent[1] == (parentCold ? test.parentName : scenario.parentGuard) &&
                stock.parent[3] == (parentCold ? test.grandparent : 0x43112233u) &&
                stock.parent.front() == 0x32234567u && stock.parent.back() == 0x33333444u &&
                stock.grandparent[1] == (cameraCold ? test.grandparentName : scenario.grandparentGuard) &&
                stock.grandparent[2] == (cameraCold ? kData_VtblUserTypeInfo_2d66e0 : 0x60012345u) &&
                stock.grandparent[0] == 0x52234567u && stock.grandparent[3] == 0x63112233u &&
                stock.grandparent[4] == 0x55555666u;
        }
        const bool recoveredGuarded = std::strcmp(test.cluster, "C06132") == 0 ||
                                      std::strcmp(test.cluster, "C06204") == 0;
        const bool childCold = scenario.initialGuard == 0u;
        const bool parentCold = childCold && scenario.parentGuard == 0u;
        const uint64_t baseCycles = recoveredGuarded
            ? (!childCold ? 16u : parentCold ? 32u : 24u)
            : scenario.baseCycles;
        const uint32_t returnOffset = recoveredGuarded ? 0x6cu : 0x48u;
        const bool nestedMemory = !recoveredGuarded ||
            (stock.parent[1] == (parentCold ? test.parentName : scenario.parentGuard) &&
             stock.parent[2] == (parentCold ? kData_VtblUserTypeInfo_2d66e0 : 0x40012345u) &&
             stock.object[3] == (childCold ? test.parent : 0x23112233u));
        return stock.halted && native.halted &&
            std::memcmp(&stock.context, &native.context, kGuestContextSize) == 0 &&
            stock.frame == native.frame && stock.object == native.object && stock.parent == native.parent &&
            stock.grandparent == native.grandparent && nestedMemory &&
            stock.cycles == native.cycles &&
            (scenario.checkpointAt ? stock.cycles > baseCycles : stock.cycles == baseCycles) &&
            _mm_cvtsi128_si64(stock.context.r[2]) == test.object && stock.context.pc == kHalt &&
            stock.context.branch_pc == test.pc + returnOffset && !stock.context.in_delay_slot &&
            stock.object[1] == (scenario.initialGuard ? scenario.initialGuard : test.name) &&
            stock.object[3] == (scenario.initialGuard ? 0x23112233u : test.parent) &&
            stock.object.front() == 0x12234567u && stock.object.back() == 0x11111222u &&
            stock.parent.front() == 0x32234567u && stock.parent.back() == 0x33333444u &&
            ((scenario.initialGuard || scenario.parentGuard) ? stock.parent[1] == scenario.parentGuard
                                                             : stock.parent[1] != 0u);
    }
}

int runDerivedRttiStockProof()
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
    size_t comparisons = 0;
    for (const auto &test : kCases)
    {
        const auto check = [&](const Scenario &scenario) {
            ++comparisons;
            Outcome stock{}, native{};
            if (run(runtime, test, scenario, test.stock, stock) && run(runtime, test, scenario, test.native, native) &&
                sameResult(test, scenario, stock, native))
                return;
            if (failures < 12)
                std::fprintf(stderr, "%s %s %s: halted=%d/%d cycles=%llu/%llu branch=%08x/%08x\n",
                             GA2_DISC_NAME, test.cluster, scenario.name, stock.halted, native.halted,
                             static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
                             stock.context.branch_pc, native.context.branch_pc);
            ++failures;
        };
        if (test.parent == 0u)
            for (const auto &scenario : kCameraScenarios)
                check(scenario);
        else
            for (const auto &scenario : kScenarios)
                check(scenario);
        if (std::strcmp(test.cluster, "C06505") == 0)
            check(kDeepParentWarmGrandparent);
    }
    const Scenario frontierScenario{"frontier flag", 0, 0, 0, 0, 0};
    for (const auto &test : kFrontierCases)
    {
        ++comparisons;
        Outcome stock{}, native{};
        if (run(runtime, test, frontierScenario, test.stock, stock) &&
            run(runtime, test, frontierScenario, test.native, native) &&
            sameResult(test, frontierScenario, stock, native))
            continue;
        if (failures < 12)
        {
            std::fprintf(stderr, "flags=%llx out=%x/%x extra=%x/%x frame=%d context=%d words=%d\n",
                         static_cast<unsigned long long>(test.args[1]), stock.object[1], native.object[1],
                         stock.object[2], native.object[2], stock.frame == native.frame,
                         std::memcmp(&stock.context, &native.context, kGuestContextSize) == 0,
                         stock.frontierWords == native.frontierWords);
            for (unsigned i = 0; i < 32; ++i)
                if (std::memcmp(&stock.context.r[i], &native.context.r[i], 16))
                    std::fprintf(stderr, "r%u %llx/%llx\n", i,
                        static_cast<unsigned long long>(_mm_cvtsi128_si64(stock.context.r[i])),
                        static_cast<unsigned long long>(_mm_cvtsi128_si64(native.context.r[i])));
        }
        if (failures < 12)
            std::fprintf(stderr, "%s %s frontier: halted=%d/%d cycles=%llu/%llu branch=%08x/%08x\n",
                         GA2_DISC_NAME, test.cluster, stock.halted, native.halted,
                         static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles),
                         stock.context.branch_pc, native.context.branch_pc);
        ++failures;
    }
    std::printf("%s derived RTTI wrappers: %zu stock comparisons, %zu failed\n",
                GA2_DISC_NAME, comparisons, failures);
    return failures != 0;
}
GA2_END_DISC_NS

int main()
{
    setenv("GA2_EE_FIBERS", "1", 1);
    setenv("GA2_EE_FIBERS_LEVEL", "3", 1);
    return GA2_DISC_NS::runDerivedRttiStockProof();
}
