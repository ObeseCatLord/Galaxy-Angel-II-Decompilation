// Event-like leaf handlers sharing the (a0 == 1, a1 == 0xffff) predicate; each clears its own program word.
// Names are cluster-qualified pending stronger semantic evidence.

#include "ga2gen.h"

#include "ga2/data_addr_wave_t23.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kV0AfterLui = 0x007f0000;
#else
    constexpr int32_t kV0AfterLui = 0x00510000;
#endif
}

// orig zettai 0x00159948, mugen-1 0x00160140, mugen-2 0x0015b3e8, eigou-1 0x001621f8, eigou-2 0x00160b78; cluster C01563
// Clears kData_Word_C01563 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01563(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01563) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001ca3a0, mugen-1 0x001632d8, mugen-2 0x001cbe40, eigou-1 0x00165320, eigou-2 0x00163d50; cluster C01629
// Clears kData_Word_C01629 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01629(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01629) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00166260, mugen-1 0x00170b70, mugen-2 0x00167d00, eigou-1 0x00174840, eigou-2 0x00171690; cluster C01760
// Clears kData_Word_C01760 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01760(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01760) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00167580, mugen-1 0x00171f18, mugen-2 0x00169020, eigou-1 0x00175be8, eigou-2 0x00172a38; cluster C01775
// Clears kData_Word_C01775 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01775(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01775) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00167ba8, mugen-1 0x00172590, mugen-2 0x00169648, eigou-1 0x00176260, eigou-2 0x001730b0; cluster C01790
// Clears kData_Word_C01790 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01790(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01790) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00169de8, mugen-1 0x00174818, mugen-2 0x0016b888, eigou-1 0x001784d8, eigou-2 0x00175338; cluster C01829
// Clears kData_Word_C01829 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01829(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01829) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0016b420, mugen-1 0x00175e40, mugen-2 0x0016cec0, eigou-1 0x00179b00, eigou-2 0x00176960; cluster C01841
// Clears kData_Word_C01841 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01841(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01841) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0016bb68, mugen-1 0x00176548, mugen-2 0x0016d608, eigou-1 0x0017a208, eigou-2 0x00177068; cluster C01854
// Clears kData_Word_C01854 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01854(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01854) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0016bfe8, mugen-1 0x001769b0, mugen-2 0x0016da88, eigou-1 0x0017a670, eigou-2 0x001774d0; cluster C01862
// Clears kData_Word_C01862 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01862(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01862) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0016c218, mugen-1 0x00176bd8, mugen-2 0x0016dcb8, eigou-1 0x0017a898, eigou-2 0x001776f8; cluster C01868
// Clears kData_Word_C01868 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01868(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01868) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0016c878, mugen-1 0x00177320, mugen-2 0x0016e318, eigou-1 0x0017afe8, eigou-2 0x00177e40; cluster C01884
// Clears kData_Word_C01884 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01884(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01884) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00173f50, mugen-1 0x0017ea90, mugen-2 0x001759f0, eigou-1 0x00182910, eigou-2 0x0017f5b0; cluster C01963
// Clears kData_Word_C01963 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01963(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01963) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00176628, mugen-1 0x001810d0, mugen-2 0x001780c8, eigou-1 0x00184fb0, eigou-2 0x00181bf0; cluster C01979
// Clears kData_Word_C01979 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C01979(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C01979) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00176d98, mugen-1 0x00181970, mugen-2 0x00178838, eigou-1 0x00185880, eigou-2 0x00182490; cluster C02005
// Clears kData_Word_C02005 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02005(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02005) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00179b60, mugen-1 0x00184858, mugen-2 0x0017b600, eigou-1 0x00188778, eigou-2 0x00185378; cluster C02049
// Clears kData_Word_C02049 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02049(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02049) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00179d18, mugen-1 0x00184a10, mugen-2 0x0017b7b8, eigou-1 0x00188930, eigou-2 0x00185530; cluster C02057
// Clears kData_Word_C02057 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02057(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02057) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0017ae30, mugen-1 0x00185b40, mugen-2 0x0017c8d0, eigou-1 0x00189a60, eigou-2 0x00186660; cluster C02072
// Clears kData_Word_C02072 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02072(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02072) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0017c030, mugen-1 0x00186d50, mugen-2 0x0017dad0, eigou-1 0x0018ac78, eigou-2 0x00187870; cluster C02087
// Clears kData_Word_C02087 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02087(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02087) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0017c798, mugen-1 0x001874d0, mugen-2 0x0017e238, eigou-1 0x0018b418, eigou-2 0x00187ff0; cluster C02101
// Clears kData_Word_C02101 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02101(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02101) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0017ce08, mugen-1 0x00187770, mugen-2 0x0017e8a8, eigou-1 0x0018bbc0, eigou-2 0x00188290; cluster C02115
// Clears kData_Word_C02115 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02115(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02115) = 0;
    return kV0AfterLui;
}

// orig zettai 0x0017d918, mugen-1 0x00188230, mugen-2 0x0017f3b8, eigou-1 0x0018d240, eigou-2 0x00188d50; cluster C02130
// Clears kData_Word_C02130 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02130(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02130) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00183090, mugen-1 0x0018ec18, mugen-2 0x00184b30, eigou-1 0x00194278, eigou-2 0x0018f778; cluster C02201
// Clears kData_Word_C02201 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02201(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02201) = 0;
    return kV0AfterLui;
}

// orig zettai 0x00189c78, mugen-1 0x001972a8, mugen-2 0x0018b718, eigou-1 0x00197e08, eigou-2 0x00197e08; cluster C02215
// Clears kData_Word_C02215 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02215(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02215) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001864d0, mugen-1 0x00193210, mugen-2 0x00187f70, eigou-1 0x001988a0, eigou-2 0x00193d70; cluster C02233
// Clears kData_Word_C02233 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02233(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02233) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001880f0, mugen-1 0x00195570, mugen-2 0x00189b90, eigou-1 0x0019ac20, eigou-2 0x001960d0; cluster C02249
// Clears kData_Word_C02249 for (a0, a1) == (1, 0xffff); returns the delay-slot result in v0.
int32_t Game_ClearEventWord_C02249(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C02249) = 0;
    return kV0AfterLui;
}
GA2_END_DISC_NS
