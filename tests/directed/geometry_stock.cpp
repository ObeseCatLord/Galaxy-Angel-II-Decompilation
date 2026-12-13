#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <bit>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string_view>
#include <vector>

#include "ga2_geometry_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = 0x00100000u;
const uint32_t g_ps2RecompiledFunctionTableEnd = 0x00300000u;
constexpr uint32_t kSlots = (0x300000u - 0x100000u) / 4u;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = kSlots;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[kSlots]{};

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kHalt = 0x00100100u;
    constexpr uint32_t kStack = 0x01fc0000u;

    void setScalarReg(__m128i &reg, uint64_t value) { std::memcpy(&reg, &value, sizeof(value)); }

#include "geometry_cases.inc"

    struct Result
    {
        R5900Context state{};
        uint64_t cycles{};
        bool halted{};
        std::vector<uint8_t> ram;
    };
    Result *current = nullptr;

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *rt)
    {
        current->state = *ctx;
        current->cycles = rt->eeScheduler().eeCycleCount();
        current->ram.assign(ram, ram + PS2_RAM_SIZE);
        current->halted = true;
        rt->eeScheduler().requestStop();
    }

    bool invoke(PS2Runtime &rt, uint8_t *ram, const GeometryEntry &test, unsigned variant,
                bool native, Result &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        if (!rt.registerFunction(kHalt, &halt)) return false;
        if (native)
        {
            if (!rt.registerFunction(test.pc, test.native)) return false;
        }
        else
        {
            for (const auto &binding : kBindings)
                if (!rt.registerFunction(binding.pc, binding.fn)) return false;
        }

        R5900Context ctx{};
        for (unsigned i = 1; i < 32; ++i)
        {
            ctx.r[i] = _mm_set_epi64x(0x1234000000000000ull + i, 0x500u + i);
            ctx.f[i] = -0.25f * i;
        }
        ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.f, 0.f, 0.f);
        setScalarReg(ctx.r[29], kStack);
        setScalarReg(ctx.r[31], kHalt);
        ctx.pc = test.pc;
        ctx.branch_pc = 0x00100600u;
        std::memset(ram, 0, PS2_RAM_SIZE);
        std::memset(ram + kStack - 0x400u, 0x5a, 0x400u);
        if (std::string_view(test.cluster) == "C01767") seedGrid(ram, ctx, variant);
        else if (std::string_view(test.cluster) == "C02337") seedCollect(ram, ctx, variant);
        else seedFilter(ram, ctx, variant);
        auto &scheduler = rt.eeScheduler();
        scheduler.reset(ram, ctx);
        current = &out;
        scheduler.run();
        current = nullptr;
        return out.halted;
    }

    bool compare(const Result &a, const Result &b)
    {
        const auto diff = std::mismatch(a.ram.begin(), a.ram.end(), b.ram.begin());
        unsigned gpr = 0, fpr = 0, vu = 0;
        for (unsigned i = 0; i < 32; ++i)
        {
            if (std::memcmp(&a.state.r[i], &b.state.r[i], 16)) gpr |= 1u << i;
            if (std::memcmp(&a.state.f[i], &b.state.f[i], 4)) fpr |= 1u << i;
            if (std::memcmp(&a.state.vu0_vf[i], &b.state.vu0_vf[i], 16)) vu |= 1u << i;
        }
        if (a.cycles == b.cycles && diff.first == a.ram.end() &&
            !std::memcmp(&a.state, &b.state, sizeof(R5900Context))) return true;
        const auto first = std::mismatch(a.ram.begin(), a.ram.begin() + kStack - 0x400u, b.ram.begin());
        std::fprintf(stderr, "v0=%08x/%08x ", unsigned(_mm_cvtsi128_si32(a.state.r[2])),
                     unsigned(_mm_cvtsi128_si32(b.state.r[2])));
        if (diff.first != a.ram.end())
            std::fprintf(stderr, "bytes=%02x/%02x ", unsigned(*diff.first), unsigned(*diff.second));
        std::fprintf(stderr, "ram=%08x data=%08x gpr=%08x fpr=%08x vu=%08x branch=%08x/%08x cycles=%llu/%llu\n",
                     diff.first == a.ram.end() ? 0xffffffffu : unsigned(diff.first - a.ram.begin()),
                     first.first == a.ram.begin() + kStack - 0x400u ? 0xffffffffu : unsigned(first.first - a.ram.begin()),
                     gpr, fpr, vu, a.state.branch_pc, b.state.branch_pc,
                     static_cast<unsigned long long>(a.cycles), static_cast<unsigned long long>(b.cycles));
        return false;
    }
}

int runGeometry(std::string_view only)
{
    PS2Runtime rt;
    if (!rt.memory().initialize()) return 2;
    auto *ram = rt.memory().getRDRAM();
    if (!ram) return 2;
    ::ga2::g_arena = ram;
    unsigned count = 0, failures = 0;
    for (const auto &test : kGeometry)
    {
        const auto id = std::string_view(test.cluster);
        if (!only.empty() && only != id) continue;
        const unsigned variants = id == "C01767" ? kGridCases : id == "C02337" ? kCollectCases : kFilterCases;
        for (unsigned v = 0; v < variants; ++v)
        {
            Result stock, native;
            std::fprintf(stderr, "%s %s %u ", GA2_DISC_NAME, test.cluster, v);
            constexpr int expectedCollect[] = {2, 0, 1, 1, 0, 0};
            if (!invoke(rt, ram, test, v, false, stock) || !invoke(rt, ram, test, v, true, native))
                return 2;
            if (id == "C02337" && _mm_cvtsi128_si32(stock.state.r[2]) != expectedCollect[v])
            {
                std::fprintf(stderr, "unexpected stock output count %d\n", _mm_cvtsi128_si32(stock.state.r[2]));
                ++failures;
            }
            if (id == "C02338" && v >= 6)
            {
                uint32_t slots[3];
                std::memcpy(slots, stock.ram.data() + 0x00900300u, sizeof(slots));
                if (slots[0] != 0x00900600u || slots[1] != ((v == 6 || v == 9) ? 0x00900800u : 0u) || slots[2])
                {
                    std::fprintf(stderr, "unexpected retail slots %x %x %x\n", slots[0], slots[1], slots[2]);
                    ++failures;
                }
            }
            if (!compare(stock, native)) ++failures;
            else std::fprintf(stderr, "pass\n");
            ++count;
        }
    }
    std::printf("%s geometry: %u stock comparisons, %u failed\n", GA2_DISC_NAME, count, failures);
    return failures || !count;
}
GA2_END_DISC_NS

int main(int argc, char **argv) { return GA2_DISC_NS::runGeometry(argc > 1 ? argv[1] : ""); }
