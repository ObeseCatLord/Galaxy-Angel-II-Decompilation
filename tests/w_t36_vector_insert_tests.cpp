// Art-free tests of the t36 vector insertions (C06426, C07278: 0x14 byte records; C06440: 0x18 byte records). The
// expected vector is an independent model: the record order after each insertion and the capacity rule (a full vector
// of n records gets room for 2n, an empty one for 1).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_support.h"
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

        using Fn = void (*)(gptr<void>, gptr<void>, gptr<const void>);
        struct Case
        {
            Fn fn;
            uint32_t entry, jr, record, raSlot;
        };

        void sequence(const Case &c, bool guest, R5900Context &ctx)
        {
            installArena();
            seedHeap(kData_Heap_Default, block, 0x8000u);
            put32(self + 4u, 0u);
            put32(self + 8u, 0u);
            put32(self + 0xcu, 0u);
            const uint32_t words = c.record / 4u;
            std::vector<std::vector<uint32_t>> model;
            uint32_t capacity = 0;
            const unsigned positions[] = {0, 1, 0, 3, 2, 5, 0, 7, 8, 4, 10, 11};
            for (unsigned step = 0; step < 12u; ++step)
            {
                const unsigned index = positions[step] < model.size() ? positions[step] : static_cast<unsigned>(model.size());
                std::vector<uint32_t> value(words);
                for (uint32_t w = 0; w < words; ++w)
                    value[w] = 0x10000u * (step + 1u) + w * 0x111u + 7u;
                std::memcpy(mem(valueSlot), value.data(), c.record);
                const uint32_t begin = get32(self + 4u);
                const uint32_t position = begin + index * c.record;
                ctx = R5900Context{};
                set(ctx, 29u, stack);
                set(ctx, 31u, returnAddress);
                for (unsigned r = 16; r <= 21; ++r)
                    set(ctx, r, 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r);
                set(ctx, 4u, self);
                set(ctx, 5u, position);
                set(ctx, 6u, valueSlot);
                ctx.pc = guest ? c.entry : 0u;
                ctx.branch_pc = 0x123456u;
                ::ga2::g_env.ctx = &ctx;
                c.fn(gptr<void>(self), gptr<void>(position), gptr<const void>(valueSlot));
                // the model
                if (model.size() == capacity)
                    capacity = model.empty() ? 1u : 2u * static_cast<uint32_t>(model.size());
                model.insert(model.begin() + index, value);
                const uint32_t nowBegin = get32(self + 4u);
                GA2T_CHECK(get32(self + 8u) == nowBegin + model.size() * c.record);
                GA2T_CHECK(get32(self + 0xcu) == nowBegin + capacity * c.record);
                GA2T_CHECK(nowBegin >= block && nowBegin < block + 0x8000u);
                bool ok = true;
                for (size_t i = 0; i < model.size(); ++i)
                    ok = ok && std::memcmp(mem(nowBegin + static_cast<uint32_t>(i) * c.record), model[i].data(), c.record) == 0;
                GA2T_CHECK(ok);
                if (guest)
                {
                    for (unsigned r = 16; r <= 21; ++r)
                        GA2T_CHECK(get(ctx, r) == 0x1111000000000000ull * (r - 15) + 0x0123456789abcdefull * r);
                    GA2T_CHECK(get(ctx, 29u) == stack && get(ctx, 31u) == returnAddress);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(returnAddress) && ctx.branch_pc == c.entry + c.jr &&
                               !ctx.in_delay_slot);
                    if (c.raSlot)
                        GA2T_CHECK(::ga2::load<uint64_t>(stack - c.raSlot) == returnAddress);
                }
            }
        }
    }

    int runWT36VectorInsertTests()
    {
        std::fprintf(stderr, "[t36] runWT36VectorInsertTests %s\n", GA2_DISC_NAME);
        const int before = counters().failures;
        std::vector<Case> cases;
        cases.push_back({&Game_PadVibrateDefineVectorInsert_C06426, kAddr_Game_PadVibrateDefineVectorInsert_C06426, 0x284u, 0x14u, 0x10u});
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        cases.push_back({&Game_CommonWeaponVectorInsert_C07278, kAddr_Game_CommonWeaponVectorInsert_C07278, 0x284u, 0x14u, 0x10u});
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        cases.push_back({&Game_CommonWeaponVectorInsert_C06440, kAddr_Game_CommonWeaponVectorInsert_C06440, 0x2acu, 0x18u, 0u});
#endif
        // per-disc listings: the jr offset of each variant
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t jr6324 = 0x574u, jr6325 = 0x63cu, rec6324 = 0x48u, rec6325 = 0x7cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t jr6324 = 0x5fcu, jr6325 = 0x4e0u, rec6324 = 0x94u, rec6325 = 0x80u;
#else
        constexpr uint32_t jr6324 = 0x5acu, jr6325 = 0x4e0u, rec6324 = 0x8cu, rec6325 = 0x80u;
#endif
        cases.push_back({&Game_EnemyWeaponInfoVectorInsert_C06324, kAddr_Game_EnemyWeaponInfoVectorInsert_C06324, jr6324, rec6324, 0u});
        cases.push_back({&Game_CommonWeaponInfoVectorInsert_C06325, kAddr_Game_CommonWeaponInfoVectorInsert_C06325, jr6325, rec6325, 0u});
        cases.push_back({&Game_CameraVibrateDefineVectorInsert_C06425, kAddr_Game_CameraVibrateDefineVectorInsert_C06425, 0x3ecu, 0x38u, 0u});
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
    GA2T_REGISTER(runWT36VectorInsertTests);
}
GA2_END_DISC_NS
