// Synthetic selector and frame tests for recovered F1 translations.
#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t3.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kSelf = 0x00a00000u;
        constexpr uint32_t kOwner = 0x00a02000u;
        constexpr uint32_t kCandidate = 0x00a04000u;
        constexpr uint32_t kGame = 0x00a06000u;
        constexpr uint32_t kRecord = 0x00a08000u;

        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

        uint64_t low64(__m128i value)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(value));
        }

        void setReg(R5900Context &ctx, unsigned reg, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[reg], value);
        }

        void setupCandidate(bool nested, bool allowed, uint32_t check, int32_t count)
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t nestedLink = 0x2fcu, recordCheck = 0x364u, table = 0x174u;
#elif GA2_FAMILY_IS(C)
            constexpr uint32_t nestedLink = 0x360u, recordCheck = 0x3ecu, table = 0x178u;
#else
            constexpr uint32_t nestedLink = 0x340u, recordCheck = 0x3bcu, table = 0x178u;
#endif
            installArena();
            ::ga2::g_env.runtime = nullptr;
            put32(kData_GamePtr_2cca6c, kGame);
            put32(kSelf + 0x48u, nested ? 0u : 4u);
            put32(kSelf + 0x54u, kOwner);
            put32(kSelf + 0x64u, nested ? 0u : kCandidate);
            put32(kOwner + nestedLink, nested ? kCandidate : 0u);
            put32(kCandidate + recordCheck, check);
            put32(kCandidate + (GA2_FAMILY_IS(A) ? 0x1d0u : GA2_FAMILY_IS(C) ? 0x208u : 0x204u),
                  static_cast<uint32_t>(count));
            put32(kCandidate + 0x168u, 20u);
            put32(kGame + table + 20u * 4u, kRecord);
            put32(kRecord + recordCheck, 1u);
#if GA2_FAMILY_IS(A)
            put32(kOwner + 0x168u, 0u);
            put32(kRecord + 0x168u, allowed ? 20u : 3u);
            put32(kGame + 0x54cu, 0u);
#elif GA2_FAMILY_IS(C)
            put32(kOwner + 0x174u, 2u);
            put32(kRecord + 0x174u, 5u);
            put32(kGame + 0x76cu + (2u * 3u + 5u) * 4u, allowed ? 1u : 0u);
#else
            put32(kOwner + 0x174u, 2u);
            put32(kRecord + 0x174u, 5u);
            put32(kGame + 0x6a8u + (2u * 3u + 5u) * 4u, allowed ? 1u : 0u);
#endif
        }

        void testC02026TypedBranches()
        {
            setupCandidate(false, true, 1u, 1);
            GA2T_CHECK(C02026(gptr<void>(kSelf)).addr == kCandidate);

            setupCandidate(true, true, 1u, 1);
            GA2T_CHECK(C02026(gptr<void>(kSelf)).addr == kCandidate);

            setupCandidate(false, false, 1u, 1);
            GA2T_CHECK(C02026(gptr<void>(kSelf)).addr == 0u);

            setupCandidate(false, true, 0u, 1);
            GA2T_CHECK(C02026(gptr<void>(kSelf)).addr == 0u);

            setupCandidate(false, true, 1u, 0);
            GA2T_CHECK(C02026(gptr<void>(kSelf)).addr == 0u);
        }

        void testC02026GuestFrame()
        {
            setupCandidate(false, true, 1u, 1);
            auto &ctx = installContext();
            ctx.pc = kAddr_C02026;
            setReg(ctx, 4u, kSelf);
            setReg(ctx, 16u, 0x123456789abcdef0ull);
            setReg(ctx, 17u, 0x1122334455667788ull);
            setReg(ctx, 18u, 0x2233445566778899ull);
            setReg(ctx, 19u, 0x33445566778899aaull);
            setReg(ctx, 29u, 0x01fc0000u);
            setReg(ctx, 31u, 0x00123450u);
            GA2T_CHECK(C02026(gptr<void>(kSelf)).addr == kCandidate);
            GA2T_CHECK(low64(ctx.r[2]) == kCandidate);
            GA2T_CHECK(low64(ctx.r[16]) == 0x123456789abcdef0ull);
            GA2T_CHECK(low64(ctx.r[29]) == 0x01fc0000u);
            GA2T_CHECK(low64(ctx.r[31]) == 0x00123450u);
            GA2T_CHECK(ctx.branch_pc == kAddr_C02026 + 0x6cu);
            GA2T_CHECK(ctx.pc == 0x00123450u && !ctx.in_delay_slot);
#if GA2_FAMILY_IS(A)
            const uint32_t rangeFrame = 0x01fc0000u - 0x10u - 0x30u;
            GA2T_CHECK(::ga2::load<uint64_t>(rangeFrame) == kCandidate);
            GA2T_CHECK(::ga2::load<uint64_t>(rangeFrame + 8u) == 0x1122334455667788ull);
            GA2T_CHECK(::ga2::load<uint64_t>(rangeFrame + 16u) == 0x2233445566778899ull);
            GA2T_CHECK(::ga2::load<uint64_t>(rangeFrame + 24u) == 0x33445566778899aaull);
            GA2T_CHECK(::ga2::load<uint64_t>(rangeFrame + 32u) == kAddr_C02026 + 0x58u);
#endif

            setupCandidate(false, true, 0u, 1);
            ctx.pc = kAddr_C02026;
            setReg(ctx, 4u, kSelf);
            setReg(ctx, 16u, 0x8877665544332211ull);
            setReg(ctx, 29u, 0x01fc0000u);
            setReg(ctx, 31u, 0x00123450u);
            GA2T_CHECK(C02026(gptr<void>(kSelf)).addr == 0u);
            GA2T_CHECK(low64(ctx.r[2]) == 0u);
            GA2T_CHECK(low64(ctx.r[16]) == 0x8877665544332211ull);
            GA2T_CHECK(low64(ctx.r[29]) == 0x01fc0000u);
            GA2T_CHECK(ctx.branch_pc == kAddr_C02026 + 0x6cu);
            GA2T_CHECK(ctx.pc == 0x00123450u);
        }
    }

    int runWF1Tests()
    {
        const int before = counters().failures;
        testC02026TypedBranches();
        testC02026GuestFrame();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWF1Tests);
}
GA2_END_DISC_NS
