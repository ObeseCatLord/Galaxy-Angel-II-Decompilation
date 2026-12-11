// Synthetic coverage for the simple Wave 7 stores and flag branches.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t28.h"
#include "ga2/data_addr_n5_b.h"
#include "test_support.h"
#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kObj = 0x00800000;
        uint32_t rd(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint8_t R8(uint32_t a) { return *mem(a); }
        void wr(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void flagStores()
        {
            installArena();
            wr(kObj + 0x16B0, 0xffffffff); wr(kObj + 0x16A8, 0xabcdef01);
            Game_StoreWordAndMaybeClear_C03197(gptr<void>(kObj), 0x100000000LL);
            GA2T_CHECK(rd(kObj + 0x16B0) == 0 && rd(kObj + 0x16A8) == 0xabcdef01);
            Game_StoreWordAndMaybeClear_C03197(gptr<void>(kObj), 0);
            GA2T_CHECK(rd(kObj + 0x16B0) == 0 && rd(kObj + 0x16A8) == 0);
        }
        void eventHandlers()
        {
            installArena();
#if !GA2_DISC_IS(ZETTAI)
            wr(kData_GlobalEventClear_C01439, 0xABCDEF01);
            GA2T_CHECK(Game_ClearEventWord_C01439(1, 0x10000FFFFLL) == 1);
            GA2T_CHECK(rd(kData_GlobalEventClear_C01439) == 0xABCDEF01);
#if GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t r14 = 0x007F0000;
#else
            constexpr uint32_t r14 = 0x00510000;
#endif
            GA2T_CHECK(Game_ClearEventWord_C01439(0x100000002LL, 0xFFFF) == r14);
            GA2T_CHECK(rd(kData_GlobalEventClear_C01439) == 0xABCDEF01);
            GA2T_CHECK(Game_ClearEventWord_C01439(1, 0xFFFF) == r14);
            GA2T_CHECK(rd(kData_GlobalEventClear_C01439) == 0);
#endif
#if !GA2_DISC_IS(EIGOU_1)
            wr(kData_GlobalEventClear_C06918, 0x76543210);
            GA2T_CHECK(Game_ClearEventWord_C06918(1, 0x10000FFFFLL) == 1);
            GA2T_CHECK(rd(kData_GlobalEventClear_C06918) == 0x76543210);
            uint32_t r69;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            r69 = 0x007F0000;
#else
            r69 = 0x00510000;
#endif
            GA2T_CHECK(Game_ClearEventWord_C06918(2, 0xFFFF) == r69);
            GA2T_CHECK(Game_ClearEventWord_C06918(1, 0xFFFF) == r69);
            GA2T_CHECK(rd(kData_GlobalEventClear_C06918) == 0);
#endif
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            wr(kData_GlobalEventClear_C02777, 0x12345678);
            GA2T_CHECK(Game_ClearEventWord_C02777(0, 9) == 1);
            GA2T_CHECK(Game_ClearEventWord_C02777(0, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalEventClear_C02777) == 0x12345678);
            GA2T_CHECK(Game_ClearEventWord_C02777(1, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalEventClear_C02777) == 0);
#endif
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            wr(kData_GlobalEventClear_C03074_First, 0x11111111);
            wr(kData_GlobalEventClear_C03074_Second, 0x22222222);
            GA2T_CHECK(Game_ClearEventWords_C03074(1, 0x10000) == 0xFFFF);
            GA2T_CHECK(rd(kData_GlobalEventClear_C03074_First) == 0x11111111);
            GA2T_CHECK(Game_ClearEventWords_C03074(0x100000002LL, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalEventClear_C03074_First) == 0 && rd(kData_GlobalEventClear_C03074_Second) == 0x22222222);
            wr(kData_GlobalEventClear_C03074_First, 0x11111111);
            GA2T_CHECK(Game_ClearEventWords_C03074(1, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalEventClear_C03074_First) == 0 && rd(kData_GlobalEventClear_C03074_Second) == 0);
#endif
        }
        void staticBlendData()
        {
            installArena();
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
            wr(kData_GlobalData_C02729, 0x12345678);
            GA2T_CHECK(Game_InitializeStaticBlendData_C02729(1, 0x10000) == 0xFFFF);
            GA2T_CHECK(rd(kData_GlobalData_C02729) == 0x12345678);
            GA2T_CHECK(Game_InitializeStaticBlendData_C02729(0x100000002LL, 0xFFFF) == 0x00510000);
            GA2T_CHECK(rd(kData_GlobalData_C02729) == 0x12345678);
            uint32_t result;
#if GA2_DISC_IS(MUGEN_1)
            result = 0x5092B0;
#elif GA2_DISC_IS(EIGOU_1)
            result = 0x517B38;
#else
            result = 0x50A730;
#endif
            GA2T_CHECK(Game_InitializeStaticBlendData_C02729(1, 0xFFFF) == result);
            GA2T_CHECK(rd(kData_GlobalData_C02729) == 0);
            constexpr uint32_t words[] = {
                0x00000000, 0x3E4104F8, 0x3EB2B8C1, 0xBDC104F8,
                0x3FC90FD9, 0x3E4104F8, 0xBEB2B8C1, 0x3DC104F8,
                0xBFC90FD9, 0xBE4104F8, 0x3EB2B8C1, 0xBDC104F8,
                0x40490FD9, 0xBE4104F8, 0xBEB2B8C1, 0x3DC104F8,
            };
            for (uint32_t i = 0; i < 16; ++i) GA2T_CHECK(rd(kData_GlobalData_C02729 + 8 + i * 4) == words[i]);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x48) == 0x3D0EFA34);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x4C) == 0xBC8EFA34);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x50) == 0xBD0EFA34);
            GA2T_CHECK(rd(kData_GlobalData_C02729 + 0x54) == 0x3C8EFA34);
#endif
        }
        void initializers()
        {
            installArena();
#if !GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(Game_InitializeAdvObject_C06761(gptr<void>(kObj)) == kData_SceneAdvVtable_C06761);
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t adv = 0x2D4880;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t adv = 0x2F0ED0;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t adv = 0x2D6380;
#else
            constexpr uint32_t adv = 0x2F1F90;
#endif
            GA2T_CHECK(rd(kObj + 4) == adv && rd(kObj + 8) == 0 && rd(kObj + 0x14) == 0 && rd(kObj + 0x18) == 0);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t title = 0x2F0998;
            constexpr uint32_t titleResult = 0x14;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t title = 0x2D5E98;
            constexpr uint32_t titleResult = 0x1C;
#else
            constexpr uint32_t title = 0x2F1A58;
            constexpr uint32_t titleResult = 0x14;
#endif
            GA2T_CHECK(Game_InitializeSceneTitle_C07284(gptr<void>(kObj)).addr == kObj + titleResult);
            GA2T_CHECK(rd(kObj + 4) == title && rd(kObj + 8) == 1 && rd(kObj + 0xC) == 0);
            GA2T_CHECK(rd(kObj + 0x10) == 0 && rd(kObj + 0x14) == 0 && rd(kObj + 0x18) == 0 && rd(kObj + 0x1C) == 0);
#endif
        }
    }
    int runW28SimpleStores() { flagStores(); eventHandlers(); staticBlendData(); initializers(); return 0; }
    GA2T_REGISTER(runW28SimpleStores);
}
GA2_END_DISC_NS
