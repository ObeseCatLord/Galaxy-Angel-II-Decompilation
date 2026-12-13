#include "ga2gen.h"
#include "test_support.h"

#include <array>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    struct EarlyEntry
    {
        unsigned id;
        uint32_t pc;
        PS2Runtime::RecompiledFunction stock;
        PS2Runtime::RecompiledFunction native;
    };
}
GA2_END_DISC_NS
#include "ga2_early_references.inc"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kObject = 0x18000u, kChild = 0x21000u;
        constexpr uint32_t kExit = 0x100200u, kSp = 0x1ff0000u;
        constexpr uint64_t kHigh = 0x100000000ull;
        constexpr std::array<uint64_t, 6> kValues{0u, 1u, 0x7fffffffu, 0x80000000u, kHigh, ~0ull};

        void seedEarly(const EarlyEntry &entry, size_t i, R5900Context &ctx, uint8_t *memory)
        {
            const auto put = [&](unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(ctx.r[r], v); };
            const auto word = [&](uint32_t p, uint32_t v) { std::memcpy(memory + p, &v, 4); };
            for (unsigned r = 1; r < 32; ++r)
                ctx.r[r] = _mm_set_epi64x(0x789abcde003300ll + r, 0x567800000000ll + 31*i + r);
            ctx.pc = entry.pc;
            ctx.branch_pc = kExit - 8;
            put(29, kSp);
            put(31, kExit);
            put(4, kHigh | kObject);
            put(5, 0x7654321000000000ull | (0x81234567u + i));
            put(6, 0x89abcdef00000000ull | (0x78563412u - i));
            switch (entry.id)
            {
            case 1590:
            {
                constexpr std::array<uint64_t, 10> indices{0, 0, 7, 7, 8, ~0ull, ~1ull, kHigh, ~0xffffffffull, 1};
                put(5, indices[i]);
                put(6, i == 9 ? kHigh : i & 1u);
                break;
            }
            case 4452:
            {
                constexpr std::array<uint32_t, 6> states{0, 2, 1, 2, ~0u, 2};
                word(kObject + 0x9c, states[i]);
                word(kObject + 0x94, kChild);
                word(kChild + 8, static_cast<uint32_t>(kValues[i]));
                break;
            }
            case 4566:
                word(kObject, i == 4 ? kObject : kChild);
                word(kChild, static_cast<uint32_t>(kValues[i]));
                break;
            case 4571:
                put(4, i == 4 ? kHigh : (i >> 1u) & 1u);
                put(5, i == 5 ? kHigh : i & 1u);
                break;
            case 4432:
            case 5829:
                put(4, kValues[i]);
                break;
            }
        }

        int runEarlyReferences()
        {
            const int before = ::ga2test::counters().failures;
            auto *saved = ::ga2::g_arena;
            PS2Runtime runtime;
            std::vector<uint8_t> left(PS2_RAM_SIZE), right(PS2_RAM_SIZE);
            size_t comparisons = 0;
            for (const auto &entry : kEarlyEntries)
            {
                const size_t count = entry.id == 1590 ? 10u : kValues.size();
                for (size_t i = 0; i < count; ++i)
                {
                    R5900Context stock{}, native{};
                    std::memset(left.data(), i & 1u ? 0x43 : 0xb5, left.size());
                    seedEarly(entry, i, stock, left.data());
                    std::memcpy(&native, &stock, sizeof(stock));
                    right = left;
                    const auto start = runtime.eeScheduler().eeCycleCount();
                    ::ga2::g_arena = left.data();
                    entry.stock(left.data(), &stock, &runtime);
                    const auto middle = runtime.eeScheduler().eeCycleCount();
                    ::ga2::g_arena = right.data();
                    entry.native(right.data(), &native, &runtime);
                    const auto end = runtime.eeScheduler().eeCycleCount();
                    const bool same = stock.pc == kExit && !stock.in_delay_slot &&
                                      start == middle && middle == end && left == right &&
                                      std::memcmp(&stock, &native, sizeof(stock)) == 0;
                    if (!same)
                    {
                        std::fprintf(stderr, "%s C%05u sample %zu PC %x/%x branch %x/%x RAM %d cycles %llu/%llu\n",
                                     GA2_DISC_NAME, entry.id, i, stock.pc, native.pc, stock.branch_pc, native.branch_pc,
                                     left == right, static_cast<unsigned long long>(middle - start),
                                     static_cast<unsigned long long>(end - middle));
                        for (unsigned r = 0; r < 32; ++r)
                            if (std::memcmp(&stock.r[r], &native.r[r], sizeof(stock.r[r])))
                                std::fprintf(stderr, "r%u %llx/%llx\n", r, _mm_cvtsi128_si64(stock.r[r]),
                                             _mm_cvtsi128_si64(native.r[r]));
                    }
                    GA2T_CHECK(same);
                    ++comparisons;
                }
            }
            ::ga2::g_arena = saved;
            const int failures = ::ga2test::counters().failures - before;
            std::fprintf(stderr, "%s early entries: %zu stock comparisons, %d failed\n",
                         GA2_DISC_NAME, comparisons, failures);
            return failures;
        }
        GA2T_REGISTER(runEarlyReferences);
    }
}
GA2_END_DISC_NS
