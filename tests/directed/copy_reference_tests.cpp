#include "ga2gen.h"
#include "test_support.h"

#include <array>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    struct CopyEntry
    {
        unsigned id;
        uint32_t pc;
        PS2Runtime::RecompiledFunction stock;
        PS2Runtime::RecompiledFunction native;
    };
}
GA2_END_DISC_NS
#include "ga2_copy_references.inc"

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kBase = 0x18000u, kReturn = 0x100200u;
        struct CopyPoint
        {
            R5900Context ctx;
            uint64_t cycles;
            std::array<uint8_t, 0x2000> region;
            std::array<uint8_t, 0x800> low;
        };
        std::vector<CopyPoint> *points;
        unsigned activeId, sample, edits;
        // Simulate guest state changing while a loop is parked. Apply the same edit
        // after recording the original and native states at the selected edge.
        void editCopy(R5900Context &ctx, size_t edge)
        {
            if (sample < 12 || sample > 16)
                return;
            const bool fixed = activeId == 6569 || activeId == 6605;
            const bool block = fixed || activeId == 6199;
            const unsigned outer = activeId == 6605 ? 3 : block ? 8 : 1;
            if (edge != (sample == 16 ? outer : 1))
                return;
            ++edits;
            auto move = [&](unsigned reg, int delta)
            {
                uint32_t value = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[reg]));
                ::ga2::abi::setScalarReg(ctx.r[reg], value + static_cast<uint32_t>(delta));
            };
            const unsigned output = activeId == 6566 || activeId == 6199 ? 4 : 2;
            switch (sample)
            {
            case 12: move(block ? 7 : output, 0x400); break;
            case 13:
                if (block)
                {
                    move(3, 0x400);
                    move(fixed ? 4 : 2, 0x400);
                }
                else if (activeId == 6078)
                    move(4, 8);
                else
                    move(6, 0x400);
                break;
            case 14: move(5, activeId == 6078 ? -8 : -1); break;
            case 15:
                if (block)
                    move(fixed ? 4 : 2, -32);
                else
                {
                    move(output, 0x500);
                    move(5, activeId == 6078 ? 8 : 1);
                }
                break;
            case 16:
                if (activeId == 6078)
                {
                    move(4, 0x300);
                    move(5, 0x300);
                }
                else
                    move(6, 0x300);
                move(output, 0x300);
                break;
            }
        }
        bool recordCopy(PS2Runtime &runtime, R5900Context *ctx)
        {
            auto &p = points->emplace_back();
            std::memcpy(&p.ctx, ctx, sizeof(*ctx));
            p.cycles = runtime.eeScheduler().eeCycleCount();
            std::memcpy(p.region.data(), ::ga2::g_arena + kBase, p.region.size());
            std::memcpy(p.low.data(), ::ga2::g_arena, p.low.size());
            editCopy(*ctx, points->size());
            return true;
        }

        void seedCopy(unsigned id, unsigned i, R5900Context &ctx)
        {
            for (unsigned r = 1; r < 32; ++r)
                ctx.r[r] = _mm_set_epi64x(0x7123456789000000ll + r, 0x6444888800000000ll + r);
            auto set = [&](unsigned r, uint64_t v) { ::ga2::abi::setScalarReg(ctx.r[r], v); };
            const uint32_t align = id == 6078 || id == 6533 || id == 6232 ? 1 : id == 6199 || id == 6566 ? 4 : 8;
            uint64_t src = kBase + 0x200, dst = kBase + 0x1000;
            uint64_t count = i == 0 ? 0 : i == 1 ? 1 : i == 2 ? 4 : 3;
            switch (i)
            {
            case 3: dst = 0; count = 1; break;
            case 4: dst = 0; break;
            case 5: dst = src; break;
            case 6: dst = src + align; break;
            case 7: dst = src - align; break;
            case 8: src += align; break;
            case 9: dst += align; break;
            case 10: src |= 0xabab00000000ull; dst |= 0x123400000000ull; break;
            case 17: dst = 0x100000000ull; break;
            case 11: count = 0x100000002ull; src += 3 * align; dst += 5 * align; break;
            }
            if (id == 6078)
            {
                set(4, src);
                set(5, static_cast<uint32_t>(src + count * 8));
                set(6, dst);
            }
            else
            {
                set(4, dst);
                set(5, count);
                set(6, src);
            }
            set(29, 0x1ff0000u);
            set(31, kReturn);
            ctx.branch_pc = 0x1001f8u;
        }

        int runCopyReferences()
        {
            const int before = ::ga2test::counters().failures;
            auto *saved = ::ga2::g_arena;
            std::vector<uint8_t> left(PS2_RAM_SIZE), right(PS2_RAM_SIZE);
            size_t comparisons = 0, edges = 0;
            for (const auto &entry : kCopyEntries)
            {
                for (unsigned i = 0; i < 18; ++i)
                {
                    activeId = entry.id;
                    sample = i;
                    edits = 0;
                    PS2Runtime original, replacement;
                    R5900Context stock{}, native{};
                    seedCopy(entry.id, i, stock);
                    stock.pc = entry.pc;
                    std::memcpy(&native, &stock, sizeof(stock));
                    std::memset(left.data(), 0xb5 ^ i, left.size());
                    for (unsigned j = 0; j < 0x2000; ++j)
                        left[kBase + j] = static_cast<uint8_t>(j * 53 + (j >> 5) + 73 * i);
                    right = left;
                    original.eeScheduler().reset(left.data(), stock);
                    replacement.eeScheduler().reset(right.data(), native);
                    original.eeScheduler().requestStop();
                    replacement.eeScheduler().requestStop();
                    std::vector<CopyPoint> a, b;
                    ::ga2::g_arena = left.data();
                    points = &a;
                    for (unsigned pass = 0; pass < 40 && stock.pc != kReturn; ++pass)
                    {
                        entry.stock(left.data(), &stock, &original);
                        if (stock.pc != kReturn)
                            recordCopy(original, &stock);
                    }
                    ::ga2::g_arena = right.data();
                    points = &b;
                    auto previous = ::ga2::abi::g_checkpointService;
                    ::ga2::abi::g_checkpointService = &recordCopy;
                    entry.native(right.data(), &native, &replacement);
                    ::ga2::abi::g_checkpointService = previous;
                    points = nullptr;
                    bool same = edits == (i >= 12 && i <= 16 ? 2u : 0u) && stock.pc == kReturn && !stock.in_delay_slot && left == right &&
                                !std::memcmp(&stock, &native, sizeof(stock)) && a.size() == b.size() &&
                                original.eeScheduler().eeCycleCount() == replacement.eeScheduler().eeCycleCount();
                    size_t edge = 0;
                    for (; edge < a.size() && edge < b.size(); ++edge)
                    {
                        const auto &x = a[edge], &y = b[edge];
                        if (std::memcmp(&x.ctx, &y.ctx, sizeof(stock)) || x.cycles != y.cycles ||
                            x.region != y.region || x.low != y.low)
                        {
                            same = false;
                            break;
                        }
                    }
                    if (!same)
                    {
                        std::fprintf(stderr, "%s C%05u case %u edge %zu of %zu/%zu RAM %d branch %x/%x\n",
                                     GA2_DISC_NAME, entry.id, i, edge, a.size(), b.size(), left == right,
                                     stock.branch_pc, native.branch_pc);
                        const auto &x = edge < a.size() ? a[edge].ctx : stock;
                        const auto &y = edge < b.size() ? b[edge].ctx : native;
                        for (unsigned r = 1; r < 32; ++r)
                            if (std::memcmp(&x.r[r], &y.r[r], sizeof(x.r[r])))
                                std::fprintf(stderr, "r%u %llx/%llx\n", r, _mm_cvtsi128_si64(x.r[r]),
                                             _mm_cvtsi128_si64(y.r[r]));
                    }
                    GA2T_CHECK(same);
                    ++comparisons;
                    edges += a.size();
                }
            }
            ::ga2::g_arena = saved;
            const int failures = ::ga2test::counters().failures - before;
            std::fprintf(stderr, "%s copy entries: %zu stock comparisons, %zu checkpoints, %d failed\n",
                         GA2_DISC_NAME, comparisons, edges, failures);
            return failures;
        }
        GA2T_REGISTER(runCopyReferences);
    }
}
GA2_END_DISC_NS
