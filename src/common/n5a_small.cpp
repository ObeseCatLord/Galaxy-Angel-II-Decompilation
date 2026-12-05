// Small leaf functions of unknown owner (N5, group a): a tick conversion with folded constants, an interpolation helper
// and its caller, two list helpers, a few field accessors and counters. Nothing in the program names them; the names say
// what the code does and members are named by offset only.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    // the original converts a count of 2^63 or more as (x & 1 | x >> 1) and doubles the float
    float countToFloat(uint64_t ticks)
    {
        if (static_cast<int64_t>(ticks) < 0)
        {
            const float h = Libgcc_floatdisf((ticks & 1) | (ticks >> 1));
            return h + h;
        }
        return Libgcc_floatdisf(ticks);
    }
}

// orig zettai 0x002230c0, mugen-1 0x0023cb18, mugen-2 0x00224b70, eigou-1 0x00249818, eigou-2 0x0023db88; cluster 4560
// The tick conversion of Timer_ConvertTicks with the scale folded into constants by the compiler: mode 0 ticks * 6.78e-9
// (1 / 147456000), mode 1 ticks * 1.085e-7 (x16), mode 2 ticks * 1.736e-6 (x256), mode 3 ticks * (1 / (float)scale word at
// kData_TickScaleInt); any other mode 0.0. The constants are the bit patterns 0x31e90452, 0x33e90452, 0x35e90452.
float Timer_ConvertTicksFolded(uint64_t ticks, uint64_t mode)
{
    if (mode == 1)
    {
        const float f = countToFloat(ticks);
        return f * floatFromBits(0x33e90452u);
    }
    if (mode == 0)
    {
        const float f = countToFloat(ticks);
        return f * floatFromBits(0x31e90452u);
    }
    if (mode == 2)
    {
        const float f = countToFloat(ticks);
        return f * floatFromBits(0x35e90452u);
    }
    if (mode == 3)
    {
        const float f = countToFloat(ticks);
        const float one = floatFromBits(0x3f800000u);
        const float scale = static_cast<float>(at<int32_t>(kData_TickScaleInt));
        return f * ::ga2::fdivS(one, scale);
    }
    return 0.0f;
}

// orig zettai 0x00214ad8, mugen-1 0x0022e308, mugen-2 0x00216588, eigou-1 0x0023b008, eigou-2 0x0022f378; cluster 4351
// Scales a position in 0..0x7fff by `scale / 4096`, mirrored about 0x4000: for x >= 0x4000 the result is
// 0x7fff - ((0x7fff - x) * scale / 4096), else x * scale / 4096 (the 32-bit product is rounded toward zero by adding 0xfff
// to a negative one before the arithmetic shift).
int32_t Common_ScaleMirrored15(int32_t scale, int32_t x)
{
    int32_t v = x;
    bool mirrored = false;
    if (!(v < 0x4000))
    {
        mirrored = true;
        v = 0x7fff - v;
    }
    int32_t p = static_cast<int32_t>(static_cast<uint32_t>(v) * static_cast<uint32_t>(scale));
    if (p < 0)
        p = static_cast<int32_t>(static_cast<uint32_t>(p) + 0xfffu);
    int32_t r = p >> 12;
    if (mirrored)
        r = 0x7fff - r;
    return r;
}

