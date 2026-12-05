// Axl animation keyframe and frame helpers (N6, fast-path natives, group F). The originals reach the assert handler
// (C05648, then `break`: a guest breakpoint exception that fails the thread) on a broken invariant; those cases are
// declined (the recompiled original runs the call). Names from clusters.tsv name_hint (assert strings of the program).
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // Do the byte ranges [a, a+alen) and [b, b+blen) share a RAM byte (the cached, uncached and kseg0 views alias; the
    // distances are taken modulo the RAM size)?
    inline bool overlaps(uint32_t a, uint32_t alen, uint32_t b, uint32_t blen)
    {
        return ((a - b) & PS2_RAM_MASK) < blen || ((b - a) & PS2_RAM_MASK) < alen;
    }
    // A cheap float of a 16-bit time word as the original computes it: lhu, mtc1, cvt.s.w, div.s by 60.0.
    inline float seconds(uint32_t address) { return ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(at<uint16_t>(address))), 60.0f); }

    // _CalcChannelKey's evaluation without any write. false: the original would reach its assert (key type > 2 on the
    // interpolating path). The reads are those of the original, in its order; `lo`/`hi` collect nothing: the caller bounds them.
    bool evalChannelKey(float t, uint32_t chan, uint32_t keys, float &result)
    {
        const int32_t n = at<uint16_t>(chan + 2u); // a1 (re)loaded: the key count
        int32_t idx = 0;                           // t3
        if (n != 1)
        {
            if (t <= seconds(keys + 2u))
                idx = 0;
            else
            {
                int32_t t1 = 0;
                int32_t t0 = n - 1;
                if (seconds(keys + (static_cast<uint32_t>(n) << 4) - 0xeu) <= t)
                    idx = t0;
                else
                {
                    for (;;)
                    {
                        const int32_t mid = (t1 + t0) >> 1; // a3
                        idx = mid;
                        const float fm = seconds(keys + (static_cast<uint32_t>(mid) << 4) + 2u);
                        if (t < fm)
                            t0 = mid - 1;
                        else if (!(fm < t))
                            break; // equal (or unordered): the key itself
                        else
                            t1 = mid + 1;
                        if (t0 < t1)
                        {
                            idx = t1;
                            break;
                        }
                    }
                }
            }
        }
        const uint32_t cur = keys + (static_cast<uint32_t>(idx) << 4); // t2
        const float f4 = seconds(cur + 2u);
        if (idx == 0 && t <= f4)
        {
            result = at<float>(cur + 4u);
            return true;
        }
        if (idx == n - 1 && f4 <= t)
        {
            result = at<float>(cur + 4u);
            return true;
        }
        if (idx == 0)
        {
            result = at<float>(cur + 4u);
            return true;
        }
        const uint32_t prev = cur - 0x10u; // a3
        const uint32_t type = at<uint16_t>(cur);
        const float f3 = seconds(prev + 2u);
        const float f2 = f4 - f3;
        const float u = ::ga2::fdivS(t - f3, f2); // f12
        if (type == 1)
        {
            float f8 = at<float>(prev + 0xcu);
            float f7 = at<float>(cur + 8u);
            if (idx - 1 > 0)
                f8 = f8 * ::ga2::fdivS(f2, f4 - seconds(cur - 0x1eu));
            if (idx < n - 1)
                f7 = f7 * ::ga2::fdivS(f2, seconds(cur + 0x12u) - f3);
            const float u2 = u * u;
            const float u3 = u * u2;
            const float t3x = u2 * 3.0f;
            const float h1 = (u3 + u3) - t3x + 1.0f;       // 2u^3 - 3u^2 + 1
            const float h2 = u3 * -2.0f + t3x;             // -2u^3 + 3u^2
            const float h3 = (u3 - (u2 + u2)) + u;         // u^3 - 2u^2 + u
            const float h4 = u3 - u2;                      // u^3 - u^2
            result = h1 * at<float>(prev + 4u) + h2 * at<float>(cur + 4u) + h3 * f8 + h4 * f7;
            return true;
        }
        if (type >= 2)
        {
            if (type == 2)
            {
                result = at<float>(prev + 4u);
                return true;
            }
            return false; // UNVERIFIED: the assert (a key type above 2)
        }
        if (type == 0)
        {
            const float p = at<float>(prev + 4u);
            float d = at<float>(cur + 4u);
            d = d - p;
            d = d * u;
            result = p + d;
            return true;
        }
        return false;
    }
} // namespace

