// Wave t116, lib: qsort (C05649, SDK symbol database match; newlib's qsort.c: median-of-three partitioning with swapcode on
// long / char units, insertion sort below 7 elements and when a partition pass swapped nothing).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    using Reg = uint64_t;

    // The register-width operations of the listing (the 32-bit forms sign-extend their result).
    Reg sx(Reg v) { return static_cast<Reg>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(v)))); }
    Reg addu(Reg a, Reg b) { return sx(a + b); }
    Reg subu(Reg a, Reg b) { return sx(a - b); }
    Reg mult(Reg a, Reg b) { return sx(static_cast<uint32_t>(a) * static_cast<uint32_t>(b)); } // three-operand MULT: low word of LO
    Reg gpr(unsigned number) { return static_cast<Reg>(_mm_cvtsi128_si64(::ga2::gpr128(number))); }
    uint64_t &dword(Reg address) { return field<uint64_t>(gptr<void>(static_cast<uint32_t>(address)), 0); }
    uint8_t &byte(Reg address) { return field<uint8_t>(gptr<void>(static_cast<uint32_t>(address)), 0); }

    // The unit loops of swapcode: do { swap one unit; step both; } while (--i > 0), with the whole-register counter of DADDIU.
    void swapWords(Reg x, Reg y, int64_t count)
    {
        uint32_t px = static_cast<uint32_t>(x), py = static_cast<uint32_t>(y);
        do
        {
            const uint64_t t = dword(px);
            dword(px) = dword(py);
            dword(py) = t;
            px += 8u;
            py += 8u;
            --count;
        } while (count > 0);
    }
    void swapBytes(Reg x, Reg y, int64_t count)
    {
        uint32_t px = static_cast<uint32_t>(x), py = static_cast<uint32_t>(y);
        do
        {
            const uint8_t t = byte(px);
            byte(px) = byte(py);
            byte(py) = t;
            ++px;
            ++py;
            --count;
        } while (count > 0);
    }

    int64_t compare(Reg function, Reg x, Reg y)
    {
        return ::ga2::call<int64_t(uint64_t, uint64_t)>(static_cast<uint32_t>(function), x, y);
    }

    // median of three through the comparison function, in the order of the listing's compare calls
    Reg median3(Reg function, Reg x, Reg y, Reg z)
    {
        if (compare(function, x, y) >= 0)
        {
            if (compare(function, y, z) > 0)
                return y;
            return compare(function, x, z) < 0 ? x : z;
        }
        if (compare(function, y, z) < 0)
            return y;
        return compare(function, x, z) < 0 ? z : x;
    }

    // the unsigned 32-bit DIVU and the quotient MFLO gives (the divisor zero cannot be reached: see Libc_qsort)
    Reg quotient(Reg dividend, Reg divisor)
    {
        const uint32_t d = static_cast<uint32_t>(divisor);
        return sx(d == 0u ? 0xffffffffu : static_cast<uint32_t>(dividend) / d);
    }

    struct Swapper
    {
        uint32_t type; // 0: one long, 1: long units, 2: bytes (sp + 4)
        Reg size;      // es
        void operator()(Reg x, Reg y) const
        {
            if (type == 0u)
            {
                const uint64_t t = dword(x);
                dword(x) = dword(y);
                dword(y) = t;
            }
            else if (type < 2u)
                swapWords(x, y, static_cast<uint32_t>(static_cast<uint32_t>(size) >> 3));
            else
                swapBytes(x, y, static_cast<uint32_t>(size));
        }
        // vecswap's body for a range of r bytes
        void range(Reg x, Reg y, Reg r) const
        {
            if (type < 2u)
                swapWords(x, y, static_cast<uint32_t>(static_cast<uint32_t>(r) >> 3));
            else
                swapBytes(x, y, static_cast<uint32_t>(r));
        }
    };

    // Both insertion sorts of the listing (below 7 elements, and after a partition pass without a swap): for pm from a + es up to
    // a + n * es, move the element down while the one before it compares greater. Returns when the sort is done.
    void insertionSort(Reg a, Reg size, Reg function, int32_t n, const Swapper &swap)
    {
        Reg pm = addu(a, size);
        const Reg end = addu(mult(sx(static_cast<uint32_t>(n)), size), a);
        if (!(pm < end))
            return;
        Reg pl = pm;
        for (;;)
        {
            if (a < pl)
            {
                const Reg before = subu(pl, size);
                if (compare(function, before, pl) > 0)
                {
                    swap(pl, before);
                    pl = before;
                    continue;
                }
            }
            pm = addu(pm, size);
            if (!(pm < end))
                return;
            pl = pm;
        }
    }
}

