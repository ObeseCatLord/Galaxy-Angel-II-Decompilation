// Synthetic checks for all 56 one-instruction accessors using independently seeded guest words.
#include "ga2gen.h"

#include "test_support.h"
#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI)
#define GA2_TEST_ACCESS_OFFSET(z, m1, m2, m2b, e2) (z)
#elif GA2_DISC_IS(MUGEN_1)
#define GA2_TEST_ACCESS_OFFSET(z, m1, m2, m2b, e2) (m1)
#elif GA2_DISC_IS(MUGEN_2)
#define GA2_TEST_ACCESS_OFFSET(z, m1, m2, m2b, e2) (m2)
#elif GA2_DISC_IS(EIGOU_1)
#define GA2_TEST_ACCESS_OFFSET(z, m1, m2, m2b, e2) (m2b)
#else
#define GA2_TEST_ACCESS_OFFSET(z, m1, m2, m2b, e2) (e2)
#endif

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kObject = 0x00100000u;
        uint32_t readWord(uint32_t address) { uint32_t value; std::memcpy(&value, mem(address), 4); return value; }
        void writeWord(uint32_t address, uint32_t value) { std::memcpy(mem(address), &value, 4); }
        int32_t signedWord(uint32_t bits) { int32_t value; std::memcpy(&value, &bits, 4); return value; }
        void checkGetter(int32_t (*fn)(gptr<void>), uint32_t offset)
        {
            writeWord(kObject + offset, 0xfedcba98u);
            GA2T_CHECK(fn(gptr<void>(kObject)) == signedWord(0xfedcba98u));
            writeWord(kObject + offset, 0x12345678u);
            GA2T_CHECK(fn(gptr<void>(kObject)) == 0x12345678);
        }
        void checkSetter(void (*fn)(gptr<void>, uint32_t), uint32_t offset)
        {
            writeWord(kObject + offset, 0x76543210u);
            fn(gptr<void>(kObject), 0x89abcdefu);
            GA2T_CHECK(readWord(kObject + offset) == 0x89abcdefu);
        }
        void checkClearer(void (*fn)(gptr<void>), uint32_t offset)
        {
            writeWord(kObject + offset, 0x89abcdefu);
            fn(gptr<void>(kObject));
            GA2T_CHECK(readWord(kObject + offset) == 0u);
        }
    }

    int runWSingleAccessLeaves()
    {
        installArena();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Common_GetWord_C00034, GA2_TEST_ACCESS_OFFSET(0x10u, 0x10u, 0x10u, 0x10u, 0x10u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Common_GetWord_C00040, GA2_TEST_ACCESS_OFFSET(0x30u, 0x30u, 0x30u, 0x30u, 0x30u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Common_GetWord_C00041, GA2_TEST_ACCESS_OFFSET(0x34u, 0x34u, 0x34u, 0x34u, 0x34u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Common_ClearWord_C00409, GA2_TEST_ACCESS_OFFSET(0x108u, 0x108u, 0x108u, 0x108u, 0x108u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Common_SetWord_C00414, GA2_TEST_ACCESS_OFFSET(0x20u, 0x20u, 0x20u, 0x20u, 0x20u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01054, GA2_TEST_ACCESS_OFFSET(0x1cu, 0x1cu, 0x1cu, 0x1cu, 0x1cu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01068, GA2_TEST_ACCESS_OFFSET(0x1cu, 0x1cu, 0x1cu, 0x1cu, 0x1cu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01076, GA2_TEST_ACCESS_OFFSET(0x1cu, 0x1cu, 0x1cu, 0x1cu, 0x1cu));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01086, GA2_TEST_ACCESS_OFFSET(0x0u, 0x1cu, 0x0u, 0x1cu, 0x1cu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01522, GA2_TEST_ACCESS_OFFSET(0x74u, 0x74u, 0x74u, 0x74u, 0x74u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01540, GA2_TEST_ACCESS_OFFSET(0x1f4u, 0x1f4u, 0x1f4u, 0x254u, 0x1f4u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C01692, GA2_TEST_ACCESS_OFFSET(0x0u, 0x554u, 0x0u, 0x5fcu, 0x554u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C01707, GA2_TEST_ACCESS_OFFSET(0x458u, 0x460u, 0x458u, 0x500u, 0x460u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01857, GA2_TEST_ACCESS_OFFSET(0x60u, 0x60u, 0x60u, 0x60u, 0x60u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C01864, GA2_TEST_ACCESS_OFFSET(0x60u, 0x60u, 0x60u, 0x60u, 0x60u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Game_ClearWord_C01898, GA2_TEST_ACCESS_OFFSET(0x188u, 0x188u, 0x188u, 0x188u, 0x188u));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Game_ClearWord_C01911, GA2_TEST_ACCESS_OFFSET(0x0u, 0x268u, 0x0u, 0x268u, 0x268u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02095, GA2_TEST_ACCESS_OFFSET(0x9c4u, 0xab4u, 0x9c4u, 0xbb4u, 0xab4u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02109, GA2_TEST_ACCESS_OFFSET(0x9c0u, 0xab0u, 0x9c0u, 0xbb0u, 0xab0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02267, GA2_TEST_ACCESS_OFFSET(0x64u, 0x64u, 0x64u, 0x64u, 0x64u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02268, GA2_TEST_ACCESS_OFFSET(0x6cu, 0x6cu, 0x6cu, 0x6cu, 0x6cu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C02271, GA2_TEST_ACCESS_OFFSET(0x68u, 0x68u, 0x68u, 0x68u, 0x68u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02278, GA2_TEST_ACCESS_OFFSET(0x64u, 0x64u, 0x64u, 0x64u, 0x64u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02279, GA2_TEST_ACCESS_OFFSET(0x68u, 0x68u, 0x68u, 0x68u, 0x68u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02295, GA2_TEST_ACCESS_OFFSET(0x7cu, 0x7cu, 0x7cu, 0x7cu, 0x7cu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02357, GA2_TEST_ACCESS_OFFSET(0x60u, 0x60u, 0x60u, 0x60u, 0x60u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C02385, GA2_TEST_ACCESS_OFFSET(0xbcu, 0xfcu, 0xbcu, 0xfcu, 0xfcu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C02552, GA2_TEST_ACCESS_OFFSET(0x94u, 0x94u, 0x94u, 0x94u, 0x94u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02553, GA2_TEST_ACCESS_OFFSET(0x98u, 0x98u, 0x98u, 0x98u, 0x98u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Game_ClearWord_C02586, GA2_TEST_ACCESS_OFFSET(0x150u, 0x150u, 0x150u, 0x150u, 0x150u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02610, GA2_TEST_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C02611, GA2_TEST_ACCESS_OFFSET(0x7cu, 0x7cu, 0x7cu, 0x7cu, 0x7cu));
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C02734, GA2_TEST_ACCESS_OFFSET(0x0u, 0x184u, 0x0u, 0x184u, 0x184u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Game_ClearWord_C02957, GA2_TEST_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C03237, GA2_TEST_ACCESS_OFFSET(0x14cu, 0x14cu, 0x14cu, 0x14cu, 0x14cu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C03621, GA2_TEST_ACCESS_OFFSET(0x9cu, 0xa0u, 0x9cu, 0xc8u, 0xa0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C03697, GA2_TEST_ACCESS_OFFSET(0x318u, 0x318u, 0x318u, 0x318u, 0x318u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C03859, GA2_TEST_ACCESS_OFFSET(0x7cu, 0x7cu, 0x7cu, 0x7cu, 0x7cu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C03863, GA2_TEST_ACCESS_OFFSET(0x88u, 0x88u, 0x88u, 0x88u, 0x88u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C03875, GA2_TEST_ACCESS_OFFSET(0x124u, 0x124u, 0x124u, 0x124u, 0x124u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C03876, GA2_TEST_ACCESS_OFFSET(0x124u, 0x124u, 0x124u, 0x124u, 0x124u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C04023, GA2_TEST_ACCESS_OFFSET(0x10u, 0x10u, 0x10u, 0x10u, 0x10u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C04031, GA2_TEST_ACCESS_OFFSET(0xcu, 0xcu, 0xcu, 0xcu, 0xcu));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C04076, GA2_TEST_ACCESS_OFFSET(0x50u, 0x50u, 0x50u, 0x50u, 0x50u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C04101, GA2_TEST_ACCESS_OFFSET(0x48u, 0x48u, 0x48u, 0x48u, 0x48u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Game_GetWord_C04122, GA2_TEST_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkSetter(&Game_SetWord_C04123, GA2_TEST_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Unknown_ClearWord_C05100, GA2_TEST_ACCESS_OFFSET(0x50u, 0x50u, 0x50u, 0x50u, 0x50u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Unknown_GetWord_C06094, GA2_TEST_ACCESS_OFFSET(0x10u, 0x10u, 0x10u, 0x10u, 0x10u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Unknown_GetWord_C06303, GA2_TEST_ACCESS_OFFSET(0x18u, 0x18u, 0x0u, 0x18u, 0x18u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Game_ClearWord_C06498, GA2_TEST_ACCESS_OFFSET(0x4u, 0x4u, 0x4u, 0x4u, 0x4u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Game_ClearWord_C06503, GA2_TEST_ACCESS_OFFSET(0x4u, 0x4u, 0x4u, 0x4u, 0x4u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkClearer(&Game_ClearWord_C06513, GA2_TEST_ACCESS_OFFSET(0x4u, 0x4u, 0x4u, 0x4u, 0x4u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Common_GetWord_C06711, GA2_TEST_ACCESS_OFFSET(0x8u, 0x8u, 0x8u, 0x0u, 0x8u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        checkSetter(&Game_SetWord_C06818, GA2_TEST_ACCESS_OFFSET(0x544u, 0x0u, 0x544u, 0x0u, 0x0u));
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
        checkGetter(&Unknown_GetWord_C07281, GA2_TEST_ACCESS_OFFSET(0x9b0u, 0xaa0u, 0x9b0u, 0x0u, 0xaa0u));
#endif
        return 0;
    }
    GA2T_REGISTER(runWSingleAccessLeaves);
}
GA2_END_DISC_NS
#undef GA2_TEST_ACCESS_OFFSET
