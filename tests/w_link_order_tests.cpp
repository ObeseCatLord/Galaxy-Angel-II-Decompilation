#include "ga2gen.h"
#include "runtime/ee_scheduler.h"

#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kList = 0x00710000u;
        constexpr uint32_t kPointers = 0x00710100u;
        constexpr uint32_t kEntry = 0x00710200u;
        constexpr uint32_t kInput = 0x00710300u;
        constexpr uint32_t kKey = 0x00710400u;
        constexpr uint32_t kEntryKey = 0x00710500u;
        constexpr uint32_t kSp = 0x01fe0000u;
        constexpr uint32_t kReturn = 0x00100100u;

        struct Case
        {
            int32_t kind;
            uint32_t inputBits;
            uint32_t bound0cBits;
            uint32_t bound10Bits;
            uint32_t expectedBits;
            bool matches;
        };

        constexpr Case kCases[]{
            {0, 0xfffffff9u, 0, 0, 0xfffffff9u, true},
            {1, 12, 2, 10, 2, true},
            {1, 1, 2, 10, 10, true},
            {1, 5, 2, 10, 5, true},
            {2, 0x3f800000u, 0x40000000u, 0x41200000u, 0x40000000u, true},
            {2, 0x40a00000u, 0x40000000u, 0x41200000u, 0x40a00000u, true},
            {2, 0x41400000u, 0x40000000u, 0x41200000u, 0x41200000u, true},
            {3, 77, 0, 0, 0xdecafbad, true}, // unknown kind reports a match but stock leaves the value unchanged
            {0, 9, 0, 0, 0xdecafbad, false},
        };
    }

    int runLinkOrder()
    {
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        for (const Case &test : kCases)
        {
            ::ga2::store<uint32_t>(kList + 4u, kPointers);
            ::ga2::store<uint32_t>(kList + 8u, kPointers + 4u);
            ::ga2::store<uint32_t>(kPointers, kEntry);
            ::ga2::store<int32_t>(kEntry, test.kind);
            ::ga2::store<uint32_t>(kEntry + 8u, 0xdecafbad);
            ::ga2::store<uint32_t>(kEntry + 0xcu, test.bound0cBits);
            ::ga2::store<uint32_t>(kEntry + 0x10u, test.bound10Bits);
            ::ga2::store<uint32_t>(kInput, test.inputBits);
            ::ga2::store<uint32_t>(kEntry + 4u, kEntryKey);
            ::ga2::store<uint8_t>(kEntryKey + 0u, 'k');
            ::ga2::store<uint8_t>(kEntryKey + 1u, 'e');
            ::ga2::store<uint8_t>(kEntryKey + 2u, 'y');
            ::ga2::store<uint8_t>(kEntryKey + 3u, '\0');
            ::ga2::store<uint8_t>(kKey + 0u, test.matches ? 'k' : 'x');
            ::ga2::store<uint8_t>(kKey + 1u, 'e');
            ::ga2::store<uint8_t>(kKey + 2u, 'y');
            ::ga2::store<uint8_t>(kKey + 3u, '\0');
            R5900Context ctx{};
            ::ga2::abi::setScalarReg(ctx.r[4], kList);
            ::ga2::abi::setScalarReg(ctx.r[5], kKey);
            ::ga2::abi::setScalarReg(ctx.r[6], kInput);
            ::ga2::abi::setScalarReg(ctx.r[29], kSp);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
            ctx.pc = kAddr_Common_C00371;
            ::ga2::abi::callin<&Common_C00371, 0u>(::ga2::g_arena, &ctx, &runtime);
            GA2T_CHECK(::ga2::load<uint32_t>(kEntry + 8u) == test.expectedBits);
            GA2T_CHECK(_mm_cvtsi128_si64(ctx.r[2]) == (test.matches ? 1 : 0));
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[29])) == kSp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runLinkOrder);
}
GA2_END_DISC_NS
