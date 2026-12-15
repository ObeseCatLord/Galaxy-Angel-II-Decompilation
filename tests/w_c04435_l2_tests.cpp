#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kWord =
#if GA2_DISC_IS(ZETTAI)
            0x007f65d4u;
#elif GA2_DISC_IS(MUGEN_1)
            0x00514114u;
#elif GA2_DISC_IS(MUGEN_2)
            0x007f8254u;
#elif GA2_DISC_IS(EIGOU_1)
            0x00522994u;
#else
            0x00515594u;
#endif
        constexpr uint64_t kUpper = 0x1122334455667788ull;
        constexpr uint32_t kReturn = 0x00401234u;

        uint64_t low(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }
        uint64_t upper(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[index], ctx.r[index])));
        }
        void putWord(uint32_t value)
        {
            std::memcpy(mem(kWord), &value, sizeof(value));
        }

        void testTypedResults()
        {
            installArena();
            installContext();
            const uint32_t before = 0x5a17c0deu, after = 0x8b62f143u;
            std::memcpy(mem(kWord - 4u), &before, sizeof(before));
            std::memcpy(mem(kWord + 4u), &after, sizeof(after));
            for (uint32_t value : {2u, 0u, 1u, 3u, 0x80000002u, 0xffffffffu})
            {
                putWord(value);
                GA2T_CHECK(C04435() == (value == 2u ? 1 : 0));
                uint32_t gotBefore, gotAfter;
                std::memcpy(&gotBefore, mem(kWord - 4u), sizeof(gotBefore));
                std::memcpy(&gotAfter, mem(kWord + 4u), sizeof(gotAfter));
                GA2T_CHECK(gotBefore == before && gotAfter == after);
            }
        }

        void testGuestState()
        {
            installArena();
            auto &ctx = installContext();
            constexpr uint32_t inputs[] = {2u, 0u, 3u, 0x80000002u};
            for (uint32_t value : inputs)
            {
                putWord(value);
                ctx = R5900Context{};
                ctx.pc = kAddr_C04435;
                ctx.branch_pc = 0x00123450u;
                ctx.in_delay_slot = true;
                ::ga2::abi::setScalarReg(ctx.r[31], static_cast<int32_t>(kReturn));
                ctx.r[2] = _mm_set_epi64x(static_cast<int64_t>(kUpper), 0x5566778899aabbccull);
                ctx.r[3] = _mm_set_epi64x(static_cast<int64_t>(kUpper), 0x8877665544332211ull);
                const uint32_t result = value == 2u ? 1u : 0u;
                GA2T_CHECK(C04435() == static_cast<int32_t>(result));
                GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_C04435 + 0x0cu && !ctx.in_delay_slot);
                GA2T_CHECK(low(ctx, 2u) == result && upper(ctx, 2u) == kUpper);
                GA2T_CHECK(low(ctx, 3u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>((kWord + 0x8000u) & 0xffff0000u))));
                GA2T_CHECK(upper(ctx, 3u) == kUpper && low(ctx, 31u) == kReturn);
            }
        }
    }

    int testC04435L2()
    {
        const int before = counters().failures;
        testTypedResults();
        testGuestState();
        return counters().failures - before;
    }

    GA2T_REGISTER(testC04435L2);
}
GA2_END_DISC_NS