// orig zettai 0x00214a10, mugen-1 0x0022e240, mugen-2 0x002164c0, eigou-1 0x0023af40, eigou-2 0x0022f2b0; cluster 4350
// Stores the pair (a, b) at index idx of two int16 tables (kData_PairTab190 / kData_PairTab1F0) and publishes the two
// output words kData_PairOut0 / kData_PairOut1: the pair itself when the word table kData_PairTab250[idx] is 0, else both
// scaled by Common_ScaleMirrored15 with the int16 factors at kData_PairTab3D0 / kData_PairTab3D8 indexed by the high half of
// that word minus 1.
void Common_StorePairScaled(int32_t idx, int16_t a, int16_t b)
{
    const uint32_t i = static_cast<uint32_t>(idx);
    const int32_t sel = at<int32_t>(kData_PairTab250 + (i << 2));
    const int32_t a3 = a;
    const int32_t a2 = b;
    const uint32_t s0 = static_cast<uint32_t>((sel >> 16) - 1) << 1;
    at<int16_t>(kData_PairTab190 + (i << 1)) = a;
    at<int16_t>(kData_PairTab1F0 + (i << 1)) = b;
    if (sel == 0)
    {
        at<int32_t>(kData_PairOut0) = a3;
        at<int32_t>(kData_PairOut1) = a2;
        return;
    }
    const int32_t r0 = Common_ScaleMirrored15(at<int16_t>(kData_PairTab3D0 + s0), a3);
    at<int32_t>(kData_PairOut0) = r0;
    const int32_t r1 = Common_ScaleMirrored15(at<int16_t>(kData_PairTab3D8 + s0), at<int16_t>(kData_PairTab1F0 + (i << 1)));
    at<int32_t>(kData_PairOut1) = r1;
}

// orig zettai 0x00221880, mugen-1 0x0023b2d8, mugen-2 0x00223330, eigou-1 0x00247fd8, eigou-2 0x0023c348; cluster 4533
// Returns the pointer stored at *slot, or 0 when it equals list + 0x10 (the list head sentinel that Common_ListNodeAt uses).
gptr<void> Common_ListNextOrNull(gptr<void> list, gptr<gptr<void>> slot)
{
    const gptr<void> v = *slot;
    if (v.addr == list.addr + 0x10u)
        return gptr<void>(0);
    return v;
}

// orig zettai 0x002217d8, mugen-1 0x0023b230, mugen-2 0x00223288, eigou-1 0x00247f30, eigou-2 0x0023c2a0; cluster 4532
// Node number `index` of a circular doubly linked list: the list block has its sentinel node at +0x10 (next at +0, previous
// at +4) and the element count at +0x18. An index at or beyond the count gives 0; up to half the count the nodes are
// followed from the front, beyond it from the back (count - index - 1 steps); 0 also if the walk returns to the sentinel.
gptr<void> Common_ListNodeAt(gptr<void> list, uint32_t index)
{
    const uint32_t count = field<uint32_t>(list, 0x18);
    if (!(index < count))
        return gptr<void>(0);
    const uint32_t sentinel = list.addr + 0x10u;
    if (!(count >> 1 < index))
    {
        uint32_t node = ::ga2::load<uint32_t>(sentinel);
        if (node == sentinel)
            return gptr<void>(0);
        uint32_t n = 0;
        for (;;)
        {
            if (n == index)
                return gptr<void>(node);
            node = ::ga2::load<uint32_t>(node);
            n = n + 1;
            if (node == sentinel)
                break;
        }
        return gptr<void>(0);
    }
    uint32_t node = field<uint32_t>(list, 0x14);
    const uint32_t steps = (count - index) - 1u;
    if (node == sentinel)
        return gptr<void>(0);
    uint32_t n = 0;
    for (;;)
    {
        if (n == steps)
            return gptr<void>(node);
        node = ::ga2::load<uint32_t>(node + 4u);
        n = n + 1;
        if (node == sentinel)
            break;
    }
    return gptr<void>(0);
}

