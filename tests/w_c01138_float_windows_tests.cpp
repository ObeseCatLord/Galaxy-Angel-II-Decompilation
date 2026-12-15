// C01138: art-free tests of both float windows and the guest return/FPU state.
#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00c00000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kUpper = 0x74u;
        constexpr uint32_t kWidth = 0x70u;
        constexpr uint32_t kPosition = 0x60u;
        constexpr uint32_t kFirstWindow = 0x78u;
        constexpr uint32_t kSecondWindow = 0x6cu;
        constexpr uint32_t kOutputA = 0x64u;
        constexpr uint32_t kOutputB = 0x68u;
#else
        constexpr uint32_t kUpper = 0x84u;
        constexpr uint32_t kWidth = 0x80u;
        constexpr uint32_t kPosition = 0x70u;
        constexpr uint32_t kFirstWindow = 0x88u;
        constexpr uint32_t kSecondWindow = 0x7cu;
        constexpr uint32_t kOutputA = 0x74u;
        constexpr uint32_t kOutputB = 0x78u;
#endif
        constexpr uint32_t kCC = 0x00800000u;
        constexpr uint32_t kReturn = 0x00123456u;

        uint32_t R32(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, mem(a), sizeof(v));
            return v;
        }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, sizeof(v)); }
        uint32_t FBits(float f)
        {
            uint32_t v;
            std::memcpy(&v, &f, sizeof(v));
            return v;
        }
        void setup(float upper, float width, float position, float first, float half)
        {
            std::memset(mem(kObj), 0x5a, 0x100u);
            W32(kObj + kUpper, FBits(upper));
            W32(kObj + kWidth, FBits(width));
            W32(kObj + kPosition, FBits(position));
            W32(kObj + kFirstWindow, FBits(first));
            W32(kObj + kSecondWindow, FBits(half));
            W32(kObj + kOutputA, 0xdeadbeefu);
            W32(kObj + kOutputB, 0xcafebabeu);
        }

        void testFloatWindows()
        {
            // First range: (position - (upper - width)) / width.
            setup(11.0f, 3.0f, 9.0f, 20.0f, 4.0f);
            C01138(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kOutputA) == 0x3eaaaaabu && R32(kObj + kOutputB) == 0u);

            // Second range: ((first + width) - position) / width and 1 - position / half.
            setup(11.0f, 3.0f, 1.0f, 0.0f, 3.0f);
            C01138(gptr<void>(kObj));
            // The direct 2/3 DIV.S rounds up, while 1 - the rounded 1/3 rounds down by one ULP.
            GA2T_CHECK(R32(kObj + kOutputA) == 0x3f2aaaabu && R32(kObj + kOutputB) == 0x3f2aaaaau);

            // Equality at the lower and upper edge of the first range follows the stock comparisons.
            setup(11.0f, 3.0f, 8.0f, 20.0f, 4.0f);
            C01138(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kOutputA) == 0u);
            setup(11.0f, 3.0f, 11.0f, 20.0f, 4.0f);
            C01138(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kOutputA) == 0x3f800000u);

            // Both second-window endpoints return zero (the tested interval is strict).
            setup(11.0f, 3.0f, -3.0f, 20.0f, 3.0f);
            C01138(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kOutputB) == 0u);
            setup(11.0f, 3.0f, 3.0f, 20.0f, 3.0f);
            C01138(gptr<void>(kObj));
            GA2T_CHECK(R32(kObj + kOutputB) == 0u);

            // Exact bit patterns distinguish direct 2/3 from subtraction after rounded 1/3.
        }

        void testGuestReturnState()
        {
            R5900Context &ctx = installContext();
            const uint64_t lane = 0x123456789abcdef0ull;
            const auto run = [&](float position, float half, uint32_t jr,
                                 uint32_t wantOutB, uint32_t wantF1, uint32_t wantF0, bool cc,
                                 bool writesAt)
            {
                setup(4.0f, 8.0f, position, 30.0f, half);
                ctx = R5900Context{};
                for (unsigned r = 1; r < 32; ++r)
                    ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(lane), static_cast<int64_t>(0x1000u + r));
                ctx.r[1] = _mm_set_epi64x(static_cast<int64_t>(lane), 0x8877665544332211ull);
                ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(lane), kReturn);
                ctx.pc = kAddr_C01138;
                ctx.branch_pc = 0x87654321u;
                ctx.in_delay_slot = false;
                ctx.fcr31 = 0x00a00000u;
                C01138(gptr<void>(kObj));
                GA2T_CHECK(R32(kObj + kOutputB) == wantOutB);
                GA2T_CHECK(FBits(ctx.f[0]) == wantF0 && FBits(ctx.f[1]) == wantF1);
                GA2T_CHECK(FBits(ctx.f[2]) == FBits(half) && FBits(ctx.f[3]) == FBits(8.0f) &&
                           FBits(ctx.f[4]) == FBits(4.0f));
                GA2T_CHECK(ctx.fcr31 == ((0x00a00000u & ~kCC) | (cc ? kCC : 0u)));
                GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[1]) ==
                           (writesAt ? 0x3f800000ull : 0x8877665544332211ull));
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[1], ctx.r[1]))) == lane);
                GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_C01138 + jr && !ctx.in_delay_slot);
            };

            // Negative interior: DIV.S result is added to 1 and f1 is replaced by 1.
            run(-1.0f, 3.0f, 0x100u, 0x3f2aaaaau, 0x3f800000u, 0x3f2aaaaau, true, true);
            // Negative zero is not less than zero: positive-side DIV.S path, returning at +0x120.
            run(-0.0f, 4.0f, 0x120u, 0x3f800000u, 0x80000000u, 0x3f800000u, false, true);
            // Either endpoint takes the early return with the condition bit set.
            run(-4.0f, 4.0f, 0xccu, 0u, FBits(-4.0f), 0xc0800000u, true, false);
            run(4.0f, 4.0f, 0xccu, 0u, FBits(4.0f), 0xc0800000u, true, true);
        }
    }

    int testC01138FloatWindows()
    {
        installArena();
        const int before = counters().failures;
        testFloatWindows();
        testGuestReturnState();
        return counters().failures - before;
    }
    GA2T_REGISTER(testC01138FloatWindows);
}
GA2_END_DISC_NS