// orig zettai 0x0023bf78, mugen-1 0x002559f8, mugen-2 0x0023da28, eigou-1 0x002626f8, eigou-2 0x00256a68; cluster 4888
// _CalcChannelKey (assert string of the program, axl_anim.c line 0x6ef): evaluates an animation channel at time t
// (seconds). `chan` has the key count (u16 at +2); the keys are 16-byte records at `keys`: u16 interpolation type (0
// linear, 1 hermite, 2 step), u16 time in 1/60 s, float value at +4, tangent floats at +8 and +0xc. The key is found by
// binary search (before the first key or at/after the last: that key's value); *out is cleared first, then set.
// Decline condition: the interpolating path meets a key type above 2 (the assert; UNVERIFIED). Hoisting: the original
// stores 0 to *out first, then reads; the native evaluates everything read-only and writes at the end. Its writes
// (*out) could change what it reads, so it also declines when *out overlaps any byte the evaluation can read (the
// count word and the keys from key[-4] to key[count + 4]), or when any of those addresses is not RAM (scratchpad or hardware).
void _CalcChannelKey(gptr<float> out, gptr<void> chan, gptr<void> keys, float t)
{
    if (Ps2IsSpecialAddress(out.addr) || Ps2IsSpecialAddress(out.addr + 3u) || Ps2IsSpecialAddress(chan.addr + 2u) || Ps2IsSpecialAddress(keys.addr))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const uint32_t n = at<uint16_t>(chan.addr + 2u);
    const uint32_t lo = keys.addr - 0x40u, len = (n << 4) + 0x80u;
    if (Ps2IsSpecialAddress(lo) || Ps2IsSpecialAddress(lo + len))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (overlaps(out.addr, 4u, chan.addr + 2u, 2u) || overlaps(out.addr, 4u, lo, len))
        ::ga2::decline("write aliases a hoisted read"); // UNVERIFIED: the clearing store could change what the original reads
    float result;
    if (!evalChannelKey(t, chan.addr, keys.addr, result))
        ::ga2::decline("assert C05648"); // UNVERIFIED: the assert
    *out = 0.0f;
    *out = result;
}

// orig zettai 0x00242630, mugen-1 0x0025c230, mugen-2 0x002440e0, eigou-1 0x00268f30, eigou-2 0x0025d2a0; cluster 4995
// Computes the world matrices of a frame table (the assert string in it is "pFrame != NULL", axl_clump.h line 0x225; the
// name hint AxlFrameGetWorld belongs to the inlined accessor): the table header is at a0 + the word at kData_FrameTableOffset
// (zettai 0x2cf90c); word +0 is the entry array, word +4 the count; each 0x90-byte entry holds a frame pointer at +4, a
// local matrix at +0x10 and receives the world matrix at +0x50 = sceVu0MulMatrix(parent frame matrix at frame + 0x70,
// local matrix). Returns 1.
// Decline condition: some entry has a null frame pointer (the assert; UNVERIFIED). Hoisting: the original asserts inside
// the loop after earlier entries were multiplied; the native tests the +4 word of every entry first. The multiplications
// write [entry + 0x50 - 15, entry + 0x90) (the matrix quads are stored at address & ~15), which cannot reach any entry's
// +4 word (entries are 0x90 apart); it also declines if the entry array overlaps the header words (the count is re-read
// each iteration), if the array does not fit in RAM, or on a non-RAM address.
int32_t Axl_ComputeFrameWorldMatrices(gptr<void> base)
{
    const uint32_t header = base.addr + at<uint32_t>(kData_FrameTableOffset_2cf90c);
    if (Ps2IsSpecialAddress(header) || Ps2IsSpecialAddress(header + 7u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const uint32_t array = at<uint32_t>(header);
    const uint32_t count = at<uint32_t>(header + 4u);
    if (count == 0u)
        return 1;
    const uint64_t total = static_cast<uint64_t>(count) * 0x90u;
    if (total >= 0x2000000u || Ps2IsSpecialAddress(array) || Ps2IsSpecialAddress(array + static_cast<uint32_t>(total)))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (overlaps(header, 8u, array, static_cast<uint32_t>(total)))
        ::ga2::decline("write aliases a hoisted read"); // UNVERIFIED: the products could change the count
    uint32_t entry = array;
    for (uint32_t i = 0; i < count; ++i, entry += 0x90u)
        if (at<uint32_t>(entry + 4u) == 0u)
            ::ga2::decline("assert C05648"); // UNVERIFIED: the assert (pFrame != NULL)
    entry = array;
    for (uint32_t i = 0; i < count; ++i, entry += 0x90u)
        sceVu0MulMatrix(gptr<float>(entry + 0x50u), gptr<float>(at<uint32_t>(entry + 4u) + 0x70u), gptr<float>(entry + 0x10u));
    return 1;
}

GA2_END_DISC_NS
