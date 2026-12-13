#include "ga2gen.h"

#include "test_support.h"

#include <array>
#include <cstdint>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kObject = 0x10000u;
        constexpr uint32_t kReturnPc = 0x00100200u;
        constexpr int64_t kV0Upper = 0x76543210fedcba98ll;

        void seedRegisters(R5900Context &ctx)
        {
            for (unsigned i = 0; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(static_cast<int64_t>(0xa500000000000000ull | (uint64_t(i) << 32) | i),
                                          static_cast<int64_t>(0x5a00000000000000ull | (uint64_t(i) << 32) | (i + 1)));
            ctx.r[2] = _mm_set_epi64x(kV0Upper, 0x123456789abcdef0ll);
            ctx.r[4] = _mm_cvtsi64_si128(kObject);
            ctx.r[31] = _mm_cvtsi64_si128(kReturnPc);
            ctx.pc = 0x00100000u;
        }

        template <auto Fn>
        void checkOne(PS2Runtime &runtime, R5900Context &ctx, uint32_t offset, uint32_t word, uint32_t expected)
        {
            ::ga2test::installArena();
            ctx = R5900Context{};
            seedRegisters(ctx);
            ga2test::mem(kObject + offset)[0] = static_cast<uint8_t>(word);
            ga2test::mem(kObject + offset)[1] = static_cast<uint8_t>(word >> 8);
            ga2test::mem(kObject + offset)[2] = static_cast<uint8_t>(word >> 16);
            ga2test::mem(kObject + offset)[3] = static_cast<uint8_t>(word >> 24);

            std::array<__m128i, 32> before{};
            for (unsigned i = 0; i < before.size(); ++i)
                before[i] = ctx.r[i];
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);

            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == static_cast<int64_t>(expected));
            GA2T_CHECK(_mm_extract_epi64(ctx.r[2], 1) == kV0Upper);
            GA2T_CHECK(ctx.pc == kReturnPc);
            for (unsigned i = 1; i < 32; ++i)
            {
                if (i != 2)
                {
                    GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[i]) == _mm_cvtsi128_si64(before[i]));
                    GA2T_CHECK(_mm_extract_epi64(ctx.r[i], 1) == _mm_extract_epi64(before[i], 1));
                }
            }
        }

        template <auto Fn>
        void checkBit(PS2Runtime &runtime, R5900Context &ctx, uint32_t offset, uint32_t mask)
        {
            checkOne<Fn>(runtime, ctx, offset, 0u, 0u);
            checkOne<Fn>(runtime, ctx, offset, mask, 1u);
            checkOne<Fn>(runtime, ctx, offset, 0x80000000u | mask, 1u);
        }

        template <auto Fn>
        void checkShifted(PS2Runtime &runtime, R5900Context &ctx, uint32_t offset, uint32_t word, uint32_t shift)
        {
            ::ga2test::installArena();
            ctx = R5900Context{};
            seedRegisters(ctx);
            ga2test::mem(kObject + offset)[0] = static_cast<uint8_t>(word);
            ga2test::mem(kObject + offset)[1] = static_cast<uint8_t>(word >> 8);
            ga2test::mem(kObject + offset)[2] = static_cast<uint8_t>(word >> 16);
            ga2test::mem(kObject + offset)[3] = static_cast<uint8_t>(word >> 24);
            ctx.r[5] = _mm_cvtsi32_si128(static_cast<int32_t>(shift));
            const uint32_t expected = (static_cast<uint32_t>(static_cast<int32_t>(word) >> (shift & 31u))) & 1u;
            std::array<__m128i, 32> before{};
            for (unsigned i = 0; i < before.size(); ++i)
                before[i] = ctx.r[i];
            ::ga2::abi::callin<Fn, 1u>(::ga2::g_arena, &ctx, &runtime);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == static_cast<int64_t>(expected));
            GA2T_CHECK(_mm_extract_epi64(ctx.r[2], 1) == kV0Upper);
            GA2T_CHECK(ctx.pc == kReturnPc);
            for (unsigned i = 1; i < 32; ++i)
            {
                if (i != 2)
                {
                    GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[i]) == _mm_cvtsi128_si64(before[i]));
                    GA2T_CHECK(_mm_extract_epi64(ctx.r[i], 1) == _mm_extract_epi64(before[i], 1));
                }
            }
        }
    }

    int runWScalarV0Bits()
    {
        const int before = ::ga2test::counters().failures;
        PS2Runtime runtime;
        R5900Context ctx{};

        checkBit<&Game_GetBit0OfWord48_C03658>(runtime, ctx, 0x48, 1u);
        checkBit<&Game_GetBit0OfWord4>(runtime, ctx, 4, 1u);
        checkBit<&Game_GetBit2OfWord4>(runtime, ctx, 4, 4u);
        checkBit<&Game_GetBit2OfWord6C>(runtime, ctx, 0x6c, 4u);
        checkBit<&Game_GetBit3OfWord48>(runtime, ctx, 0x48, 8u);
        checkBit<&Game_GetBit1OfWord4>(runtime, ctx, 4, 2u);
#if GA2_DISC_IS(ZETTAI)
        checkBit<&Common_GetBit3OfWord7878>(runtime, ctx, 0x7878, 8u);
        checkBit<&Common_GetBit2OfWord7878>(runtime, ctx, 0x7878, 4u);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kModelWordOffset = 0xc60u;
#else
        constexpr uint32_t kModelWordOffset = 0xb60u;
#endif
        checkBit<&Game_GetBit0OfWordB60C60>(runtime, ctx, kModelWordOffset, 1u);
        checkBit<&Game_GetBit1OfWordB60C60>(runtime, ctx, kModelWordOffset, 2u);
        checkBit<&Game_GetBit2OfWordB60C60>(runtime, ctx, kModelWordOffset, 4u);
        checkBit<&Game_GetBit3OfWordB60C60>(runtime, ctx, kModelWordOffset, 8u);
        checkBit<&Game_GetBit4OfWordB60C60>(runtime, ctx, kModelWordOffset, 16u);
        checkBit<&Game_GetBit5OfWordB60C60>(runtime, ctx, kModelWordOffset, 32u);
#endif

        for (uint32_t shift : {0u, 1u, 31u, 32u, 33u, 0xffffffffu})
            checkShifted<&Game_GetBitOfWord7C>(runtime, ctx, 0x7c, 0x800000a5u, shift);
        checkShifted<&Game_GetBitOfWord7C>(runtime, ctx, 0x7c, 0x7fffffffu, 31u);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWScalarV0Bits);
}
GA2_END_DISC_NS
