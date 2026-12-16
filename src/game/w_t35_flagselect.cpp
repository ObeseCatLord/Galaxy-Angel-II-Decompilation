// Wave t35, game: the two siblings that apply a flag (1 on mugen-1/eigou-1/eigou-2, 0 on zettai/mugen-2) to the game object
// according to a signed index byte read from their argument (clusters C02784 and C07137).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t2.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bdd60, eigou-1 0x001c3888, eigou-2 0x001be8f8; cluster C02784
// descriptive name: reads the signed index byte of self (Common_GetIndexedByte2, index 0) and switches the value 1 into the
// game object (the word kData_GamePtr_2cca6c): below 0x27 the word table at +0xbc0 (+0xdac eigou-1) and the word table at
// +0x3d0 of the object at +0x540 (+0x5e0 eigou-1); 0x27 .. 0x2a the selector word read from a rodata table (a jump-table
// region of the program: it holds the words 0x10 0x12 0x11 0x13 there) goes to C01749; 0x2b sets C01745 slots 6 and 7, 0x2c
// slots 4 and 5. Always ends with Common_SetDeviceFlagWord(0, 1) and returns 0.
int32_t Game_ApplyIndexedFlagOn_C02784(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTable = 0x00300d34u, kOffObject = 0x540u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTable = 0x0030f2d4u, kOffObject = 0x5e0u;
#else
    constexpr uint32_t kTable = 0x00302164u, kOffObject = 0x540u;
#endif
#if GA2_DISC_IS(EIGOU_1)
    const int32_t idx = Common_GetIndexedByte2B(self, 0u);
#else
    const int32_t idx = Common_GetIndexedByte2(self, 0u);
#endif
    const uint32_t game = kData_GamePtr_2cca6c;
    if (idx < 0x27)
    {
        Game_SetWordIndexed71C(gptr<void>(at<uint32_t>(game)), idx, 1u);
        Game_SetScaledWordAt3D0_C01503(gptr<void>(field<uint32_t>(gptr<void>(at<uint32_t>(game)), kOffObject)), idx, 1u);
    }
    else if (idx < 0x2b)
    {
        const int32_t selector = at<int32_t>(kTable + (static_cast<uint32_t>(idx) << 2));
        Game_SetPostEffectMapAttribute_C01749(gptr<void>(at<uint32_t>(game)), selector, 1);
    }
    else if (idx == 0x2b)
    {
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 6, 1);
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 7, 1);
    }
    else if (idx == 0x2c)
    {
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 4, 1);
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 5, 1);
    }
    Common_SetDeviceFlagWord(0, 1u);
    return 0;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001bbd20, mugen-2 0x001bd7c0; cluster C07137
// descriptive name: the zettai / mugen-2 version of Game_ApplyIndexedFlagOn_C02784 with the value 0 (flag off) and the
// thresholds 0x22 / 0x26 / 0x26 / 0x27; below 0x22 only the word table of C01741 is written; the selector word of the
// 0x22 .. 0x25 range comes from the rodata table at 0x2e3cd8 (mugen-2 0x2e5978).
int32_t Game_ApplyIndexedFlagOff_C07137(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTable = 0x002e3cd8u;
#else
    constexpr uint32_t kTable = 0x002e5978u;
#endif
    const int32_t idx = Common_GetIndexedByte2(self, 0u);
    const uint32_t game = kData_GamePtr_2cca6c;
    if (idx < 0x22)
    {
        Game_SetWordIndexed71C(gptr<void>(at<uint32_t>(game)), idx, 0u);
    }
    else if (idx < 0x26)
    {
        const int32_t selector = at<int32_t>(kTable + (static_cast<uint32_t>(idx) << 2));
        Game_SetPostEffectMapAttribute_C01749(gptr<void>(at<uint32_t>(game)), selector, 0);
    }
    else if (idx == 0x26)
    {
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 6, 0);
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 7, 0);
    }
    else if (idx == 0x27)
    {
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 4, 0);
        ShortC3_C01745(gptr<void>(at<uint32_t>(game)), 5, 0);
    }
    Common_SetDeviceFlagWord(0, 1u);
    return 0;
}
#endif
GA2_END_DISC_NS
