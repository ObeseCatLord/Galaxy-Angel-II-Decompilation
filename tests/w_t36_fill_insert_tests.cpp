// Art-free tests of the t36 vector insert(position, count, value) functions (C06226, C06521: 8 byte elements;
// C06547: 0x24 byte elements; C06562: 4 byte elements) against an independent model: the element order, the
// capacity rule (room is kept when `count` fits, otherwise the buffer grows to size + max(size, count)) and the count
// register being a whole 64-bit value (upper bits force the reallocation path).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_support.h"
#include <cstdio>

#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    namespace
    {
        constexpr uint32_t self = 0x00900000u, valueSlot = 0x00920000u, block = 0x00a00000u, stack = 0x01fc0000u;
        constexpr uint64_t returnAddress = 0xabcdef0012345000ull;

        using Fn = void (*)(gptr<void>, gptr<void>, uint64_t, gptr<const void>);
        struct Case
        {
            Fn fn;
            uint32_t entry, jr, record;
        };

        struct Op
        {
            unsigned position; // element index (clamped to the size)
            uint32_t count;
            bool upper; // set bits 32.. of the count register
        };

        void sequence(const Case &c, bool guest, R5900Context &ctx)
        {
            installArena();
            seedHeap(kData_Heap_Default, block, 0x10000u);
            put32(self + 4u, 0u);
            put32(self + 8u, 0u);
            put32(self + 0xcu, 0u);
            const uint32_t words = c.record / 4u;
            std::vector<std::vector<uint32_t>> model;
            uint32_t capacity = 0;
            const Op ops[] = {{0, 3, false}, {1, 1, false}, {0, 5, false}, {2, 2, false}, {99, 4, false}, {3, 0, false},
                              {0, 1, false}, {4, 2, true}, {9, 1, false}, {99, 2, false}, {5, 3, false}, {1, 4, true}};
            unsigned step = 0;
            for (const Op &op : ops)
            {
                ++step;
                const unsigned index = op.position < model.size() ? op.position : static_cast<unsigned>(model.size());
                std::vector<uint32_t> value(words);
                for (uint32_t w = 0; w < words; ++w)
                    value[w] = 0x10000u * step + w * 0x111u + 5u;
                std::memcpy(mem(valueSlot), value.data(), c.record);
                const uint32_t begin = get32(self + 4u);
                ctx = R5900Context{};
                set(ctx, 29u, stack);
                set(ctx, 31u, returnAddress);
                for (unsigned r = 16; r <= 23; ++r)
                    set(ctx, r, 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r);
                set(ctx, 30u, 0x7777777700000001ull);
                set(ctx, 4u, self);
                set(ctx, 5u, begin + index * c.record);
                set(ctx, 6u, op.count | (op.upper ? 0x100000000ull : 0u));
                set(ctx, 7u, valueSlot);
                ctx.pc = guest ? c.entry : 0u;
                ctx.branch_pc = 0x123456u;
                ::ga2::g_env.ctx = &ctx;
                const uint64_t count = op.count | (op.upper ? 0x100000000ull : 0u);
                c.fn(gptr<void>(self), gptr<void>(begin + index * c.record), count, gptr<const void>(valueSlot));
                // the model
                if (op.count != 0)
                {
                    const bool room = capacity - model.size() >= op.count && !op.upper;
                    if (!room)
                        capacity = static_cast<uint32_t>(model.size()) +
                                   (model.size() < (op.upper ? 0x100000000ull | op.count : op.count) ? op.count : static_cast<uint32_t>(model.size()));
                    model.insert(model.begin() + index, op.count, value);
                }
                const uint32_t nowBegin = get32(self + 4u);
                if (!model.empty() && !(nowBegin >= block && nowBegin < block + 0x10000u))
                    std::fprintf(stderr, "[t36] fill guest=%d rec=%u step=%u begin=%x end=%x cap=%x\n", guest, c.record, step, nowBegin, get32(self + 8u), get32(self + 0xcu));
                GA2T_CHECK(get32(self + 8u) == nowBegin + model.size() * c.record);
                if (get32(self + 0xcu) != nowBegin + capacity * c.record)
                    std::fprintf(stderr, "[t36] cap guest=%d rec=%u step=%u count=%u upper=%d size=%zu cap=%u got=%u\n", guest, c.record, step, op.count, op.upper, model.size(), capacity, (get32(self + 0xcu) - nowBegin) / c.record);
                GA2T_CHECK(get32(self + 0xcu) == nowBegin + capacity * c.record);
                if (!model.empty())
                    GA2T_CHECK(nowBegin >= block && nowBegin < block + 0x10000u);
                bool ok = true;
                for (size_t i = 0; i < model.size(); ++i)
                    ok = ok && std::memcmp(mem(nowBegin + static_cast<uint32_t>(i) * c.record), model[i].data(), c.record) == 0;
                GA2T_CHECK(ok);
                if (guest)
                {
                    for (unsigned r = 16; r <= 23; ++r)
                        GA2T_CHECK(get(ctx, r) == 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r);
                    GA2T_CHECK(get(ctx, 30u) == 0x7777777700000001ull);
                    GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == c.entry + c.jr &&
                               !ctx.in_delay_slot);
                }
            }
        }
    }

    int runWT36FillInsertTests()
    {
        std::fprintf(stderr, "[t36] runWT36FillInsertTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        const Case cases[] = {
            {&Game_SeParamVecFillInsert_C06226, kAddr_Game_SeParamVecFillInsert_C06226, 0x2b4u, 8u},
            {&Game_Id2IdVecFillInsert_C06521, kAddr_Game_Id2IdVecFillInsert_C06521, 0x2b4u, 8u},
            {&Game_ChapFlowDataFillInsert_C06547, kAddr_Game_ChapFlowDataFillInsert_C06547, 0x500u, 0x24u},
            {&Game_MeTmplFillInsert_C06562, kAddr_Game_MeTmplFillInsert_C06562, 0x254u, 4u},
        };
        for (const auto &c : cases)
            for (const bool guest : {false, true})
            {
                auto &ctx = installContext();
                RuntimeScope scope(ctx);
                GA2T_CHECK(scope.ready);
                if (scope.ready)
                    sequence(c, guest, ctx);
            }
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT36FillInsertTests);
}
GA2_END_DISC_NS
