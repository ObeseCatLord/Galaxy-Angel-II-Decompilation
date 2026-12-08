// Event handlers that clear their respective program words for the (1, 0xffff) event.
// The argument comparisons are 64-bit register comparisons in each listing.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t25.h"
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

// orig zettai 0x001a06d0, mugen-1 0x001ae398, mugen-2 0x001a2170, eigou-1 0x001b3e18, eigou-2 0x001aef20; cluster C02547
// Clears the event word at zettai address 0x7eb668 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb668(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb668) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a20b0, mugen-1 0x001afb30, mugen-2 0x001a3b50, eigou-1 0x001b55f8, eigou-2 0x001b06c8; cluster C02564
// Clears the event word at zettai address 0x7eb670 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb670(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb670) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a22d0, mugen-1 0x001afd88, mugen-2 0x001a3d70, eigou-1 0x001b5850, eigou-2 0x001b0920; cluster C02574
// Clears the event word at zettai address 0x7eb678 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb678(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb678) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a2d90, mugen-1 0x001b0828, mugen-2 0x001a4830, eigou-1 0x001b62f0, eigou-2 0x001b13c0; cluster C02581
// Clears the event word at zettai address 0x7eb680 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb680(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb680) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a3420, mugen-1 0x001b0ea0, mugen-2 0x001a4ec0, eigou-1 0x001b6968, eigou-2 0x001b1a38; cluster C02591
// Clears the event word at zettai address 0x7eb688 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb688(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb688) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a37e8, mugen-1 0x001b1230, mugen-2 0x001a5288, eigou-1 0x001b6cf8, eigou-2 0x001b1dc8; cluster C02598
// Clears the event word at zettai address 0x7eb690 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb690(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb690) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a41e0, mugen-1 0x001b1ae8, mugen-2 0x001a5c80, eigou-1 0x001b75b0, eigou-2 0x001b2680; cluster C02608
// Clears the event word at zettai address 0x7eb698 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb698(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb698) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a4870, mugen-1 0x001b2130, mugen-2 0x001a6310, eigou-1 0x001b7ca8, eigou-2 0x001b2cc8; cluster C02617
// Clears the event word at zettai address 0x7eb6a0 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb6a0(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb6a0) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a4ad0, mugen-1 0x001b24a8, mugen-2 0x001a6570, eigou-1 0x001b7f60, eigou-2 0x001b3040; cluster C02624
// Clears the event word at zettai address 0x7eb6a8 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb6a8(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb6a8) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a5108, mugen-1 0x001b2ae0, mugen-2 0x001a6ba8, eigou-1 0x001b8598, eigou-2 0x001b3678; cluster C02634
// Clears the event word at zettai address 0x7eb6b0 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb6b0(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb6b0) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a7120, mugen-1 0x001b4a58, mugen-2 0x001a8bc0, eigou-1 0x001ba510, eigou-2 0x001b55f0; cluster C02657
// Clears the event word at zettai address 0x7eb6c0 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb6c0(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb6c0) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001a7600, mugen-1 0x001b4f38, mugen-2 0x001a90a0, eigou-1 0x001ba9f0, eigou-2 0x001b5ad0; cluster C02667
// Clears the event word at zettai address 0x7eb6c8 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb6c8(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb6c8) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001aabc0, mugen-1 0x001b8d30, mugen-2 0x001ac660, eigou-1 0x001be798, eigou-2 0x001b98c8; cluster C02699
// Clears the event word at zettai address 0x7eb7a0 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb7a0(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb7a0) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001abd00, mugen-1 0x001b9f98, mugen-2 0x001ad7a0, eigou-1 0x001bfa00, eigou-2 0x001bab30; cluster C02710
// Clears the event word at zettai address 0x7eb7a8 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb7a8(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb7a8) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001acbc0, mugen-1 0x001bc2d0, mugen-2 0x001ae660, eigou-1 0x001c1d38, eigou-2 0x001bce68; cluster C02749
// Clears the event word at zettai address 0x7eb7c0 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb7c0(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb7c0) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001acf50, mugen-1 0x001bc688, mugen-2 0x001ae9f0, eigou-1 0x001c20f0, eigou-2 0x001bd220; cluster C02755
// Clears the event word at zettai address 0x7eb7c8 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb7c8(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb7c8) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001bcbd0, mugen-1 0x001bff50, mugen-2 0x001be670, eigou-1 0x001c7188, eigou-2 0x001c0ae8; cluster C02828
// Clears the event word at zettai address 0x7eb860 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb860(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb860) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001be948, mugen-1 0x001c2438, mugen-2 0x001c03e8, eigou-1 0x001c9a38, eigou-2 0x001c2fd0; cluster C02942
// Clears the event word at zettai address 0x7eb868 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb868(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb868) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001bf088, mugen-1 0x001c2b20, mugen-2 0x001c0b28, eigou-1 0x001ca0c0, eigou-2 0x001c36b8; cluster C02951
// Clears the event word at zettai address 0x7eb870 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb870(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb870) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001bf498, mugen-1 0x001c2f20, mugen-2 0x001c0f38, eigou-1 0x001ca4c0, eigou-2 0x001c3ab8; cluster C02960
// Clears the event word at zettai address 0x7eb878 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb878(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb878) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001c0ad8, mugen-1 0x001c5100, mugen-2 0x001c2578, eigou-1 0x001cc6a0, eigou-2 0x001c5c98; cluster C02986
// Clears the event word at zettai address 0x7eb880 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb880(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb880) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001c16c8, mugen-1 0x001c5cd0, mugen-2 0x001c3168, eigou-1 0x001cd298, eigou-2 0x001c6868; cluster C02995
// Clears the event word at zettai address 0x7eb888 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb888(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb888) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001c2318, mugen-1 0x001c68f0, mugen-2 0x001c3db8, eigou-1 0x001cdee0, eigou-2 0x001c7488; cluster C03002
// Clears the event word at zettai address 0x7eb890 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb890(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb890) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001c2d70, mugen-1 0x001c7358, mugen-2 0x001c4810, eigou-1 0x001ce970, eigou-2 0x001c7ef0; cluster C03010
// Clears the event word at zettai address 0x7eb898 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb898(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb898) = 0;
    return kV0AfterLui;
}

// orig zettai 0x001c39d0, mugen-1 0x001c8038, mugen-2 0x001c5470, eigou-1 0x001cf660, eigou-2 0x001c8bd0; cluster C03016
// Clears the event word at zettai address 0x7eb8a0 when both full-register arguments match; returns the branch-delay-slot value in v0.
int32_t Game_ClearWordOnEvent1FFFF_7eb8a0(int64_t a0, int64_t a1)
{
    if (a1 != 0xffff)
        return 1;
    if (a0 == 1)
        at<uint32_t>(kData_Word_7eb8a0) = 0;
    return kV0AfterLui;
}

GA2_END_DISC_NS
