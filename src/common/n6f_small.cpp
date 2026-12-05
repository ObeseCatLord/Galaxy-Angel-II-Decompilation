// Small functions with a divide-by-zero trap or an assert on a path the game never takes (N6, fast-path natives,
// group F): the recompiled original runs the declined call (ga2::decline before any effect).
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // MIPS `div` remainder (HI) as the recompiled code computes it for a nonzero divisor: INT32_MIN / -1 leaves HI = 0
    // (the host instruction would trap).
    inline int32_t remainder(int32_t dividend, int32_t divisor)
    {
        if (divisor == -1)
            return 0;
        return dividend % divisor;
    }
} // namespace

// orig zettai 0x00246cb0, mugen-1 0x002608b0, mugen-2 0x00248760, eigou-1 0x0026d5f0, eigou-2 0x00261920; cluster 5095
// Address of the tail slot of a ring: with count = word +8 (zero: nothing stored, returns 0 and leaves *out), head =
// word +4 and capacity = word +0xc, *out = word +0 + (head - count + capacity) % capacity (32-bit signed remainder).
// Returns the count. Descriptive name; the layout reading is the code's.
// Decline condition: count != 0 and capacity == 0 (the divisor trap `break 0, 7`; UNVERIFIED). Nothing is written
// before the test (the only store is the last instruction), so there is nothing to hoist.
int32_t Common_RingTailAddress(gptr<void> ring, gptr<int32_t> out)
{
    if (Ps2IsSpecialAddress(ring.addr) || Ps2IsSpecialAddress(ring.addr + 0xfu) || Ps2IsSpecialAddress(out.addr))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const int32_t count = field<int32_t>(ring, 0x8);
    if (count == 0)
        return count;
    const int32_t capacity = field<int32_t>(ring, 0xc);
    if (capacity == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    const int32_t dividend = static_cast<int32_t>(static_cast<uint32_t>(field<int32_t>(ring, 0x4)) - static_cast<uint32_t>(count) + static_cast<uint32_t>(capacity));
    const int32_t r = remainder(dividend, capacity);
    *out = static_cast<int32_t>(static_cast<uint32_t>(field<int32_t>(ring, 0x0)) + static_cast<uint32_t>(r));
    return count;
}

// orig zettai 0x00245780, mugen-1 0x0025f380, mugen-2 0x00247230, eigou-1 0x0026c0c0, eigou-2 0x002603f0; cluster 5067
// Advances the counters of a 0x28-entry fill-and-wrap buffer by n: while the flag word +0 is clear, the fill word +0x30
// takes min(0x28 - fill, n) of n (n shrinks by that; the flag is set once fill reaches 0x28); then +0x3c and +0x44 grow
// by the (remaining) n and +0x38 becomes (+0x38 + n) % +0x40 (signed remainder). Descriptive name.
// Decline condition: the divisor word +0x40 is zero (the trap `break 0, 7`; UNVERIFIED). Hoisting: the stores before the
// division are at +0 and +0x30, which cannot overlap the divisor at +0x40, so it is read at entry.
void Common_AdvanceFillWrap(gptr<void> obj, uint32_t n)
{
    if (Ps2IsSpecialAddress(obj.addr) || Ps2IsSpecialAddress(obj.addr + 0x47u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const int32_t divisor = field<int32_t>(obj, 0x40);
    if (divisor == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    if (field<int32_t>(obj, 0x0) == 0)
    {
        const uint32_t fill = field<uint32_t>(obj, 0x30);
        uint32_t take = 0x28u - fill;
        if (!(take < n))
            take = n;
        const uint32_t sum = fill + take;
        n = n - take;
        field<uint32_t>(obj, 0x30) = sum;
        if (!(sum < 0x28u))
            field<int32_t>(obj, 0x0) = 1;
    }
    const int32_t pos = field<int32_t>(obj, 0x38);
    const int32_t dividend = static_cast<int32_t>(static_cast<uint32_t>(pos) + n);
    const uint32_t w3c = field<uint32_t>(obj, 0x3c) + n;
    const uint32_t w44 = field<uint32_t>(obj, 0x44) + n;
    field<uint32_t>(obj, 0x3c) = w3c;
    field<uint32_t>(obj, 0x44) = w44;
    field<int32_t>(obj, 0x38) = remainder(dividend, divisor);
}

// orig zettai 0x0022faf8, mugen-1 0x00249550, mugen-2 0x002315a8, eigou-1 0x00256250, eigou-2 0x0024a5c0; cluster 4736
// AxlPlgGetPlugInTable (assert string of the program): stores the address of the plug-in table (data word at +4 after
// the returned word) through `out` and returns the word before the table (the plug-in count). Decline condition: out is
// null (the assert; UNVERIFIED). Nothing is written before the test. The store happens before the load, as in the original.
int32_t AxlPlgGetPlugInTable(gptr<uint32_t> out)
{
    if (out.addr == 0u || Ps2IsSpecialAddress(out.addr))
        ::ga2::decline("assert C05648 or pointer not RAM"); // UNVERIFIED: the assert (null), or not RAM
    *out = kData_PlugInTable_7fb788;
    return at<int32_t>(kData_PlugInTable_7fb788 - 4u);
}

// orig zettai 0x00246c70, mugen-1 0x00260870, mugen-2 0x00248720, eigou-1 0x0026d5b0, eigou-2 0x002618e0; cluster 5094
// Ring buffer push (the layout of Common_RingTailAddress: +4 head, +8 count, +0xc capacity): count += k and
// head = (head + k) % capacity (signed remainder) with k = min(n, capacity - count) (signed compare). Descriptive name.
// Decline condition: capacity == 0 (the divide trap `break 0, 7`; UNVERIFIED). Nothing is written before the test; all
// three words are read before the stores, as in the original (count first, then head).
void Common_RingAdvance(gptr<void> ring, int32_t n)
{
    if (Ps2IsSpecialAddress(ring.addr) || Ps2IsSpecialAddress(ring.addr + 0xfu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const int32_t capacity = field<int32_t>(ring, 0xc);
    if (capacity == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    int32_t count = field<int32_t>(ring, 0x8);
    int32_t head = field<int32_t>(ring, 0x4);
    int32_t k = static_cast<int32_t>(static_cast<uint32_t>(capacity) - static_cast<uint32_t>(count));
    if (n < k)
        k = n;
    head = static_cast<int32_t>(static_cast<uint32_t>(head) + static_cast<uint32_t>(k));
    count = static_cast<int32_t>(static_cast<uint32_t>(count) + static_cast<uint32_t>(k));
    field<int32_t>(ring, 0x8) = count;
    field<int32_t>(ring, 0x4) = remainder(head, capacity);
}

// orig zettai 0x002459c8, mugen-1 0x0025f5c8, mugen-2 0x00247478, eigou-1 0x0026c308, eigou-2 0x00260638; cluster 5070
// Splits a window of a ring buffer object into at most two spans (object words: +0x48 buffer, +0x4c capacity, +0x50
// read position): the first span starts at buffer + position, the second at the buffer start. With
// d = ((pos0 + capacity - position - 0x400) % capacity) rounded toward zero to a multiple of 0x400 (signed remainder, a
// negative one plus 0x3ff before the shift): when d <= capacity - position, *out1 = buffer + position, *len1 = d,
// *out2 = 0, *len2 = 0; otherwise *len1 = capacity - position, *out2 = buffer, *len2 = d - (capacity - position).
// Arguments: a0..a3 the four output words, t0 the object, t1 pos0. Descriptive name.
// Decline condition: capacity == 0 (the divide trap; UNVERIFIED), tested first, before any store. The stores to the
// output words can alias the object, so the second path rereads the object words exactly as the original does.
void Common_SplitRingWindow(gptr<int32_t> out1, gptr<int32_t> len1, gptr<int32_t> out2, gptr<int32_t> len2, gptr<void> obj, int32_t pos0)
{
    if (Ps2IsSpecialAddress(obj.addr) || Ps2IsSpecialAddress(obj.addr + 0x53u) || Ps2IsSpecialAddress(out1.addr) || Ps2IsSpecialAddress(len1.addr) ||
        Ps2IsSpecialAddress(out2.addr) || Ps2IsSpecialAddress(len2.addr))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const int32_t capacity = field<int32_t>(obj, 0x4c); // v1
    if (capacity == 0)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    const int32_t position = field<int32_t>(obj, 0x50); // t2
    const int32_t room = static_cast<int32_t>(static_cast<uint32_t>(capacity) - static_cast<uint32_t>(position)); // a1
    int32_t d = static_cast<int32_t>(static_cast<uint32_t>(pos0) + static_cast<uint32_t>(capacity) - static_cast<uint32_t>(position) - 0x400u);
    d = remainder(d, capacity);
    if (d < 0)
        d = static_cast<int32_t>(static_cast<uint32_t>(d) + 0x3ffu);
    d = static_cast<int32_t>(static_cast<uint32_t>(d >> 10) << 10);
    const int32_t buffer = field<int32_t>(obj, 0x48); // loaded before the stores (the branch's delay slot)
    if (!(room < d))
    {
        *out1 = static_cast<int32_t>(static_cast<uint32_t>(buffer) + static_cast<uint32_t>(position));
        *len1 = d;
        *out2 = 0;
        *len2 = 0;
        return;
    }
    *out1 = static_cast<int32_t>(static_cast<uint32_t>(buffer) + static_cast<uint32_t>(position));
    *len1 = static_cast<int32_t>(static_cast<uint32_t>(field<int32_t>(obj, 0x4c)) - static_cast<uint32_t>(field<int32_t>(obj, 0x50)));
    *out2 = field<int32_t>(obj, 0x48);
    const int32_t p = field<int32_t>(obj, 0x50);
    const int32_t c = field<int32_t>(obj, 0x4c);
    *len2 = static_cast<int32_t>(static_cast<uint32_t>(d) - (static_cast<uint32_t>(c) - static_cast<uint32_t>(p)));
}

// orig zettai 0x00102578, mugen-1 0x001025d8, mugen-2 0x00102600, eigou-1 0x001025d8, eigou-2 0x001025d8; cluster 29
// Bytes of the object's region (words +0x20 start, +0x24 size; the last 0x10 bytes are reserved) that remain after
// rounding up: end = start + size - 0x10, first = ((start + align + 0xf) / align) * align (unsigned division, 32-bit
// product); returns end - first when first < end (unsigned compare), else 0. Descriptive name.
// Decline condition: align == 0 (the divide trap; UNVERIFIED), the original's second instruction: nothing precedes it.
int32_t Common_RegionAlignedRemainder(gptr<void> obj, uint32_t align)
{
    if (Ps2IsSpecialAddress(obj.addr) || Ps2IsSpecialAddress(obj.addr + 0x27u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (align == 0u)
        ::ga2::decline("divide trap (break 7)"); // UNVERIFIED: the divide-by-zero trap
    const uint32_t start = field<uint32_t>(obj, 0x20);
    const uint32_t size = field<uint32_t>(obj, 0x24);
    const uint32_t end = start + size - 0x10u;
    const uint32_t first = ((start + align + 0xfu) / align) * align;
    return first < end ? static_cast<int32_t>(end - first) : 0;
}

GA2_END_DISC_NS