// orig zettai 0x00220988, mugen-1 0x0023a3a8, mugen-2 0x00222438, eigou-1 0x002470a8, eigou-2 0x0023b418; cluster 4508
// Fills the 0x14 byte record `out` from the entry `self`: state word +0x30 equal to 2 gives 0 (nothing written); state 0 or
// a negative +0x5c (with state not 0 -> 0) gives the "empty" record (out[0] = -1, +4 = 0xffff, +6 = 0, +0xc = +0x10 = 0);
// else out[0] = self[+0x20], +4/+6 = the halfwords at self +0x5c/+0x60, +0xc/+0x10 = self[+0xc]/[+0x1c] minus self[+4].
// Both fill the halfwords +8/+0xa from self +0x6c/+0x70 and return 1.
int32_t Common_GetEntryRecord(gptr<void> self, gptr<void> out)
{
    const int32_t state = field<int32_t>(self, 0x30);
    if (state == 2)
        return 0;
    bool empty;
    if (field<int32_t>(self, 0x5c) < 0)
    {
        if (state != 0)
            return 0;
        empty = true;
    }
    else
        empty = (state == 0);
    if (empty)
    {
        field<int32_t>(out, 0xc) = 0;
        field<int32_t>(out, 0x10) = 0;
        field<uint16_t>(out, 6) = 0;
        field<uint16_t>(out, 4) = 0xffffu;
        field<int32_t>(out, 0) = -1;
    }
    else
    {
        const int32_t base = field<int32_t>(self, 4);
        field<int32_t>(out, 0) = field<int32_t>(self, 0x20);
        const int32_t e1 = field<int32_t>(self, 0xc);
        const int32_t e2 = field<int32_t>(self, 0x1c);
        const uint16_t h0 = field<uint16_t>(self, 0x5c);
        const uint16_t h1 = field<uint16_t>(self, 0x60);
        field<uint16_t>(out, 4) = h0;
        field<uint16_t>(out, 6) = h1;
        field<int32_t>(out, 0xc) = static_cast<int32_t>(static_cast<uint32_t>(e1) - static_cast<uint32_t>(base));
        field<int32_t>(out, 0x10) = static_cast<int32_t>(static_cast<uint32_t>(e2) - static_cast<uint32_t>(base));
    }
    const uint16_t g0 = field<uint16_t>(self, 0x70);
    const uint16_t g1 = field<uint16_t>(self, 0x6c);
    field<uint16_t>(out, 0xa) = g0;
    field<uint16_t>(out, 8) = g1;
    return 1;
}

// orig zettai 0x002460e8, mugen-1 0x0025fce8, mugen-2 0x00247b98, eigou-1 0x0026ca28, eigou-2 0x00260d58; cluster 5076
// Offset of `addr` from the block base (word +0) in 1 KiB units, or 0 when addr equals ((self[+8] * 16 + self[+4] + 16) &
// 0x0fffffff), the end the block computes from its two fields.
uint32_t Common_OffsetInKiB(gptr<void> self, uint32_t addr)
{
    const uint32_t end = ((field<uint32_t>(self, 8) << 4) + field<uint32_t>(self, 4) + 0x10u) & 0x0fffffffu;
    if (addr == end)
        return 0;
    return (addr - field<uint32_t>(self, 0)) >> 10;
}

// orig zettai 0x0021a850, mugen-1 0x00234080, mugen-2 0x0021c300, eigou-1 0x00240d80, eigou-2 0x002350f0; cluster 4447
// Stores a and b at +0x94 / +0x98 of self and clears +0x9c.
void Common_SetFields94(gptr<void> self, uint32_t a, uint32_t b)
{
    field<uint32_t>(self, 0x94) = a;
    field<uint32_t>(self, 0x98) = b;
    field<uint32_t>(self, 0x9c) = 0;
}

// orig zettai 0x00213dc0, mugen-1 0x0022d5f0, mugen-2 0x00215870, eigou-1 0x0023a2f0, eigou-2 0x0022e660; cluster 4331
// Copies six global words (kData_Words6 + 0, 4, 8, 0xc, 0x10, 0x14) to dst +0, +4, +8, +0xc, +0x10, +0x14 (the words at +0xc
// first load and the byte of it is the return value, as the original leaves it in v0).
uint8_t Common_CopyWords6(gptr<void> dst)
{
    field<uint32_t>(dst, 0) = at<uint32_t>(kData_Words6);
    const uint32_t w3 = at<uint32_t>(kData_Words6 + 0xc);
    field<uint32_t>(dst, 4) = at<uint32_t>(kData_Words6 + 4);
    const uint8_t b3 = at<uint8_t>(kData_Words6 + 0xc);
    field<uint32_t>(dst, 8) = at<uint32_t>(kData_Words6 + 8);
    field<uint32_t>(dst, 0x10) = at<uint32_t>(kData_Words6 + 0x10);
    field<uint32_t>(dst, 0xc) = w3;
    field<uint32_t>(dst, 0x14) = at<uint32_t>(kData_Words6 + 0x14);
    return b3;
}

