// Three-list queue of the common library (N4, group B).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00117da8, mugen-1 0x00117ec0, mugen-2 0x00117e28, eigou-1 0x00117ec0, eigou-2 0x00117ec0; cluster 425
// Links an entry (`link`, the second and third words of an object that starts 4 bytes lower) into one of two circular
// lists of self (a sentinel's word 0 is the next entry, word 1 the previous): the one at +0x30 (sentinel self + 0x30,
// last-entry word at +0x34) or the one at +0x38 (sentinel self + 0x38, last-entry word at +0x3c).
//   - object word +0x14 set: at the front of the +0x30 list;
//   - else object word +0x18 set: at the end of the +0x38 list;
//   - else entry word +0xc clear: at the end of the +0x30 list;
//   - else by the float at link +8: -1.0 at the front of the +0x38 list, otherwise before the first entry of that list
//     whose float is not smaller or whose object word +0x18 is set, else at its end.
void Common_QueueInsert(gptr<void> self, gptr<void> link)
{
    const uint32_t a1 = link.addr;
    const uint32_t base = a1 - 4u;
    const uint32_t a2 = self.addr;
    uint32_t v0 = at<uint32_t>(base + 0x14u);
    uint32_t v1;
    uint32_t a0;
    if (v0 != 0u)
    {
        a0 = at<uint32_t>(a2 + 0x30u);
        v1 = a2 + 0x30u;
        goto front;
    }
    v0 = at<uint32_t>(base + 0x18u);
    if (v0 != 0u)
    {
        v1 = a2 + 0x38u;
        v0 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(a1) = v1;
        at<uint32_t>(a1 + 4u) = v0;
        v1 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(v1) = a1;
        at<uint32_t>(a2 + 0x3cu) = a1;
        return;
    }
    v0 = at<uint32_t>(a1 + 0xcu);
    if (v0 == 0u)
    {
        v0 = at<uint32_t>(a2 + 0x34u);
        v1 = a2 + 0x30u;
        at<uint32_t>(a1) = v1;
        at<uint32_t>(a1 + 4u) = v0;
        v1 = at<uint32_t>(a2 + 0x34u);
        at<uint32_t>(v1) = a1;
        at<uint32_t>(a2 + 0x34u) = a1;
        return;
    }
    {
        const float f1 = at<float>(a1 + 8u);
        const float f0 = ::ga2::floatFromBits(0xbf800000u);
        const uint32_t a3 = a2 + 0x38u;
        if (f1 == f0)
        {
            a0 = at<uint32_t>(a2 + 0x38u);
            v1 = a2 + 0x38u;
            goto front;
        }
        a0 = at<uint32_t>(a2 + 0x38u);
        while (a0 != a3)
        {
            const float g0 = at<float>(a0 + 8u);
            if (g0 <= f1)
                goto before;
            v0 = at<uint32_t>(a0 + 0x14u); // word +0x18 of the object that starts at a0 - 4
            if (v0 != 0u)
                goto before;
            a0 = at<uint32_t>(a0);
        }
        v1 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(a1) = a3;
        at<uint32_t>(a1 + 4u) = v1;
        v0 = at<uint32_t>(a2 + 0x3cu);
        at<uint32_t>(v0) = a1;
        at<uint32_t>(a2 + 0x3cu) = a1;
        return;
    }
before:
    v1 = at<uint32_t>(a0 + 4u);
    at<uint32_t>(a1) = a0;
    at<uint32_t>(a1 + 4u) = v1;
    v0 = at<uint32_t>(a0 + 4u);
    at<uint32_t>(v0) = a1;
    at<uint32_t>(a0 + 4u) = a1;
    return;
front:
    at<uint32_t>(a1 + 4u) = v1;
    at<uint32_t>(a1) = a0;
    v0 = at<uint32_t>(v1);
    at<uint32_t>(v0 + 4u) = a1;
    at<uint32_t>(v1) = a1;
}
GA2_END_DISC_NS
