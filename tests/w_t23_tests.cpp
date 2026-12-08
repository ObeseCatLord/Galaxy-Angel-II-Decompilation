// Synthetic tests for the event-like word clear handlers in wave t23.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t23.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    namespace
    {
        using Handler = int32_t (*)(int64_t, int64_t);
        struct Case
        {
            Handler handler;
            uint32_t address;
        };

        uint32_t readWord(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }

        void writeWord(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

        const Case cases[] = {
#define GA2_T23_CASE(cluster) {Game_ClearEventWord_##cluster, kData_Word_##cluster}
            GA2_T23_CASE(C01563), GA2_T23_CASE(C01629), GA2_T23_CASE(C01760),
            GA2_T23_CASE(C01775), GA2_T23_CASE(C01790), GA2_T23_CASE(C01829),
            GA2_T23_CASE(C01841), GA2_T23_CASE(C01854), GA2_T23_CASE(C01862),
            GA2_T23_CASE(C01868), GA2_T23_CASE(C01884), GA2_T23_CASE(C01963),
            GA2_T23_CASE(C01979), GA2_T23_CASE(C02005), GA2_T23_CASE(C02049),
            GA2_T23_CASE(C02057), GA2_T23_CASE(C02072), GA2_T23_CASE(C02087),
            GA2_T23_CASE(C02101), GA2_T23_CASE(C02115), GA2_T23_CASE(C02130),
            GA2_T23_CASE(C02201), GA2_T23_CASE(C02215), GA2_T23_CASE(C02233),
            GA2_T23_CASE(C02249),
#undef GA2_T23_CASE
        };

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr int32_t kExpectedLuiV0 = 0x007f0000;
#else
        constexpr int32_t kExpectedLuiV0 = 0x00510000;
#endif
    }

    int runW23EventWordClears()
    {
        installArena();
        const int before = counters().failures;
        for (const Case &test : cases)
        {
            writeWord(test.address, 0xa5c39e71u);
            GA2T_CHECK(test.handler(1, 0) == 1);
            GA2T_CHECK(readWord(test.address) == 0xa5c39e71u);
            GA2T_CHECK(test.handler(0x100000001ll, 0xffff) == kExpectedLuiV0);
            GA2T_CHECK(readWord(test.address) == 0xa5c39e71u);
            GA2T_CHECK(test.handler(1, 0x10000ffffll) == 1);
            GA2T_CHECK(readWord(test.address) == 0xa5c39e71u);
            GA2T_CHECK(test.handler(1, 0xffff) == kExpectedLuiV0);
            GA2T_CHECK(readWord(test.address) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW23EventWordClears);
} // namespace tests
GA2_END_DISC_NS
