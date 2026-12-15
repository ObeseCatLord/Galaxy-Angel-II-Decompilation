#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace tests
{
    int runC01376ConditionalWord()
    {
        using ::ga2::at;
        using namespace ::ga2test;
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t guardOffset = 0xe2cu;
        constexpr uint32_t destOffset = 0xe6cu;
        constexpr uint32_t otherOffset = 0x1f8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t guardOffset = 0x1098u;
        constexpr uint32_t destOffset = 0x10dcu;
        constexpr uint32_t otherOffset = 0x258u;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t guardOffset = 0xe30u;
        constexpr uint32_t destOffset = 0xe70u;
        constexpr uint32_t otherOffset = 0x1f8u;
#else
        constexpr uint32_t guardOffset = 0xcf0u;
        constexpr uint32_t destOffset = 0xd30u;
        constexpr uint32_t otherOffset = 0x1f4u;
#endif
        constexpr uint32_t self = 0x10000u;
        constexpr uint32_t other = 0x14000u;
        constexpr uint32_t stack = 0x1f000u;
        constexpr uint64_t savedS0 = 0x7123456789abcdefull;
        constexpr uint64_t savedRa = 0x2345678900100200ull;
        struct Case
        {
            uint32_t guard;
            int64_t mode;
            uint32_t dest;
            uint64_t v0;
        };
        constexpr std::array cases{
            Case{0, 0, 0x81234567u, 0xffffffff81234567ull},
            Case{0, 1, 0xfedcba98u, 0xfffffffffedcba98ull},
            Case{0x80000000u, 0, 0x12345678u, 0xffffffff80000000ull},
            Case{1, 1, 0x12345678u, 1},
            Case{0, -1, 0x12345678u, 1},
            Case{0, 2, 0x12345678u, 0},
            Case{0, 0x100000001ll, 0x12345678u, 0},
            Case{0, -0x100000000ll, 0x12345678u, 1},
        };
        const int before = counters().failures;
        for (const auto &test : cases)
        {
            installArena();
            at<uint32_t>(self + guardOffset) = test.guard;
            at<uint32_t>(self + destOffset - 8u) = 0xfedcba98u;
            at<uint32_t>(self + destOffset) = 0x12345678u;
            at<uint32_t>(other + otherOffset) = 0x81234567u;
            auto &ctx = installContext();
            ctx.pc = kAddr_Game_UpdateConditionalWord_C01376;
            ::ga2::abi::setScalarReg(ctx.r[4], self);
            ::ga2::abi::setScalarReg(ctx.r[5], other);
            ::ga2::abi::setScalarReg(ctx.r[6], static_cast<uint64_t>(test.mode));
            ::ga2::abi::setScalarReg(ctx.r[16], savedS0);
            ::ga2::abi::setScalarReg(ctx.r[29], stack);
            ::ga2::abi::setScalarReg(ctx.r[31], savedRa);
            PS2Runtime runtime;
            const uint64_t cycles = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&Game_UpdateConditionalWord_C01376, 0u>(::ga2::g_arena, &ctx, &runtime);
            const auto low = [&](unsigned index)
            {
                return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
            };
            GA2T_CHECK(at<uint32_t>(self + destOffset) == test.dest);
            GA2T_CHECK(at<uint64_t>(stack - 16u) == savedS0);
            GA2T_CHECK(at<uint64_t>(stack - 8u) == savedRa);
            GA2T_CHECK(low(2) == test.v0 && low(4) == other);
            GA2T_CHECK(low(16) == savedS0 && low(29) == stack && low(31) == savedRa);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles ==
                       (test.guard == 0u && test.mode == 0 ? 8u : 0u));
            GA2T_CHECK(ctx.pc == static_cast<uint32_t>(savedRa));
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_UpdateConditionalWord_C01376 + 0x58u && !ctx.in_delay_slot);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runC01376ConditionalWord);
}
GA2_END_DISC_NS
