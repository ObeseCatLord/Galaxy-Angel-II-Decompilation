#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/ee.h"
#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>

struct C02356StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#include "ga2_stock_C02356.inc"

GA2_BEGIN_DISC_NS
void ga2dC02356ProofNote(uint32_t target);
namespace
{
    using ::ga2::gptr;
    constexpr uint32_t kStack = 0x001FF000u;
    constexpr uint32_t kReturn = 0x002B0000u;
    constexpr uint32_t kGame = 0x00500000u;
    constexpr uint32_t kTable = 0x00600000u;
    constexpr uint32_t kObject = 0x00601000u;
    constexpr uint32_t kObjectMatrix = 0x00602000u;
    constexpr uint32_t kPointOut = 0x00603000u;
    constexpr uint32_t kScreenOut = 0x00604000u;
    constexpr uint32_t kSelf = 0x00605000u;
    constexpr uint32_t kDefaultCycles = 0u; // all three production rows are selftimed; JAL charges are explicit

    enum class Root : uint8_t
    {
        Point,
        Embedded,
        Ranged,
    };

    struct Outcome
    {
        R5900Context context{};
        std::array<uint8_t, 16> point{};
        std::array<uint8_t, 8> screen{};
        uint64_t cycles{};
        uint32_t projectCalls{};
        uint32_t rangeCalls{};
        bool halted{};
    };

    Root g_root{};
    Outcome *g_outcome{};
    uint8_t *g_ram{};
    uint64_t g_cycleStart{};
    uint32_t g_nativeProjectCalls{};
    uint32_t g_nativeRangeCalls{};

