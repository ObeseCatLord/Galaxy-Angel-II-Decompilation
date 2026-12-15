#include "ga2gen.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    int runWCallG3()
    {
        installArena();
        auto &ctx = installContext();
        const int before = counters().failures;
        // Non-null/freeing trees use the allocator-backed stock fixtures in ../seeds.inc;
        // this unit test stays on null roots because C00024's timer read and dispatch spins require a live runtime.
        const uint32_t entries[]{kAddr_C06121, kAddr_C06361, kAddr_C06417,
                                 kAddr_C06487, kAddr_C06530, kAddr_C06598};
        using Fn = void (*)(gptr<void>, gptr<void>);
        Fn functions[]{C06121, C06361, C06417, C06487, C06530, C06598};
        for (unsigned i = 0; i < 6u; ++i)
        {
            ctx = R5900Context{};
            ctx.pc = entries[i];
            ctx.branch_pc = 0x12345678u;
            ctx.r[29] = _mm_set_epi64x(0x1234000056780000ull + i, 0x00101000u);
            ctx.r[31] = _mm_set_epi64x(0x8877665544332211ull + i, 0x123456789abcde00ull + i * 8u);
            ctx.r[4] = _mm_set_epi64x(0x1020304050607080ull + i, 0x00102000u + i * 0x10u);
            ctx.r[5] = _mm_set_epi64x(0xabcdef0123456789ull + i, 0u);
            for (unsigned r : {16u, 17u, 18u, 19u})
                ctx.r[r] = _mm_set_epi64x(0x9988776655443300ull + i * 0x10u + r,
                                          0x8877665544332200ull + i * 0x10u + r);
            __m128i oldSaved[4]{};
            for (unsigned j = 0; j < 4u; ++j)
                oldSaved[j] = ctx.r[16u + j];
            const __m128i oldRa = ctx.r[31], oldSp = ctx.r[29], oldA0 = ctx.r[4], oldA1 = ctx.r[5], oldV0 = ctx.r[2];
            functions[i](gptr<void>(0x00102000u + i * 0x10u), gptr<void>(0u));
            GA2T_CHECK(std::memcmp(&ctx.r[31], &oldRa, sizeof(oldRa)) == 0);
            GA2T_CHECK(std::memcmp(&ctx.r[29], &oldSp, sizeof(oldSp)) == 0);
            GA2T_CHECK(std::memcmp(&ctx.r[4], &oldA0, sizeof(oldA0)) == 0);
            GA2T_CHECK(std::memcmp(&ctx.r[5], &oldA1, sizeof(oldA1)) == 0);
            GA2T_CHECK(std::memcmp(&ctx.r[2], &oldV0, sizeof(oldV0)) == 0);
            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(_mm_cvtsi128_si64(oldRa)));
            GA2T_CHECK(ctx.branch_pc == entries[i] + 0x70u && !ctx.in_delay_slot);
            for (unsigned j = 0; j < 4u; ++j)
            {
                GA2T_CHECK(::ga2::load<uint64_t>(0x00100fd0u + 8u * j) ==
                           static_cast<uint64_t>(_mm_cvtsi128_si64(oldSaved[j])));
                GA2T_CHECK(std::memcmp(&ctx.r[16u + j], &oldSaved[j], sizeof(__m128i)) == 0);
            }
            GA2T_CHECK(::ga2::load<uint64_t>(0x00100ff0u) ==
                       static_cast<uint64_t>(_mm_cvtsi128_si64(oldRa)));
        }
        ctx.pc = 0;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWCallG3);
}
GA2_END_DISC_NS
