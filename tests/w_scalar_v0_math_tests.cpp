#include "ga2gen.h"

#include "ga2/field.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS

namespace tests
{
    int runWScalarV0Math()
    {
        const int before = ::ga2test::counters().failures;
        using ::ga2::gptr;
        using ::ga2test::mem;
        ::ga2test::installArena();
        constexpr uint32_t object = 0x00100000u;
        const gptr<void> self(object);

        for (const uint8_t value : {uint8_t(0), uint8_t(0x7f), uint8_t(0x80), uint8_t(0xff)})
        {
            std::memcpy(mem(object + 0x48u), &value, sizeof(value));
            GA2T_CHECK(Game_Bit7At48_C03618(self) == static_cast<uint8_t>(value >> 7));
            std::memcpy(mem(object + 4u), &value, sizeof(value));
            GA2T_CHECK(Game_Bit7At4_C03958(self) == static_cast<uint8_t>(value >> 7));
        }

        for (const uint16_t value : {uint16_t(0), uint16_t(1), uint16_t(2), uint16_t(0xffff)})
        {
            std::memcpy(mem(object + 8u), &value, sizeof(value));
            GA2T_CHECK(Game_HasFlag2At8_C04537(self) == static_cast<uint32_t>((value & 2u) != 0u));
        }

#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t expectedC05120 = 0x002cfc40u;
        constexpr uint32_t expectedC05701 = 0x004e5638u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t expectedC05120 = 0x002ec240u;
        constexpr uint32_t expectedC05701 = 0x00503208u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t expectedC05120 = 0x002d1740u;
        constexpr uint32_t expectedC05701 = 0x004e72d8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t expectedC05120 = 0x002fa340u;
        constexpr uint32_t expectedC05701 = 0x00511a78u;
#else
        constexpr uint32_t expectedC05120 = 0x002ed300u;
        constexpr uint32_t expectedC05701 = 0x00504698u;
#endif
        GA2T_CHECK(Game_AddressConstant_C05120().addr == expectedC05120);
        GA2T_CHECK(Game_AddressConstant_C05701().addr == expectedC05701);

        for (const int32_t value : {int32_t(3), int32_t(4), int32_t(5), int32_t(6), int32_t(7),
                                    int32_t(-1), int32_t(0x80000000u)})
        {
            std::memcpy(mem(object + 0x48u), &value, sizeof(value));
            const uint32_t expected = static_cast<uint32_t>(value >= 4 && value <= 6);
            GA2T_CHECK(Game_IsWord48InRange_C02032(self) == expected);
        }

#if GA2_DISC_IS(ZETTAI)
        for (const int32_t value : {int32_t(0), int32_t(1), int32_t(0x7fffffff),
                                    int32_t(0x80000000u), int32_t(-1)})
        {
            std::memcpy(mem(object + 0x7840u), &value, sizeof(value));
            GA2T_CHECK(Common_GetNotSignBit7840_C06707(self) == static_cast<uint32_t>(value >= 0));
        }
#endif

#if GA2_DISC_IS(EIGOU_1)
        for (const int32_t value : {int32_t(0), int32_t(1), int32_t(0x7fffffff), int32_t(-1),
                                    int32_t(0x80000000u)})
        {
            std::memcpy(mem(object + 0x1c0cu), &value, sizeof(value));
            GA2T_CHECK(Game_IsPositive1C0C_C03279(self) == static_cast<uint32_t>(value > 0));
        }
#endif

        for (const int32_t value : {int32_t(0), int32_t(1), int32_t(-1), int32_t(0x80000000u)})
        {
            std::memcpy(mem(object + 0x5cu), &value, sizeof(value));
            const uint64_t stockLane = static_cast<uint64_t>(static_cast<int64_t>(value));
            GA2T_CHECK(Game_IsNonzero5C_C03680(self) == static_cast<uint32_t>(stockLane != 0u));
        }

        for (const int32_t value : {int32_t(0), int32_t(1), int32_t(2), int32_t(-1),
                                    int32_t(0x80000000u)})
        {
            std::memcpy(mem(object + 0x100u), &value, sizeof(value));
            GA2T_CHECK(Common_IsWord100One_C00407(self) == static_cast<uint32_t>(value == 1));
        }

        for (const int32_t value : {int32_t(0), int32_t(1), int32_t(-1), int32_t(0x40000000),
                                    int32_t(0x7fffffff), int32_t(0x80000000u)})
        {
            const uint32_t input = static_cast<uint32_t>(value);
            const uint32_t expected = static_cast<uint32_t>(static_cast<uint64_t>(input) * 184u);
            GA2T_CHECK(static_cast<uint32_t>(Game_Multiply184_C04432(value)) == expected);
        }

        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWScalarV0Math);
}

GA2_END_DISC_NS
