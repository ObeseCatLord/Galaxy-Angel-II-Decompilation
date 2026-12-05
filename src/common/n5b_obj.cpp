// Object helpers of the common library (N5, group B): a time-span test, selecting the current entry of a list object,
// a scaled pair of values and two walks over an object's link list. The classes are not decompiled yet, so members are
// named by offset; names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00127620, mugen-1 0x00127820, mugen-2 0x001276b0, eigou-1 0x00127968, eigou-2 0x00127820; cluster 681
// The object holds a byte count n at +0, a halfword at +2 (the end of the covered range) and n pairs of halfwords from
// +4: (start, length). The time t becomes the frame f = trunc(t * 60 + 0.5) (CVT.W.S). Returns 0 when f is not below
// the halfword at +2 or lies inside one of the spans [start, start + length); 1 when it lies before the first span,
// between two spans, or after the last (the pairs are walked in order, so each start is compared before its end) or
// when n is 0.
uint32_t Common_IsTimeInGap(gptr<void> self, float t)
{
    float f = t * ::ga2::floatFromBits(0x42700000u);
    f = f + ::ga2::floatFromBits(0x3f000000u);
    const int32_t frame = ::ga2::cvtWS(f);
    if (!(frame < static_cast<int32_t>(field<uint16_t>(self, 2))))
        return 0u;
    const int32_t count = field<uint8_t>(self, 0);
    if (count == 0)
        return 1u;
    int32_t i = 0;
    uint32_t start = field<uint16_t>(self, 4);
    uint32_t length = field<uint16_t>(self, 6);
    for (;;)
    {
        if (frame < static_cast<int32_t>(start))
            return 1u;
        const uint32_t end = start + length;
        if (frame < static_cast<int32_t>(end))
            return 0u;
        i += 1;
        if (!(i < count))
            return 1u;
        start = field<uint16_t>(self, 4u + static_cast<uint32_t>(i) * 4u);
        length = field<uint16_t>(self, 6u + static_cast<uint32_t>(i) * 4u);
    }
}

// orig zettai 0x001171e0, mugen-1 0x001172b8, mugen-2 0x00117260, eigou-1 0x001172b8, eigou-2 0x001172b8; cluster 401
// Makes entry idx of the array at +0x44 the current one (+0x50 = idx, +0x100 = 0). An entry whose word +4 is negative
// ends the call at once (the result is then the entry pointer itself, as the original leaves it in v0). Otherwise the
// float at +0x104 becomes the entry's float +0x10, or its float +0x14 when that one is -1.0; +0x100 becomes 1 when the
// entry's float +0xc is not 0.0 (a NaN counts as not zero). Returns 1.
uint32_t Common_SelectEntryByIndex(gptr<void> self, int32_t idx)
{
    const uint32_t array = field<uint32_t>(self, 0x44);
    field<int32_t>(self, 0x50) = idx;
    field<uint32_t>(self, 0x100) = 0u;
    const uint32_t entry = at<uint32_t>(array + static_cast<uint32_t>(idx) * 4u);
    if (at<int32_t>(entry + 4u) < 0)
        return entry;
    const float f1 = at<float>(entry + 0x10u);
    const float minusOne = ::ga2::floatFromBits(0xbf800000u);
    const bool isMinusOne = (f1 == minusOne);
    field<float>(self, 0x104) = f1;
    if (isMinusOne)
        field<float>(self, 0x104) = at<float>(entry + 0x14u);
    const uint32_t entry2 = at<uint32_t>(array + field<uint32_t>(self, 0x50) * 4u);
    const float f0 = at<float>(entry2 + 0xcu);
    if (!(f0 == 0.0f))
        field<uint32_t>(self, 0x100) = 1u;
    return 1u;
}

