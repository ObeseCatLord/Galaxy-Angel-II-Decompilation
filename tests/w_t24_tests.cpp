// Art-free tests of t24 event handlers on synthetic guest words.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t24.h"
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
        constexpr Handler kHandlers[] = {
            Game_ClearWordOnEvent1FFFF_C02252,
            Game_ClearWordOnEvent1FFFF_C02258,
            Game_ClearWordOnEvent1FFFF_C02265,
            Game_ClearWordOnEvent1FFFF_C02276,
            Game_ClearWordOnEvent1FFFF_C02286,
            Game_ClearWordOnEvent1FFFF_C02304,
            Game_ClearWordOnEvent1FFFF_C02340,
            Game_ClearWordOnEvent1FFFF_C02378,
            Game_ClearWordOnEvent1FFFF_C02395,
            Game_ClearWordOnEvent1FFFF_C02427,
            Game_ClearWordOnEvent1FFFF_C02433,
            Game_ClearWordOnEvent1FFFF_C02439,
            Game_ClearWordOnEvent1FFFF_C02446,
            Game_ClearWordOnEvent1FFFF_C02455,
            Game_ClearWordOnEvent1FFFF_C02460,
            Game_ClearWordOnEvent1FFFF_C02469,
            Game_ClearWordOnEvent1FFFF_C02475,
            Game_ClearWordOnEvent1FFFF_C02481,
            Game_ClearWordOnEvent1FFFF_C02487,
            Game_ClearWordOnEvent1FFFF_C02493,
            Game_ClearWordOnEvent1FFFF_C02499,
            Game_ClearWordOnEvent1FFFF_C02504,
            Game_ClearWordOnEvent1FFFF_C02510,
            Game_ClearWordOnEvent1FFFF_C02516,
            Game_ClearWordOnEvent1FFFF_C02531,
        };

#if GA2_DISC_IS(ZETTAI)
        constexpr int32_t kExpectedBase = 0x007f0000u;
        constexpr uint32_t kExpectedAddresses[] = {0x007eb558u, 0x007eb560u, 0x007eb568u, 0x007eb570u, 0x007eb578u, 0x007eb588u, 0x007eb598u, 0x007eb5b0u, 0x007eb5b8u, 0x007eb5e0u, 0x007eb5e8u, 0x007eb5f8u, 0x007eb600u, 0x007eb608u, 0x007eb610u, 0x007eb618u, 0x007eb620u, 0x007eb628u, 0x007eb630u, 0x007eb638u, 0x007eb640u, 0x007eb648u, 0x007eb650u, 0x007eb658u, 0x007eb660u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr int32_t kExpectedBase = 0x00510000u;
        constexpr uint32_t kExpectedAddresses[] = {0x005090b8u, 0x005090c0u, 0x005090c8u, 0x005090d0u, 0x005090d8u, 0x005090e8u, 0x005090f8u, 0x00509120u, 0x00509130u, 0x00509158u, 0x00509160u, 0x00509168u, 0x00509170u, 0x00509178u, 0x00509180u, 0x00509188u, 0x00509190u, 0x00509198u, 0x005091a0u, 0x005091a8u, 0x005091b0u, 0x005091b8u, 0x005091c0u, 0x005091c8u, 0x005091d0u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr int32_t kExpectedBase = 0x007f0000u;
        constexpr uint32_t kExpectedAddresses[] = {0x007ed1e8u, 0x007ed1f0u, 0x007ed1f8u, 0x007ed200u, 0x007ed208u, 0x007ed218u, 0x007ed228u, 0x007ed240u, 0x007ed248u, 0x007ed270u, 0x007ed278u, 0x007ed288u, 0x007ed290u, 0x007ed298u, 0x007ed2a0u, 0x007ed2a8u, 0x007ed2b0u, 0x007ed2b8u, 0x007ed2c0u, 0x007ed2c8u, 0x007ed2d0u, 0x007ed2d8u, 0x007ed2e0u, 0x007ed2e8u, 0x007ed2f0u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr int32_t kExpectedBase = 0x00510000u;
        constexpr uint32_t kExpectedAddresses[] = {0x00517938u, 0x00517940u, 0x00517948u, 0x00517950u, 0x00517958u, 0x00517968u, 0x00517978u, 0x005179a0u, 0x005179b0u, 0x005179d8u, 0x005179e0u, 0x005179e8u, 0x005179f0u, 0x005179f8u, 0x00517a00u, 0x00517a08u, 0x00517a10u, 0x00517a18u, 0x00517a20u, 0x00517a28u, 0x00517a30u, 0x00517a38u, 0x00517a40u, 0x00517a48u, 0x00517a58u};
#elif GA2_DISC_IS(EIGOU_2)
        constexpr int32_t kExpectedBase = 0x00510000u;
        constexpr uint32_t kExpectedAddresses[] = {0x0050a538u, 0x0050a540u, 0x0050a548u, 0x0050a550u, 0x0050a558u, 0x0050a568u, 0x0050a578u, 0x0050a5a0u, 0x0050a5b0u, 0x0050a5d8u, 0x0050a5e0u, 0x0050a5e8u, 0x0050a5f0u, 0x0050a5f8u, 0x0050a600u, 0x0050a608u, 0x0050a610u, 0x0050a618u, 0x0050a620u, 0x0050a628u, 0x0050a630u, 0x0050a638u, 0x0050a640u, 0x0050a648u, 0x0050a650u};
#endif

        const uint32_t kAddresses[] = {
            kData_Word_C02252,
            kData_Word_C02258,
            kData_Word_C02265,
            kData_Word_C02276,
            kData_Word_C02286,
            kData_Word_C02304,
            kData_Word_C02340,
            kData_Word_C02378,
            kData_Word_C02395,
            kData_Word_C02427,
            kData_Word_C02433,
            kData_Word_C02439,
            kData_Word_C02446,
            kData_Word_C02455,
            kData_Word_C02460,
            kData_Word_C02469,
            kData_Word_C02475,
            kData_Word_C02481,
            kData_Word_C02487,
            kData_Word_C02493,
            kData_Word_C02499,
            kData_Word_C02504,
            kData_Word_C02510,
            kData_Word_C02516,
            kData_Word_C02531,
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

        void checkHandler(Handler handler, uint32_t address, uint32_t expectedAddress)
        {
            GA2T_CHECK(address == expectedAddress);
            writeWord(address, 0x8badf00du);
            writeWord(address + 4u, 0x5a5aa5a5u);

            GA2T_CHECK(handler(1, 0x100000000ll + 0xffff) == 1);
            GA2T_CHECK(readWord(address) == 0x8badf00du);
            GA2T_CHECK(handler(0x100000001ll, 0xffff) == kExpectedBase);
            GA2T_CHECK(readWord(address) == 0x8badf00du);
            GA2T_CHECK(handler(0, 0xffff) == kExpectedBase);
            GA2T_CHECK(readWord(address) == 0x8badf00du);

            GA2T_CHECK(handler(1, 0xffff) == kExpectedBase);
            GA2T_CHECK(readWord(address) == 0u);
            GA2T_CHECK(readWord(address + 4u) == 0x5a5aa5a5u);
        }

        void checkHandlers()
        {
            constexpr uint32_t count = sizeof(kHandlers) / sizeof(kHandlers[0]);
            for (uint32_t i = 0; i < count; ++i)
                checkHandler(kHandlers[i], kAddresses[i], kExpectedAddresses[i]);
        }
    }

    int runWt24EventWordHandlers()
    {
        installArena();
        const int before = counters().failures;
        checkHandlers();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt24EventWordHandlers);
} // namespace tests
GA2_END_DISC_NS
