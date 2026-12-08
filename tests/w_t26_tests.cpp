// Art-free tests of t26 event handlers against synthetic guest words.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t26.h"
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
            Game_ClearWordOnEvent1FFFF_C03023,
            Game_ClearWordOnEvent1FFFF_C03029,
            Game_ClearWordOnEvent1FFFF_C03035,
            Game_ClearWordOnEvent1FFFF_C03047,
            Game_ClearWordOnEvent1FFFF_C03291,
            Game_ClearWordOnEvent1FFFF_C03329,
            Game_ClearWordOnEvent1FFFF_C03340,
            Game_ClearWordOnEvent1FFFF_C03381,
            Game_ClearWordOnEvent1FFFF_C03427,
            Game_ClearWordOnEvent1FFFF_C03499,
            Game_ClearWordOnEvent1FFFF_C03532,
            Game_ClearWordOnEvent1FFFF_C03548,
            Game_ClearWordOnEvent1FFFF_C03559,
            Game_ClearWordOnEvent1FFFF_C03574,
            Game_ClearWordOnEvent1FFFF_C03599,
            Game_ClearWordOnEvent1FFFF_C03651,
            Game_ClearWordOnEvent1FFFF_C03666,
            Game_ClearWordOnEvent1FFFF_C03676,
            Game_ClearWordOnEvent1FFFF_C03700,
            Game_ClearWordOnEvent1FFFF_C03715,
            Game_ClearWordOnEvent1FFFF_C03781,
            Game_ClearWordOnEvent1FFFF_C03868,
            Game_ClearWordOnEvent1FFFF_C03919,
            Game_ClearWordOnEvent1FFFF_C03948,
            Game_ClearWordOnEvent1FFFF_C03987,
        };
#if GA2_DISC_IS(ZETTAI)
        constexpr int32_t kExpectedBase = 0x007f0000u;
        constexpr uint32_t kExpectedAddresses[] = {
            0x007eb8a8u,
            0x007eb8b0u,
            0x007eb8b8u,
            0x007eb8c0u,
            0x007eb8e0u,
            0x007eb8e8u,
            0x007eb8f0u,
            0x007eb8f8u,
            0x007eb900u,
            0x007eb910u,
            0x007eb918u,
            0x007eb920u,
            0x007eb928u,
            0x007eb930u,
            0x007eb938u,
            0x007eb940u,
            0x007eb948u,
            0x007eb950u,
            0x007eb958u,
            0x007eb960u,
            0x007eb968u,
            0x007eb978u,
            0x007eb980u,
            0x007eb988u,
            0x007eb990u,
        };
#elif GA2_DISC_IS(MUGEN_1)
        constexpr int32_t kExpectedBase = 0x00510000u;
        constexpr uint32_t kExpectedAddresses[] = {
            0x00509330u,
            0x00509338u,
            0x00509340u,
            0x00509348u,
            0x00509400u,
            0x00509408u,
            0x00509410u,
            0x00509418u,
            0x00509420u,
            0x00509430u,
            0x00509438u,
            0x00509440u,
            0x00509448u,
            0x00509450u,
            0x00509458u,
            0x00509460u,
            0x00509468u,
            0x00509470u,
            0x00509478u,
            0x00509480u,
            0x00509488u,
            0x00509498u,
            0x005094a0u,
            0x005094a8u,
            0x005094b0u,
        };
#elif GA2_DISC_IS(MUGEN_2)
        constexpr int32_t kExpectedBase = 0x007f0000u;
        constexpr uint32_t kExpectedAddresses[] = {
            0x007ed538u,
            0x007ed540u,
            0x007ed548u,
            0x007ed550u,
            0x007ed570u,
            0x007ed578u,
            0x007ed580u,
            0x007ed588u,
            0x007ed590u,
            0x007ed5a0u,
            0x007ed5a8u,
            0x007ed5b0u,
            0x007ed5b8u,
            0x007ed5c0u,
            0x007ed5c8u,
            0x007ed5d0u,
            0x007ed5d8u,
            0x007ed5e0u,
            0x007ed5e8u,
            0x007ed5f0u,
            0x007ed5f8u,
            0x007ed608u,
            0x007ed610u,
            0x007ed618u,
            0x007ed620u,
        };
#elif GA2_DISC_IS(EIGOU_1)
        constexpr int32_t kExpectedBase = 0x00510000u;
        constexpr uint32_t kExpectedAddresses[] = {
            0x00517bb8u,
            0x00517bc0u,
            0x00517bc8u,
            0x00517bd0u,
            0x00517c90u,
            0x00517c98u,
            0x00517ca0u,
            0x00517ca8u,
            0x00517cb0u,
            0x00517cc0u,
            0x00517cc8u,
            0x00517cd0u,
            0x00517cd8u,
            0x00517ce0u,
            0x00517ce8u,
            0x00517cf0u,
            0x00517cf8u,
            0x00517d00u,
            0x00517d08u,
            0x00517d10u,
            0x00517d18u,
            0x00517d28u,
            0x00517d30u,
            0x00517d38u,
            0x00517d40u,
        };
#else // EIGOU_2
        constexpr int32_t kExpectedBase = 0x00510000u;
        constexpr uint32_t kExpectedAddresses[] = {
            0x0050a7b0u,
            0x0050a7b8u,
            0x0050a7c0u,
            0x0050a7c8u,
            0x0050a880u,
            0x0050a888u,
            0x0050a890u,
            0x0050a898u,
            0x0050a8a0u,
            0x0050a8b0u,
            0x0050a8b8u,
            0x0050a8c0u,
            0x0050a8c8u,
            0x0050a8d0u,
            0x0050a8d8u,
            0x0050a8e0u,
            0x0050a8e8u,
            0x0050a8f0u,
            0x0050a8f8u,
            0x0050a900u,
            0x0050a908u,
            0x0050a918u,
            0x0050a920u,
            0x0050a928u,
            0x0050a930u,
        };
#endif

        const uint32_t kAddresses[] = {
            kData_Word_C03023,
            kData_Word_C03029,
            kData_Word_C03035,
            kData_Word_C03047,
            kData_Word_C03291,
            kData_Word_C03329,
            kData_Word_C03340,
            kData_Word_C03381,
            kData_Word_C03427,
            kData_Word_C03499,
            kData_Word_C03532,
            kData_Word_C03548,
            kData_Word_C03559,
            kData_Word_C03574,
            kData_Word_C03599,
            kData_Word_C03651,
            kData_Word_C03666,
            kData_Word_C03676,
            kData_Word_C03700,
            kData_Word_C03715,
            kData_Word_C03781,
            kData_Word_C03868,
            kData_Word_C03919,
            kData_Word_C03948,
            kData_Word_C03987,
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

    int runWt26EventWordHandlers()
    {
        installArena();
        const int before = counters().failures;
        checkHandlers();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt26EventWordHandlers);
} // namespace tests
GA2_END_DISC_NS