    uint64_t low(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    uint64_t high(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[reg], 8)));
    }

    const C02356StockBinding *bindingAt(uint32_t pc)
    {
        for (const auto &binding : kC02356StockBindings)
            if (binding.pc == pc)
                return &binding;
        return nullptr;
    }

    void capture(PS2Runtime &runtime, R5900Context *ctx)
    {
        g_outcome->context = *ctx;
        std::memcpy(g_outcome->point.data(), g_ram + kPointOut, g_outcome->point.size());
        std::memcpy(g_outcome->screen.data(), g_ram + kScreenOut, g_outcome->screen.size());
        g_outcome->cycles = runtime.eeScheduler().eeCycleCount() - g_cycleStart;
    }

    void stockFragment(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        if (ctx->pc == kC02356StockEntry)
            ++g_outcome->projectCalls;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        if (ctx->pc == kAddr_Game_RangeBaseOfWord168)
            ++g_outcome->rangeCalls;
#endif
        const C02356StockBinding *const binding = bindingAt(ctx->pc);
        if (!binding)
        {
            std::fprintf(stderr, "[C02356 stock proof] %s: unbound generated PC 0x%08x\n", GA2_DISC_NAME, ctx->pc);
            runtime->eeScheduler().requestStop();
            return;
        }
        binding->function(ram, ctx, runtime);
    }

    void nativeEntry(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        switch (g_root)
        {
        case Root::Point:
            ::ga2::abi::callin<&Game_ProjectObjectPoint, kDefaultCycles>(ram, ctx, runtime);
            return;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        case Root::Embedded:
            ::ga2::abi::callin<&Game_ProjectEmbeddedObjectPoint, kDefaultCycles>(ram, ctx, runtime);
            return;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        case Root::Ranged:
            ::ga2::abi::callin<&Game_ProjectRangedObjectPoint, kDefaultCycles>(ram, ctx, runtime);
            return;
#endif
        default:
            break;
        }
        std::fprintf(stderr, "[C02356 stock proof] %s: unavailable native root\n", GA2_DISC_NAME);
        runtime->eeScheduler().requestStop();
    }

    void halt(uint8_t *, R5900Context *ctx, PS2Runtime *runtime)
    {
        g_outcome->halted = true;
        capture(*runtime, ctx);
        runtime->eeScheduler().requestStop();
    }

    void clearTable()
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
    }

    uint32_t rootEntry(Root root)
    {
        switch (root)
        {
        case Root::Point: return kC02356StockEntry;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        case Root::Embedded: return kC02225StockEntry;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        case Root::Ranged: return kC06926StockEntry;
#endif
        default: break;
        }
        return 0u;
    }

    void writeIdentity(uint32_t matrix)
    {
        for (uint32_t row = 0; row != 4u; ++row)
            for (uint32_t col = 0; col != 4u; ++col)
                ::ga2::store<float>(matrix + row * 16u + col * 4u, row == col ? 1.0f : 0.0f);
    }

    void seedGuest(R5900Context &ctx, bool zeroW, bool gateMiss)
    {
        std::memset(g_ram, 0, PS2_RAM_SIZE);
        ::ga2::store<uint32_t>(kData_GamePtr_2cca6c, kGame);
        writeIdentity(kObjectMatrix);
        writeIdentity(Game_FieldAddr4C0(gptr<void>(kGame)).addr);
        ::ga2::store<uint32_t>(kTable, kObject);
        ::ga2::store<uint32_t>(kObject + 8u, kObjectMatrix);
        ::ga2::store<float>(kObject + 0xD0u, 4.0f);
        ::ga2::store<float>(kObject + 0xD4u, 5.0f);
        ::ga2::store<float>(kObject + 0xD8u, 6.0f);
        ::ga2::store<float>(kObject + 0xDCu, zeroW ? 0.0f : 1.0f);
        std::fill_n(g_ram + kPointOut, 16u, 0xBBu);
        std::fill_n(g_ram + kScreenOut, 8u, 0xAAu);
        if (g_root == Root::Embedded)
        {
#if GA2_DISC_IS(EIGOU_1)
            ::ga2::store<int32_t>(kSelf + 0x16Cu, gateMiss ? 7 : 0x14);
#else
            ::ga2::store<int32_t>(kSelf + 0x16Cu, gateMiss ? 7 : 0x0A);
#endif
        }
        else if (g_root == Root::Ranged)
            ::ga2::store<uint32_t>(kSelf + 0x168u, gateMiss ? 55u : 0x0Au);

        ctx = R5900Context{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[4], g_root == Root::Point ? 0x12345678u : kSelf);
        ::ga2::abi::setScalarReg(ctx.r[5], kScreenOut);
        ::ga2::abi::setScalarReg(ctx.r[6], kPointOut);
        ::ga2::abi::setScalarReg(ctx.r[7], kTable);
        ::ga2::abi::setScalarReg(ctx.r[8], 0u);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        for (unsigned reg = 0u; reg < 32u; ++reg)
            ctx.f[reg] = static_cast<float>(reg) * 0.25f - 2.0f;
        for (unsigned reg = 0u; reg < 32u; ++reg)
            ctx.vu0_vf[reg] = _mm_set_ps(10.0f + reg, 6.0f + reg, 2.0f + reg, 1.0f + reg);
        ctx.vu0_acc = _mm_set_ps(4.0f, 3.0f, 2.0f, 1.0f);
        ctx.pc = rootEntry(g_root);
        ctx.branch_pc = 0x00123400u;
    }

    bool runOne(PS2Runtime &runtime, uint8_t *ram, Root root, bool zeroW, bool native, Outcome &out, bool gateMiss = false)
    {
        clearTable();
        out = Outcome{};
        g_root = root;
        g_outcome = &out;
        g_nativeProjectCalls = 0u;
        g_nativeRangeCalls = 0u;
        g_ram = ram;
        R5900Context initial{};
        seedGuest(initial, zeroW, gateMiss);

        if (native)
        {
            if (!runtime.registerFunction(rootEntry(root), &nativeEntry))
                return false;
        }
        else
        {
            for (const auto &binding : kC02356StockBindings)
                if (!runtime.registerFunction(binding.pc, &stockFragment))
                    return false;
        }
        if (!runtime.registerFunction(kReturn, &halt))
            return false;
        runtime.eeScheduler().reset(ram, initial);
        runtime.eeScheduler().bindMainContextForSyscall(initial, ram);
        runtime.configureGuestHeap(0x00800000u, 0x00900020u);
        if (!runtime.eeScheduler().currentContext())
            return false;
        g_cycleStart = runtime.eeScheduler().eeCycleCount();
        runtime.eeScheduler().run();
        if (native)
        {
            out.projectCalls = g_nativeProjectCalls;
            out.rangeCalls = g_nativeRangeCalls;
        }
        return out.halted;
    }

    bool same(const Outcome &stock, const Outcome &native)
    {
        return stock.halted && native.halted && stock.cycles == native.cycles &&
               stock.projectCalls == native.projectCalls && stock.rangeCalls == native.rangeCalls &&
               std::memcmp(&stock.context, &native.context, sizeof(R5900Context)) == 0 &&
               stock.point == native.point && stock.screen == native.screen;
    }

    uint32_t floatBits(float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    bool vecEqual(__m128 a, __m128 b)
    {
        return _mm_movemask_epi8(_mm_cmpeq_epi32(_mm_castps_si128(a), _mm_castps_si128(b))) == 0xffff;
    }

    void reportVector(const char *name, __m128 stock, __m128 native)
    {
        alignas(16) uint32_t s[4], n[4];
        _mm_store_si128(reinterpret_cast<__m128i *>(s), _mm_castps_si128(stock));
        _mm_store_si128(reinterpret_cast<__m128i *>(n), _mm_castps_si128(native));
        std::fprintf(stderr, "  %s stock=(%08x,%08x,%08x,%08x) native=(%08x,%08x,%08x,%08x)\n",
                     name, s[0], s[1], s[2], s[3], n[0], n[1], n[2], n[3]);
    }

    void explainDifference(const Outcome &stock, const Outcome &native)
    {
        const R5900Context &s = stock.context;
        const R5900Context &n = native.context;
        bool reported = false;
#define REPORT_U64(field)                                                                                              \
        do                                                                                                             \
        {                                                                                                              \
            if (s.field != n.field)                                                                                    \
            {                                                                                                          \
                std::fprintf(stderr, "  %s stock=%llx native=%llx\n", #field,                                    \
                             static_cast<unsigned long long>(s.field), static_cast<unsigned long long>(n.field));       \
                reported = true;                                                                                      \
            }                                                                                                          \
        } while (false)
#define REPORT_U32(field)                                                                                              \
        do                                                                                                             \
        {                                                                                                              \
            if (s.field != n.field)                                                                                    \
            {                                                                                                          \
                std::fprintf(stderr, "  %s stock=%08x native=%08x\n", #field, s.field, n.field);                   \
                reported = true;                                                                                      \
            }                                                                                                          \
        } while (false)
        REPORT_U32(pc);
        REPORT_U64(insn_count);
        REPORT_U64(hi);
        REPORT_U64(lo);
        REPORT_U64(hi1);
        REPORT_U64(lo1);
        REPORT_U32(sa);
        REPORT_U32(cop0_index);
        REPORT_U32(cop0_random);
        REPORT_U32(cop0_entrylo0);
        REPORT_U32(cop0_entrylo1);
        REPORT_U32(cop0_context);
        REPORT_U32(cop0_pagemask);
        REPORT_U32(cop0_wired);
        REPORT_U32(cop0_badvaddr);
        REPORT_U32(cop0_count);
        REPORT_U32(cop0_entryhi);
        REPORT_U32(cop0_compare);
        REPORT_U32(cop0_status);
        REPORT_U32(cop0_cause);
        REPORT_U32(cop0_epc);
        REPORT_U32(cop0_prid);
        REPORT_U32(cop0_config);
        REPORT_U32(cop0_badpaddr);
        REPORT_U32(cop0_debug);
        REPORT_U32(cop0_perf);
        REPORT_U32(cop0_taglo);
        REPORT_U32(cop0_taghi);
        REPORT_U32(cop0_errorepc);
        REPORT_U32(llbit);
        REPORT_U32(lladdr);
        if (s.in_delay_slot != n.in_delay_slot)
        {
            std::fprintf(stderr, "  in_delay_slot stock=%u native=%u\n", s.in_delay_slot ? 1u : 0u,
                         n.in_delay_slot ? 1u : 0u);
            reported = true;
        }
        REPORT_U32(branch_pc);
        REPORT_U32(vu0_status);
        REPORT_U32(vu0_mac_flags);
        REPORT_U32(vu0_clip_flags);
        REPORT_U32(vu0_clip_flags2);
        REPORT_U32(vu0_cmsar0);
        REPORT_U32(vu0_cmsar1);
        REPORT_U32(vu0_cmsar2);
        REPORT_U32(vu0_cmsar3);
        REPORT_U32(vu0_vpu_stat);
        REPORT_U32(vu0_vpu_stat2);
        REPORT_U32(vu0_vpu_stat3);
        REPORT_U32(vu0_vpu_stat4);
        REPORT_U32(vu0_tpc);
        REPORT_U32(vu0_tpc2);
        REPORT_U32(vu0_fbrst);
        REPORT_U32(vu0_fbrst2);
        REPORT_U32(vu0_fbrst3);
        REPORT_U32(vu0_fbrst4);
        REPORT_U32(vu0_itop);
        REPORT_U32(vu0_top);
        REPORT_U32(vu0_info);
        REPORT_U32(vu0_xitop);
        REPORT_U32(vu0_pc);
        REPORT_U32(fcr31);
        if (floatBits(s.f_acc) != floatBits(n.f_acc))
        {
            std::fprintf(stderr, "  f_acc stock=%08x native=%08x\n", floatBits(s.f_acc), floatBits(n.f_acc));
            reported = true;
        }
        for (unsigned reg = 0u; reg != 32u; ++reg)
        {
            if (_mm_movemask_epi8(_mm_cmpeq_epi32(s.r[reg], n.r[reg])) != 0xffff)
            {
                std::fprintf(stderr, "  r%u stock=(%016llx,%016llx) native=(%016llx,%016llx)\n", reg,
                             static_cast<unsigned long long>(low(s, reg)), static_cast<unsigned long long>(high(s, reg)),
                             static_cast<unsigned long long>(low(n, reg)), static_cast<unsigned long long>(high(n, reg)));
                reported = true;
            }
            if (floatBits(s.f[reg]) != floatBits(n.f[reg]))
            {
                std::fprintf(stderr, "  f%u stock=%08x native=%08x\n", reg, floatBits(s.f[reg]), floatBits(n.f[reg]));
                reported = true;
            }
            if (!vecEqual(s.vu0_vf[reg], n.vu0_vf[reg]))
            {
                char name[24];
                std::snprintf(name, sizeof(name), "vf%u", reg);
                reportVector(name, s.vu0_vf[reg], n.vu0_vf[reg]);
                reported = true;
            }
            if (s.vi[reg % 16u] != n.vi[reg % 16u] && reg < 16u)
            {
                std::fprintf(stderr, "  vi%u stock=%04x native=%04x\n", reg, s.vi[reg], n.vi[reg]);
                reported = true;
            }
            if (s.cop2_ccr[reg] != n.cop2_ccr[reg])
            {
                std::fprintf(stderr, "  cop2_ccr[%u] stock=%08x native=%08x\n", reg,
                             s.cop2_ccr[reg], n.cop2_ccr[reg]);
                reported = true;
            }
        }
        if (floatBits(s.vu0_q) != floatBits(n.vu0_q))
        {
            std::fprintf(stderr, "  vu0_q stock=%08x native=%08x\n", floatBits(s.vu0_q), floatBits(n.vu0_q));
            reported = true;
        }
        if (floatBits(s.vu0_p) != floatBits(n.vu0_p))
        {
            std::fprintf(stderr, "  vu0_p stock=%08x native=%08x\n", floatBits(s.vu0_p), floatBits(n.vu0_p));
            reported = true;
        }
        if (floatBits(s.vu0_i) != floatBits(n.vu0_i))
        {
            std::fprintf(stderr, "  vu0_i stock=%08x native=%08x\n", floatBits(s.vu0_i), floatBits(n.vu0_i));
            reported = true;
        }
        if (!vecEqual(s.vu0_acc, n.vu0_acc))
        {
            reportVector("vu0_acc", s.vu0_acc, n.vu0_acc);
            reported = true;
        }
        if (!vecEqual(s.vu0_r, n.vu0_r))
        {
            reportVector("vu0_r", s.vu0_r, n.vu0_r);
            reported = true;
        }
        for (unsigned i = 0u; i != 4u; ++i)
            if (floatBits(s.vu0_cf[i]) != floatBits(n.vu0_cf[i]))
            {
                std::fprintf(stderr, "  vu0_cf[%u] stock=%08x native=%08x\n", i,
                             floatBits(s.vu0_cf[i]), floatBits(n.vu0_cf[i]));
                reported = true;
            }
        if (stock.point != native.point)
        {
            for (size_t i = 0u; i != stock.point.size(); ++i)
                if (stock.point[i] != native.point[i])
                {
                    std::fprintf(stderr, "  point RAM+0x%zx stock=%02x native=%02x\n", i,
                                 stock.point[i], native.point[i]);
                    break;
                }
            reported = true;
        }
        if (stock.screen != native.screen)
        {
            for (size_t i = 0u; i != stock.screen.size(); ++i)
                if (stock.screen[i] != native.screen[i])
                {
                    std::fprintf(stderr, "  screen RAM+0x%zx stock=%02x native=%02x\n", i,
                                 stock.screen[i], native.screen[i]);
                    break;
                }
            reported = true;
        }
        if (!reported && std::memcmp(&s, &n, sizeof(R5900Context)) != 0)
        {
            const auto *sb = reinterpret_cast<const uint8_t *>(&s);
            const auto *nb = reinterpret_cast<const uint8_t *>(&n);
            for (size_t i = 0u; i < sizeof(R5900Context); ++i)
                if (sb[i] != nb[i])
                {
                    std::fprintf(stderr, "  context byte +0x%zx stock=%02x native=%02x (padding or unlisted field)\n",
                                 i, sb[i], nb[i]);
                    break;
                }
        }
#undef REPORT_U32
#undef REPORT_U64
    }

    bool compareCase(PS2Runtime &runtime, uint8_t *ram, Root root, bool zeroW, bool gateMiss = false)
    {
        Outcome stock{}, native{};
        const bool stockRan = runOne(runtime, ram, root, zeroW, false, stock, gateMiss);
        const bool nativeRan = runOne(runtime, ram, root, zeroW, true, native, gateMiss);
        const uint32_t expectedProjectCalls = root == Root::Point || !gateMiss ? 1u : 0u;
        const uint32_t expectedRangeCalls = root == Root::Ranged ? 1u : 0u;
        const bool expectedCalls = stock.projectCalls == expectedProjectCalls && native.projectCalls == expectedProjectCalls &&
                                   stock.rangeCalls == expectedRangeCalls && native.rangeCalls == expectedRangeCalls;
        if (!stockRan || !nativeRan || !same(stock, native) || !expectedCalls)
        {
            std::fprintf(stderr, "[C02356 stock proof] %s root=%u W=%s stock-ran=%u native-ran=%u cycles=%llu/%llu\n",
                         GA2_DISC_NAME, static_cast<unsigned>(root), gateMiss ? "gate-miss" : (zeroW ? "zero" : "nonzero"),
                         stockRan ? 1u : 0u, nativeRan ? 1u : 0u,
                         static_cast<unsigned long long>(stock.cycles),
                         static_cast<unsigned long long>(native.cycles));
            std::fprintf(stderr, "  calls project=%u/%u range=%u/%u\n", stock.projectCalls, native.projectCalls,
                         stock.rangeCalls, native.rangeCalls);
            if (stockRan && nativeRan)
                explainDifference(stock, native);
            return false;
        }
        return true;
    }
}
GA2_END_DISC_NS

void GA2_DISC_NS::ga2dC02356ProofNote(uint32_t target)
{
    if (target == 0xC02356u)
        ++GA2_DISC_NS::g_nativeProjectCalls;
    else if (target == 0xC06846u)
        ++GA2_DISC_NS::g_nativeRangeCalls;
}

int main()
{
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    uint8_t *const ram = runtime.memory().getRDRAM();
    if (!ram)
        return 1;
    uint8_t *const previousArena = ::ga2::g_arena;
    ::ga2::g_arena = ram;
    bool ok = true;
    ok &= GA2_DISC_NS::compareCase(runtime, ram, GA2_DISC_NS::Root::Point, true);
    ok &= GA2_DISC_NS::compareCase(runtime, ram, GA2_DISC_NS::Root::Point, false);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    ok &= GA2_DISC_NS::compareCase(runtime, ram, GA2_DISC_NS::Root::Embedded, false);
    ok &= GA2_DISC_NS::compareCase(runtime, ram, GA2_DISC_NS::Root::Embedded, false, true);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ok &= GA2_DISC_NS::compareCase(runtime, ram, GA2_DISC_NS::Root::Ranged, false);
    ok &= GA2_DISC_NS::compareCase(runtime, ram, GA2_DISC_NS::Root::Ranged, false, true);
#endif
    ::ga2::g_arena = previousArena;
    if (ok)
        std::printf("%s C02356 generated-stock projection proof passed\n", GA2_DISC_NAME);
    return ok ? 0 : 1;
}