// orig zettai 0x002676b8, mugen-1 0x002832c0, mugen-2 0x00269168, eigou-1 0x00290040, eigou-2 0x00284330; cluster C05649
// SDK symbol qsort(base, nmemb, size, compare): newlib's qsort.c as the listing compiles it. `base`, `size` and `compare` are
// whole registers (the swap type test (base | size) & 7, size != 8 and the size comparisons use all 64 bits; the element and
// range arithmetic is 32-bit with sign extension; the compare function is called through its low word, ga2::call<int64_t(...)>,
// and its whole v0 is tested); nmemb is a word (stored with SW). Swap type 0: one 8-byte word, 1: 8-byte units (size / 8 of
// them, at least one), 2: bytes. n < 7: insertion sort; else the pivot is the middle element (n > 7: the median of three, for
// n > 40 the ninther of three medians with d = (n / 8) * size), moved to the front; the partition scan counts swaps (a swap or an
// equal element swapped to an end sets swap_cnt); without a swap the insertion sort finishes; otherwise the equal runs at both ends are
// swapped to the middle (vecswap) and the left part is sorted by recursion (when it holds more than one element) and the right
// part by iteration. The two divisions by `size` are guarded by `break 0,7` in the original (divisor zero); they are reached only
// when size < the partition width, which cannot hold for size 0: every pointer stays at base (the strides are 0), so both widths are
// 0 and no division is made - the guards are never executed and are not translated. v0 is not meaningful. The frame is 0xc0 bytes:
// s0..s7 at +0x70.. +0xa8, fp at +0xb0, ra at +0xb8; the locals (n, swap type, swap_cnt, spills) and the quadword saves of t-registers around
// the compare calls live in C++ variables (dead stack that the compare function never reads).
void Libc_qsort(uint64_t base, uint32_t count, uint64_t size, uint64_t compareFunction)
{
    ::ga2::GuestFrame frame(0xc0u);
    for (unsigned n = 0; n < 8u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 0x70u + 8u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0xb0u, gpr(30));
    ::ga2::store<uint64_t>(frame.addr() + 0xb8u, gpr(31));
    Reg a = base;           // s6
    int32_t n = static_cast<int32_t>(count); // sp + 0
    const Reg es = size;    // s4
    const Reg fn = compareFunction;
    for (;;)
    {
        // the swap type (sp + 4) and swap_cnt (sp + 8)
        Swapper swap{(a & 7u) != 0u || (es & 7u) != 0u ? 2u : ((es ^ 8u) != 0u ? 1u : 0u), es};
        uint32_t swapCount = 0u;
        if (sx(static_cast<uint32_t>(n)) < 7u)
        {
            insertionSort(a, es, fn, n, swap);
            return;
        }
        const Reg nWide = sx(static_cast<uint32_t>(n));
        Reg pm = addu(mult(sx(static_cast<uint32_t>(n) >> 1), es), a);                      // s3
        if (nWide >= 8u)
        {
            Reg pl = a;                                                                     // s0
            const Reg lastIndex = sx(static_cast<uint32_t>(n) - 1u);                        // sp + 0x18
            Reg pn = addu(mult(lastIndex, es), a);                                          // s5
            if (!(nWide < 0x29u))
            {
                const Reg d = mult(sx(static_cast<uint32_t>(n) >> 3), es);                  // s7
                const Reg twoD = sx(static_cast<uint32_t>(d) << 1);                         // sp + 0x10
                pl = median3(fn, pl, addu(a, d), addu(twoD, a));
                pm = median3(fn, subu(pm, d), pm, addu(pm, d));
                pn = median3(fn, subu(pn, twoD), subu(pn, d), pn);
            }
            pm = median3(fn, pl, pm, pn);
        }
        swap(a, pm);
        Reg pb = addu(a, es);                                                               // s1
        Reg pa = pb;                                                                        // s5
        Reg pc = addu(mult(sx(static_cast<uint32_t>(n) - 1u), es), a);                      // s2
        Reg pd = pc;                                                                        // s3
        for (;;)
        {
            while (!(pc < pb))
            {
                const int64_t r = compare(fn, pb, a);
                if (r > 0)
                    break;
                if (r == 0)
                {
                    swapCount = 1u;
                    swap(pa, pb);
                    pa = addu(pa, es);
                }
                pb = addu(pb, es);
            }
            bool done = false;
            for (;;)
            {
                if (pc < pb)
                {
                    done = true;
                    break;
                }
                const int64_t r = compare(fn, pc, a);
                if (r < 0)
                    break;
                if (r == 0)
                {
                    swapCount = 1u;
                    swap(pc, pd);
                    pd = subu(pd, es);
                }
                pc = subu(pc, es);
            }
            if (done)
                break;
            swap(pb, pc);
            swapCount = 1u;
            pb = addu(pb, es);
            pc = subu(pc, es);
        }
        if (swapCount == 0u)
        {
            insertionSort(a, es, fn, n, swap);
            return;
        }
        // the equal elements at both ends go to the middle
        const Reg width = subu(pb, pa);                                                     // a3
        const Reg lowGap = subu(pa, a);
        Reg span = static_cast<int64_t>(lowGap) < static_cast<int64_t>(width) ? lowGap : width;
        const Reg end = addu(mult(sx(static_cast<uint32_t>(n)), es), a);                    // s5 (replaces pa)
        if (static_cast<int64_t>(span) > 0)
            swap.range(a, subu(pb, span), span);
        const Reg highWidth = subu(pd, pc);                                                 // s0
        const Reg room = subu(subu(end, pd), es);
        span = highWidth < room ? highWidth : room;
        if (static_cast<int64_t>(span) > 0)
            swap.range(pb, subu(end, span), span);
        if (es < width)
            Libc_qsort(a, static_cast<uint32_t>(quotient(width, es)), es, fn);
        if (!(es < highWidth))
            return;
        const Reg rest = quotient(highWidth, es);
        a = subu(end, highWidth);
        n = static_cast<int32_t>(static_cast<uint32_t>(rest));
    }
}

GA2_END_DISC_NS
