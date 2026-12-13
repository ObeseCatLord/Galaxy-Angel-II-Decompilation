#include "ga2gen.h"

#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    int runGlobalWordLeaves()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        R5900Context &cpu = ::ga2test::installContext();
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t wordAddress = 0x002b6950u, wordLui = 0x002b0000u;
        constexpr uint32_t halfAddress = 0x002cfb44u, storeLui = 0x002d0000u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t wordAddress = 0x002d2e50u, wordLui = 0x002d0000u;
        constexpr uint32_t halfAddress = 0x002ec144u, storeLui = 0x002f0000u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t wordAddress = 0x002b8450u, wordLui = 0x002c0000u;
        constexpr uint32_t halfAddress = 0x002d1644u, storeLui = 0x002d0000u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t wordAddress = 0x002e0ed0u, wordLui = 0x002e0000u;
        constexpr uint32_t halfAddress = 0x002fa244u, storeLui = 0x00300000u;
#else
        constexpr uint32_t wordAddress = 0x002d3ed0u, wordLui = 0x002d0000u;
        constexpr uint32_t halfAddress = 0x002ed204u, storeLui = 0x002f0000u;
#endif
        constexpr int64_t upper = 0x123456789abcde01ll;
        cpu.r[3] = _mm_set_epi64x(upper, -3);
        ::ga2::store<uint32_t>(wordAddress, 0x813579abu);
        GA2T_CHECK(Common_LoadGlobalWord_C00825() == static_cast<int32_t>(0x813579abu));
        GA2T_CHECK(_mm_cvtsi128_si64(cpu.r[3]) == wordLui);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(cpu.r[3], 8)) == upper);
        ::ga2::store<uint32_t>(halfAddress, 0xabcdef01u);
        GA2T_CHECK(Common_StoreGlobalHalfword_C05038(0xf1234567u) == static_cast<int32_t>(storeLui));
        GA2T_CHECK(::ga2::load<uint32_t>(halfAddress) == 0xabcd4567u);
        GA2T_CHECK(_mm_cvtsi128_si64(cpu.r[3]) == wordLui);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runGlobalWordLeaves);
}
GA2_END_DISC_NS
