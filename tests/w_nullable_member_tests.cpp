#include "ga2gen.h"

#include "ga2/abi.h"
#include "test_support.h"

#include <array>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    int runNullableMemberC06092()
    {
        using namespace ::ga2test;
        installArena();
        auto &ctx = installContext();
        const int before = counters().failures;
        constexpr uint32_t object = 0x00100200u;
        constexpr uint32_t returnPc = 0x00200100u;
        const struct Case
        {
            uint32_t member;
            uint64_t guestMember;
            uint64_t guestResult;
        } cases[] = {
            {0u, 0u, 0u},
            {1u, 1u, 0xffffffffffffffe5ull},
            {0x0010031cu, 0x0010031cu, 0x00100300u},
            {0x80000000u, 0xffffffff80000000ull, 0x7fffffe4u},
            {0xffffffffu, 0xffffffffffffffffull, 0xffffffffffffffe3ull},
        };
        for (const auto &test : cases)
        {
            ::ga2::store<uint32_t>(object + 0x1cu, test.member);
            for (unsigned reg = 1; reg < 32; ++reg)
                ctx.r[reg] = _mm_set_epi64x(0x12340000u + reg, 0x43210000u + reg);
            ::ga2::abi::setScalarReg(ctx.r[4], object);
            ::ga2::abi::setScalarReg(ctx.r[31], returnPc);
            std::array<__m128i, 32> entryRegisters{};
            std::memcpy(entryRegisters.data(), ctx.r, sizeof(ctx.r));
            ctx.pc = kAddr_Common_OffsetNullableMember_C06092;
            ctx.branch_pc = 0x00123450u;
            ctx.in_delay_slot = false;

            const auto result = Common_OffsetNullableMember_C06092(::ga2::gptr<void>(object));
            GA2T_CHECK(result.addr == static_cast<uint32_t>(test.guestResult));
            ::ga2::abi::setScalarReg(entryRegisters[2], test.guestResult);
            ::ga2::abi::setScalarReg(entryRegisters[3], test.guestMember);
            GA2T_CHECK(std::memcmp(ctx.r, entryRegisters.data(), sizeof(ctx.r)) == 0);
            GA2T_CHECK(ctx.pc == returnPc && ctx.branch_pc == kAddr_Common_OffsetNullableMember_C06092 + 8u);
            GA2T_CHECK(!ctx.in_delay_slot && ::ga2::load<uint32_t>(object + 0x1cu) == test.member);
        }
        return counters().failures - before;
    }

    GA2T_REGISTER(runNullableMemberC06092);
}
GA2_END_DISC_NS
