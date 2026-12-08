// Leaf handlers with exact argument-pair checks, a conditional word clear, and their delay-slot result.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t24.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
#if GA2_DISC_IS(ZETTAI)
    constexpr int32_t kEventWordBase = 0x007f0000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr int32_t kEventWordBase = 0x00510000u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kEventWordBase = 0x007f0000u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kEventWordBase = 0x00510000u;
#else // EIGOU_2
    constexpr int32_t kEventWordBase = 0x00510000u;
#endif
}

// orig zettai 0x188150, mugen-1 0x195640, mugen-2 0x189bf0, eigou-1 0x19acf0, eigou-2 0x1961a0; cluster C02252
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02252(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02252) = 0;
    return kEventWordBase;
}

// orig zettai 0x188480, mugen-1 0x195970, mugen-2 0x189f20, eigou-1 0x19b020, eigou-2 0x1964d0; cluster C02258
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02258(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02258) = 0;
    return kEventWordBase;
}

// orig zettai 0x188910, mugen-1 0x195f48, mugen-2 0x18a3b0, eigou-1 0x19b5f8, eigou-2 0x196aa8; cluster C02265
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02265(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02265) = 0;
    return kEventWordBase;
}

// orig zettai 0x1892a0, mugen-1 0x1968d0, mugen-2 0x18ad40, eigou-1 0x19bf80, eigou-2 0x197430; cluster C02276
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02276(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02276) = 0;
    return kEventWordBase;
}

// orig zettai 0x189820, mugen-1 0x196e50, mugen-2 0x18b2c0, eigou-1 0x19c500, eigou-2 0x1979b0; cluster C02286
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02286(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02286) = 0;
    return kEventWordBase;
}

// orig zettai 0x18a300, mugen-1 0x197918, mugen-2 0x18bda0, eigou-1 0x19cfc8, eigou-2 0x198478; cluster C02304
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02304(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02304) = 0;
    return kEventWordBase;
}

// orig zettai 0x1901a8, mugen-1 0x19d7f0, mugen-2 0x191c48, eigou-1 0x1a2c90, eigou-2 0x19e378; cluster C02340
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02340(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02340) = 0;
    return kEventWordBase;
}

// orig zettai 0x194c78, mugen-1 0x1a2b10, mugen-2 0x196718, eigou-1 0x1a8068, eigou-2 0x1a3698; cluster C02378
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02378(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02378) = 0;
    return kEventWordBase;
}

// orig zettai 0x196738, mugen-1 0x1a4830, mugen-2 0x1981d8, eigou-1 0x1a9db0, eigou-2 0x1a53b8; cluster C02395
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02395(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02395) = 0;
    return kEventWordBase;
}

// orig zettai 0x199370, mugen-1 0x1a73d8, mugen-2 0x19ae10, eigou-1 0x1ac978, eigou-2 0x1a7f60; cluster C02427
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02427(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02427) = 0;
    return kEventWordBase;
}

// orig zettai 0x199698, mugen-1 0x1a7700, mugen-2 0x19b138, eigou-1 0x1acca0, eigou-2 0x1a8288; cluster C02433
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02433(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02433) = 0;
    return kEventWordBase;
}

// orig zettai 0x19a210, mugen-1 0x1a7ee8, mugen-2 0x19bcb0, eigou-1 0x1ad488, eigou-2 0x1a8a70; cluster C02439
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02439(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02439) = 0;
    return kEventWordBase;
}

// orig zettai 0x19a908, mugen-1 0x1a8630, mugen-2 0x19c3a8, eigou-1 0x1adbd0, eigou-2 0x1a91b8; cluster C02446
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02446(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02446) = 0;
    return kEventWordBase;
}

// orig zettai 0x19b028, mugen-1 0x1a8d68, mugen-2 0x19cac8, eigou-1 0x1ae308, eigou-2 0x1a98f0; cluster C02455
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02455(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02455) = 0;
    return kEventWordBase;
}

// orig zettai 0x19b720, mugen-1 0x1a9400, mugen-2 0x19d1c0, eigou-1 0x1ae9a0, eigou-2 0x1a9f88; cluster C02460
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02460(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02460) = 0;
    return kEventWordBase;
}

// orig zettai 0x19be00, mugen-1 0x1a9bd0, mugen-2 0x19d8a0, eigou-1 0x1af170, eigou-2 0x1aa758; cluster C02469
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02469(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02469) = 0;
    return kEventWordBase;
}

// orig zettai 0x19c600, mugen-1 0x1aa3c8, mugen-2 0x19e0a0, eigou-1 0x1af968, eigou-2 0x1aaf50; cluster C02475
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02475(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02475) = 0;
    return kEventWordBase;
}

// orig zettai 0x19cc90, mugen-1 0x1aaa30, mugen-2 0x19e730, eigou-1 0x1affd0, eigou-2 0x1ab5b8; cluster C02481
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02481(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02481) = 0;
    return kEventWordBase;
}

// orig zettai 0x19d328, mugen-1 0x1ab0a0, mugen-2 0x19edc8, eigou-1 0x1b0640, eigou-2 0x1abc28; cluster C02487
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02487(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02487) = 0;
    return kEventWordBase;
}

// orig zettai 0x19d938, mugen-1 0x1ab6a0, mugen-2 0x19f3d8, eigou-1 0x1b0c40, eigou-2 0x1ac228; cluster C02493
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02493(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02493) = 0;
    return kEventWordBase;
}

// orig zettai 0x19de28, mugen-1 0x1abb90, mugen-2 0x19f8c8, eigou-1 0x1b1130, eigou-2 0x1ac718; cluster C02499
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02499(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02499) = 0;
    return kEventWordBase;
}

// orig zettai 0x19e1a0, mugen-1 0x1abf08, mugen-2 0x19fc40, eigou-1 0x1b14a8, eigou-2 0x1aca90; cluster C02504
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02504(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02504) = 0;
    return kEventWordBase;
}

// orig zettai 0x19e608, mugen-1 0x1ac370, mugen-2 0x1a00a8, eigou-1 0x1b1910, eigou-2 0x1acef8; cluster C02510
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02510(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02510) = 0;
    return kEventWordBase;
}

// orig zettai 0x19ea70, mugen-1 0x1ac7d8, mugen-2 0x1a0510, eigou-1 0x1b1d78, eigou-2 0x1ad360; cluster C02516
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02516(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02516) = 0;
    return kEventWordBase;
}

// orig zettai 0x19f340, mugen-1 0x1ad090, mugen-2 0x1a0de0, eigou-1 0x1b2b10, eigou-2 0x1adc18; cluster C02531
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C02531(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02531) = 0;
    return kEventWordBase;
}

GA2_END_DISC_NS
