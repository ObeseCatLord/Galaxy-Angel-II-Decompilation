// t231: Game_DrawTargetKindLabel_C02652, compared with a written-out call of the text routine on the t216 fixture.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t231.h"
#include "w_t216_support.h"

#include <array>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace label231
    {
        using namespace draw216;

        constexpr uint32_t kObj = 0x00700000u, kRect = 0x00710000u, kUnit = 0x00720000u, kStrings = 0x00730000u,
                           kTables = 0x00740000u;

        void testLabel()
        {
            const auto seed = [](uint32_t unit) {
                return [unit](World &) {
                    seedGlyphs();
                    // x = 300.25 - 50.8 = 249.4 -> 249 (250 if each part were truncated); y = 160.25 - 20.9 = 139.3 -> 139
                    putF(kRect + 0x14u, 200.0f);
                    putF(kRect + 0x24u, 100.25f);
                    putF(kRect + 0x38u, 0.507f);
                    putF(kRect + 0x18u, 120.0f);
                    putF(kRect + 0x28u, 40.25f);
                    putF(kRect + 0x3cu, 0.52f);
                    std::memset(mem(kObj), 0, 0x200u);
                    std::memset(mem(kUnit), 0, 0x400u);
                    put32(kObj + 0x120u, unit);
                    str(kStrings + 0x20u, "Sharpshooter"); // 12 * 16 / 4 = 48
                    str(kStrings + 0x40u, "None");         // 16
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
                    put32(kUnit + 0x334u, 3u);
#elif GA2_DISC_IS(EIGOU_1)
                    put32(kUnit + 0x354u, 3u);
#else
                    put32(kUnit + 0x2f4u, 3u);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                    constexpr uint32_t kNames = GA2_DISC == 0 ? 0x2cd430u : 0x2cef50u;
                    put32(kNames + 4u * 3u, kStrings + 0x20u);
                    put32(kNames + 4u * 10u, kStrings + 0x40u);
#else
#if GA2_DISC_IS(EIGOU_1)
                    constexpr uint32_t kNames = 0xed0u;
#else
                    constexpr uint32_t kNames = 0xce4u;
#endif
                    put32(kData_Ptr_GameTables_t216, kTables);
                    put32(kTables + kNames + 4u * 3u, kStrings + 0x20u);
                    put32(kTables + kNames + 4u * 10u, kStrings + 0x40u);
#endif
                };
            };
            const auto native = [](World &) {
                Game_DrawTargetKindLabel_C02652(1u, 2u, 3u, gptr<void>(kRect), gptr<void>(kObj));
            };
            const auto draws = [](uint32_t name, float x) {
                return [name, x](World &) {
                    (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, 0xffffffffu, gptr<const uint8_t>(name), x, 139.0f);
                };
            };
            (void)compare(seed(kUnit), native, draws(kStrings + 0x20u, 201.0f), __LINE__);
            (void)compare(seed(0u), native, draws(kStrings + 0x40u, 233.0f), __LINE__); // no unit: kind 10
        }
    }

    int runW231Label()
    {
        label231::testLabel();
        return 0;
    }
    GA2T_REGISTER(runW231Label);
}
GA2_END_DISC_NS