// orig zettai 0x00127288, mugen-1 0x00127478, mugen-2 0x00127308, eigou-1 0x001275c0, eigou-2 0x00127478; cluster 674
// Two values for the object. Bit 1 of its flag word (+0) selects whether they are scaled: with it set each integer
// (as a float) is multiplied by the float at +0xc and by 8.0 and converted with CVT.W.S, else it is copied. flag != 0
// takes the integers at +0x18 and +0x1c into *outA and *outB; flag == 0 takes the one at +0x10 into *outA and stores 0
// in *outB. The result is whatever the original leaves in v0: 2 when scaled, else the unscaled word written to *outA.
uint32_t Common_GetScaledPair(gptr<void> self, int32_t flag, gptr<int32_t> outA, gptr<int32_t> outB)
{
    uint32_t v0 = field<uint32_t>(self, 0);
    if (flag != 0)
    {
        v0 &= 2u;
        if (v0 == 0u)
        {
            v0 = field<uint32_t>(self, 0x18);
            *outA = static_cast<int32_t>(v0);
            *outB = field<int32_t>(self, 0x1c);
            return v0;
        }
        float f1 = static_cast<float>(field<int32_t>(self, 0x18));
        const float f2 = field<float>(self, 0xc);
        const float f3 = ::ga2::floatFromBits(0x41000000u);
        f1 = f1 * f2;
        f1 = f1 * f3;
        *outA = ::ga2::cvtWS(f1);
        float f0 = static_cast<float>(field<int32_t>(self, 0x1c));
        f0 = f0 * f2;
        f0 = f0 * f3;
        *outB = ::ga2::cvtWS(f0);
        return v0;
    }
    v0 &= 2u;
    if (v0 == 0u)
    {
        v0 = field<uint32_t>(self, 0x10);
        *outA = static_cast<int32_t>(v0);
        *outB = 0;
        return v0;
    }
    float f0 = static_cast<float>(field<int32_t>(self, 0x10));
    const float f1 = field<float>(self, 0xc);
    const float f2 = ::ga2::floatFromBits(0x41000000u);
    f0 = f0 * f1;
    f0 = f0 * f2;
    *outA = ::ga2::cvtWS(f0);
    *outB = 0;
    return v0;
}

// orig zettai 0x0012a358, mugen-1 0x0012abd0, mugen-2 0x0012aa18, eigou-1 0x0012ad30, eigou-2 0x0012abd0; cluster 737
// Walks the circular link list headed at +0x78 (a link is a node's +0x88). For every node whose key (+0x94) equals key,
// or for every node when key is -1, sets the mask 2 in the node's word +0x90 when set is not 0 and clears it otherwise (mask 2 is bit 1 counted from 0).
// No result value (v0 is not written).
void Common_SetListedMask2ByKey(gptr<void> self, int32_t key, int32_t set)
{
    const uint32_t head = self.addr + 0x78u;
    uint32_t link = field<uint32_t>(self, 0x78);
    if (link == head)
        return;
    do
    {
        const gptr<void> node(link - 0x88u);
        if (key == -1 || field<int32_t>(node, 0x94) == key)
        {
            uint32_t v = field<uint32_t>(node, 0x90);
            if (set != 0)
                v |= 2u;
            else
                v &= 0xfffffffdu;
            field<uint32_t>(node, 0x90) = v;
        }
        link = at<uint32_t>(link);
    } while (link != head);
}

// orig zettai 0x0012a3b8, mugen-1 0x0012ac30, mugen-2 0x0012aa78, eigou-1 0x0012ad90, eigou-2 0x0012ac30; cluster 738
// Walks the same link list (sibling of Common_SetListedMask2ByKey) and stores value as the key (+0x94) of every node
// whose key equals key, or of every node when key is -1. Does nothing when value is -1. No result value.
void Common_SetListedKey(gptr<void> self, int32_t key, int32_t value)
{
    const uint32_t head = self.addr + 0x78u;
    uint32_t link = field<uint32_t>(self, 0x78);
    if (value == -1)
        return;
    if (link == head)
        return;
    do
    {
        const gptr<void> node(link - 0x88u);
        if (key == -1 || field<int32_t>(node, 0x94) == key)
            field<int32_t>(node, 0x94) = value;
        link = at<uint32_t>(link);
    } while (link != head);
}
GA2_END_DISC_NS
