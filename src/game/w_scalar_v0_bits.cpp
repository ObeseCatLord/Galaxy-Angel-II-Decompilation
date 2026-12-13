// Scalar flag accessors whose instruction sequences extract one bit from a loaded word.
#include "ga2gen.h"
#include "ga2/leaf_branch.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig mugen-1 0x00181350, eigou-1 0x00185230, eigou-2 0x00181e70; cluster C01985
// Bit 0 of the model word at the disc-specific offset.
uint32_t Game_GetBit0OfWordB60C60(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    recordLeafBranch(kAddr_Game_GetBit0OfWordB60C60, 0x4u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    return field<uint32_t>(self, 0xc60) & 1u;
#else
    return field<uint32_t>(self, 0xb60) & 1u;
#endif
}

// orig zettai 0x001e3fe8, mugen-1 0x001fc608, mugen-2 0x001e5a90, eigou-1 0x00206e40, eigou-2 0x001fd1e8; cluster C03658
// Bit 0 of the word at +0x48.
uint32_t Game_GetBit0OfWord48_C03658(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_GetBit0OfWord48_C03658, 0x4u);
    return field<uint32_t>(self, 0x48) & 1u;
}

// orig zettai 0x001f84d8, mugen-1 0x00211a90, mugen-2 0x001f9f80, eigou-1 0x0021e128, eigou-2 0x002127f0; cluster C03956
// Bit 0 of the word at +4.
uint32_t Game_GetBit0OfWord4(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_GetBit0OfWord4, 0x4u);
    return field<uint32_t>(self, 4) & 1u;
}

// orig zettai 0x001f84e8, mugen-1 0x00211aa0, mugen-2 0x001f9f90, eigou-1 0x0021e138, eigou-2 0x00212800; cluster C03957
// Whether bit 2 of the word at +4 is set.
uint32_t Game_GetBit2OfWord4(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_GetBit2OfWord4, 0x8u);
    return (field<uint32_t>(self, 4) & 4u) != 0u ? 1u : 0u;
}

// orig zettai 0x001586d8, mugen-1 0x0015eb28, mugen-2 0x0015a170, eigou-1 0x00160b88, eigou-2 0x0015f558; cluster C01520
// Bit 2 of the signed word at +0x6c.
uint32_t Game_GetBit2OfWord6C(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_GetBit2OfWord6C, 0x8u);
    return (static_cast<int32_t>(field<uint32_t>(self, 0x6c)) >> 2) & 1u;
}

// orig mugen-1 0x00181388, eigou-1 0x00185268, eigou-2 0x00181ea8; cluster C01987
// Bit 1 of the signed model word at the disc-specific offset.
uint32_t Game_GetBit1OfWordB60C60(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    recordLeafBranch(kAddr_Game_GetBit1OfWordB60C60, 0x8u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    return (static_cast<int32_t>(field<uint32_t>(self, 0xc60)) >> 1) & 1u;
#else
    return (static_cast<int32_t>(field<uint32_t>(self, 0xb60)) >> 1) & 1u;
#endif
}

// orig mugen-1 0x001813c0, eigou-1 0x001852a0, eigou-2 0x00181ee0; cluster C01989
// Bit 2 of the signed model word at the disc-specific offset.
uint32_t Game_GetBit2OfWordB60C60(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    recordLeafBranch(kAddr_Game_GetBit2OfWordB60C60, 0x8u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    return (static_cast<int32_t>(field<uint32_t>(self, 0xc60)) >> 2) & 1u;
#else
    return (static_cast<int32_t>(field<uint32_t>(self, 0xb60)) >> 2) & 1u;
#endif
}

// orig mugen-1 0x001813f8, eigou-1 0x001852d8, eigou-2 0x00181f18; cluster C01991
// Bit 3 of the signed model word at the disc-specific offset.
uint32_t Game_GetBit3OfWordB60C60(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    recordLeafBranch(kAddr_Game_GetBit3OfWordB60C60, 0x8u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    return (static_cast<int32_t>(field<uint32_t>(self, 0xc60)) >> 3) & 1u;
#else
    return (static_cast<int32_t>(field<uint32_t>(self, 0xb60)) >> 3) & 1u;
#endif
}

// orig mugen-1 0x00181430, eigou-1 0x00185310, eigou-2 0x00181f50; cluster C01993
// Bit 4 of the signed model word at the disc-specific offset.
uint32_t Game_GetBit4OfWordB60C60(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    recordLeafBranch(kAddr_Game_GetBit4OfWordB60C60, 0x8u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    return (static_cast<int32_t>(field<uint32_t>(self, 0xc60)) >> 4) & 1u;
#else
    return (static_cast<int32_t>(field<uint32_t>(self, 0xb60)) >> 4) & 1u;
#endif
}

// orig mugen-1 0x00181468, eigou-1 0x00185348, eigou-2 0x00181f88; cluster C01995
// Bit 5 of the signed model word at the disc-specific offset.
uint32_t Game_GetBit5OfWordB60C60(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    recordLeafBranch(kAddr_Game_GetBit5OfWordB60C60, 0x8u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    return (static_cast<int32_t>(field<uint32_t>(self, 0xc60)) >> 5) & 1u;
#else
    return (static_cast<int32_t>(field<uint32_t>(self, 0xb60)) >> 5) & 1u;
#endif
}

// orig zettai 0x001e14c0, mugen-1 0x001f9aa0, mugen-2 0x001e2f68, eigou-1 0x00204230, eigou-2 0x001fa680; cluster C03624
// Bit 3 of the signed word at +0x48.
uint32_t Game_GetBit3OfWord48(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_GetBit3OfWord48, 0x8u);
    return (static_cast<int32_t>(field<uint32_t>(self, 0x48)) >> 3) & 1u;
}

// orig zettai 0x001f86c0, mugen-1 0x00211c78, mugen-2 0x001fa168, eigou-1 0x0021e310, eigou-2 0x002129d8; cluster C03963
// Bit 1 of the signed word at +4.
uint32_t Game_GetBit1OfWord4(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_GetBit1OfWord4, 0x8u);
    return (static_cast<int32_t>(field<uint32_t>(self, 4)) >> 1) & 1u;
}

// orig zettai 0x001285f8; cluster C06703
// Bit 3 of the signed common word at +0x7878.
uint32_t Common_GetBit3OfWord7878(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    recordLeafBranch(kAddr_Common_GetBit3OfWord7878, 0x8u);
#endif
    return (static_cast<int32_t>(field<uint32_t>(self, 0x7878)) >> 3) & 1u;
}

// orig zettai 0x00128608; cluster C06704
// Bit 2 of the signed common word at +0x7878.
uint32_t Common_GetBit2OfWord7878(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    recordLeafBranch(kAddr_Common_GetBit2OfWord7878, 0x8u);
#endif
    return (static_cast<int32_t>(field<uint32_t>(self, 0x7878)) >> 2) & 1u;
}

// orig zettai 0x001f0280, mugen-1 0x002096a8, mugen-2 0x001f1d38, eigou-1 0x00215cd0, eigou-2 0x0020a408; cluster C03858
// Extracts one bit from the signed word at +0x7c using the low five shift bits.
uint32_t Game_GetBitOfWord7C(gptr<void> self, uint32_t shift)
{
    recordLeafBranch(kAddr_Game_GetBitOfWord7C, 0x8u);
    return (static_cast<int32_t>(field<uint32_t>(self, 0x7c)) >> (shift & 0x1fu)) & 1u;
}
GA2_END_DISC_NS