// orig zettai 0x00216738, mugen-1 0x0022ff68, mugen-2 0x002181e8, eigou-1 0x0023cc68, eigou-2 0x00230fd8; cluster 4386
// Increments the byte counter at kData_Counter8 (wraps at 256); returns the value before the increment (v0 keeps the load).
uint8_t Common_IncrementCounter8()
{
    const uint8_t old = at<uint8_t>(kData_Counter8);
    at<uint8_t>(kData_Counter8) = static_cast<uint8_t>(old + 1);
    return old;
}

// orig zettai 0x0027dee8, mugen-1 0x00299a48, mugen-2 0x0027f9a8, eigou-1 0x002a67c8, eigou-2 0x0029aac8; cluster 6083
// Advances the 32-bit serial counter at kData_Serial16 (back to 1 after 0xffff) and writes `tag` and the counter's low half
// to out[0] / out[1] (16-bit each).
void Common_StampSerial16(gptr<uint16_t> out, uint16_t tag)
{
    uint32_t v = at<uint32_t>(kData_Serial16) + 1u;
    at<uint32_t>(kData_Serial16) = v;
    if (0xffffu < v)
    {
        v = 1;
        at<uint32_t>(kData_Serial16) = v;
    }
    const uint16_t low = at<uint16_t>(kData_Serial16);
    out[0] = tag;
    out[1] = low;
}

// orig zettai 0x00219f40, mugen-1 0x00233770, mugen-2 0x0021b9f0, eigou-1 0x00240470, eigou-2 0x002347e0; cluster 4434
// A two-bit mask of two global words: bit 0 set when kData_Flag1CC is not negative, bit 1 set when kData_Flag1D0 is not
// negative (the pair lies at +0x1cc / +0x1d0 of the block at 0x7f6400 on zettai).
int32_t Common_NonNegativeMask2()
{
    const int32_t a = at<int32_t>(kData_Flag1CC);
    const int32_t b = at<int32_t>(kData_Flag1D0);
    int32_t r = (a < 0) ? 0 : 1;
    if (!(b < 0))
        r = r | 2;
    return r;
}

// orig zettai 0x00291340, mugen-1 0x002ad7f0, mugen-2 0x00292e50, eigou-1 0x002bb838, eigou-2 0x002ae870; cluster 6524
// Binary search in an array of 0x2c byte elements [first, last) ordered by their first int32: the first element whose int
// is not less than *key (last when none). Same algorithm as the usual lower bound over a range.
gptr<void> Common_LowerBound44(gptr<void> first, gptr<void> last, gptr<int32_t> key)
{
    uint32_t cur = first.addr;
    int32_t span = static_cast<int32_t>(last.addr - first.addr) >> 2;
    span = static_cast<int32_t>(static_cast<uint32_t>(span) * 0xba2e8ba3u); // divide by 11 (the element size in words)
    int32_t n = span;
    if (n > 0)
    {
        const int32_t k = *key;
        do
        {
            const int32_t half = n >> 1;
            const int32_t rest = n - half;
            const uint32_t mid = cur + static_cast<uint32_t>(half) * 0x2cu;
            int32_t next;
            if (::ga2::load<int32_t>(mid) < k)
            {
                next = rest - 1;
                cur = mid + 0x2cu;
            }
            else
                next = half;
            n = next;
        } while (n > 0);
    }
    return gptr<void>(cur);
}
GA2_END_DISC_NS
