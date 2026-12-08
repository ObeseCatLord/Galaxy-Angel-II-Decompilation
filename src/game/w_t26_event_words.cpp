// Leaf event handlers that conditionally clear an unknown program word and retain the original delay-slot result.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t26.h"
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

// orig zettai 0x001c4aa8, mugen-1 0x001c9188, mugen-2 0x001c6548, eigou-1 0x001d07c0, eigou-2 0x001c9d20; cluster C03023
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03023(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03023) = 0;
    return kEventWordBase;
}

// orig zettai 0x001c5890, mugen-1 0x001c9f48, mugen-2 0x001c7330, eigou-1 0x001d1598, eigou-2 0x001caae0; cluster C03029
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03029(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03029) = 0;
    return kEventWordBase;
}

// orig zettai 0x001c64b0, mugen-1 0x001cab30, mugen-2 0x001c7f50, eigou-1 0x001d2190, eigou-2 0x001cb6c8; cluster C03035
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03035(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03035) = 0;
    return kEventWordBase;
}

// orig zettai 0x001c7ea8, mugen-1 0x001cc550, mugen-2 0x001c9948, eigou-1 0x001d3bd0, eigou-2 0x001cd0e8; cluster C03047
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03047(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03047) = 0;
    return kEventWordBase;
}

// orig zettai 0x001d0ca8, mugen-1 0x001e87b8, mugen-2 0x001d2748, eigou-1 0x001f2770, eigou-2 0x001e9398; cluster C03291
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03291(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03291) = 0;
    return kEventWordBase;
}

// orig zettai 0x001d2380, mugen-1 0x001ea5b0, mugen-2 0x001d3e20, eigou-1 0x001f45a0, eigou-2 0x001eb190; cluster C03329
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03329(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03329) = 0;
    return kEventWordBase;
}

// orig zettai 0x001d2bf0, mugen-1 0x001eae20, mugen-2 0x001d4690, eigou-1 0x001f4e10, eigou-2 0x001eba00; cluster C03340
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03340(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03340) = 0;
    return kEventWordBase;
}

// orig zettai 0x001d58c8, mugen-1 0x001edb08, mugen-2 0x001d7370, eigou-1 0x001f7bb8, eigou-2 0x001ee6e8; cluster C03381
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03381(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03381) = 0;
    return kEventWordBase;
}

// orig zettai 0x001d7b58, mugen-1 0x001f0190, mugen-2 0x001d9600, eigou-1 0x001fa320, eigou-2 0x001f0d70; cluster C03427
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03427(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03427) = 0;
    return kEventWordBase;
}

// orig zettai 0x001da1a0, mugen-1 0x001f2840, mugen-2 0x001dbc48, eigou-1 0x001fcb78, eigou-2 0x001f3420; cluster C03499
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03499(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03499) = 0;
    return kEventWordBase;
}

// orig zettai 0x001dc070, mugen-1 0x001f4710, mugen-2 0x001ddb18, eigou-1 0x001fea48, eigou-2 0x001f52f0; cluster C03532
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03532(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03532) = 0;
    return kEventWordBase;
}

// orig zettai 0x001dcb60, mugen-1 0x001f5200, mugen-2 0x001de608, eigou-1 0x001ff578, eigou-2 0x001f5de0; cluster C03548
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03548(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03548) = 0;
    return kEventWordBase;
}

// orig zettai 0x001dd1e0, mugen-1 0x001f5868, mugen-2 0x001dec88, eigou-1 0x001ffcb8, eigou-2 0x001f6448; cluster C03559
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03559(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03559) = 0;
    return kEventWordBase;
}

// orig zettai 0x001ddbb8, mugen-1 0x001f6090, mugen-2 0x001df660, eigou-1 0x002004e0, eigou-2 0x001f6c70; cluster C03574
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03574(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03574) = 0;
    return kEventWordBase;
}

// orig zettai 0x001e0a58, mugen-1 0x001f90c0, mugen-2 0x001e2500, eigou-1 0x00203828, eigou-2 0x001f9ca0; cluster C03599
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03599(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03599) = 0;
    return kEventWordBase;
}

// orig zettai 0x001e3d00, mugen-1 0x001fc2c8, mugen-2 0x001e57a8, eigou-1 0x00206b00, eigou-2 0x001fcea8; cluster C03651
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03651(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03651) = 0;
    return kEventWordBase;
}

// orig zettai 0x001e45e0, mugen-1 0x001fcc00, mugen-2 0x001e6088, eigou-1 0x00207438, eigou-2 0x001fd7e0; cluster C03666
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03666(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03666) = 0;
    return kEventWordBase;
}

// orig zettai 0x001e5008, mugen-1 0x001fd6e8, mugen-2 0x001e6ab0, eigou-1 0x00207f20, eigou-2 0x001fe2c8; cluster C03676
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03676(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03676) = 0;
    return kEventWordBase;
}

// orig zettai 0x001e6610, mugen-1 0x001fecf0, mugen-2 0x001e80b8, eigou-1 0x002095b8, eigou-2 0x001ff8f0; cluster C03700
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03700(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03700) = 0;
    return kEventWordBase;
}

// orig zettai 0x001e7c28, mugen-1 0x00200308, mugen-2 0x001e96d0, eigou-1 0x0020acb0, eigou-2 0x00200f08; cluster C03715
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03715(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03715) = 0;
    return kEventWordBase;
}

// orig zettai 0x001ecf20, mugen-1 0x002060e0, mugen-2 0x001ee9d8, eigou-1 0x002122d0, eigou-2 0x00206d48; cluster C03781
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03781(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03781) = 0;
    return kEventWordBase;
}

// orig zettai 0x001f06a0, mugen-1 0x00209ac8, mugen-2 0x001f2158, eigou-1 0x002160f0, eigou-2 0x0020a828; cluster C03868
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03868(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03868) = 0;
    return kEventWordBase;
}

// orig zettai 0x001f4fc0, mugen-1 0x0020e400, mugen-2 0x001f6a78, eigou-1 0x0021aa28, eigou-2 0x0020f160; cluster C03919
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03919(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03919) = 0;
    return kEventWordBase;
}

// orig zettai 0x001f8338, mugen-1 0x002118e8, mugen-2 0x001f9de0, eigou-1 0x0021df80, eigou-2 0x00212648; cluster C03948
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03948(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03948) = 0;
    return kEventWordBase;
}

// orig zettai 0x001fa8e0, mugen-1 0x00213e90, mugen-2 0x001fc388, eigou-1 0x00220808, eigou-2 0x00214bf0; cluster C03987
// Clears the unknown program word for a0 == 1 and a1 == 0xffff; returns the original LUI result or 1.
int32_t Game_ClearWordOnEvent1FFFF_C03987(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_C03987) = 0;
    return kEventWordBase;
}

GA2_END_DISC_NS
