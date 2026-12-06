// Functions of the common library (wave t17) that walk begin/end pairs and pointer tables: the reset of two element ranges
// (the compiler removed the per-element destructor calls, so only the arithmetic walk is left) and the relocation of a loaded
// image's pointer tables. Names are descriptive; members are named by offset only.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t17.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The original's empty element loop: from begin + stride it steps by `stride` until the value equals `end` (all in 32-bit
    // registers; there is no memory access in it). Nothing happens when begin == end. It does not terminate when `end` is not
    // reachable (as in the original).
    void walkRange(uint32_t begin, uint32_t end, uint32_t stride)
    {
        if (begin == end)
            return;
        uint32_t cursor = begin + stride;
        while (cursor != end)
            cursor = cursor + stride;
    }

    // Both resets: [self+0x84, self+0x88) of `stride1`-byte elements, then [self+0x94, self+0x98) of 8-byte elements; each end
    // pointer is set back to its begin pointer, and the byte at +0 is cleared.
    void resetRanges(gptr<void> self, uint32_t stride1)
    {
        const uint32_t begin1 = field<uint32_t>(self, 0x84);
        const uint32_t end1 = field<uint32_t>(self, 0x88);
        walkRange(begin1, end1, stride1);
        field<uint32_t>(self, 0x88) = end1 - (end1 - begin1);
        const uint32_t end2 = field<uint32_t>(self, 0x98);
        const uint32_t begin2 = field<uint32_t>(self, 0x94);
        walkRange(begin2, end2, 8u);
        field<uint32_t>(self, 0x98) = end2 - (end2 - begin2);
        field<uint8_t>(self, 0) = 0;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00133a88, eigou-1 0x00133be8, eigou-2 0x00133a88; cluster C00928
// Sets the end pointer +0x88 back to the begin pointer +0x84 (after walking the range in 0x14-byte steps) and +0x98 back to
// +0x94 (8-byte steps), then clears the byte at +0. (Not on zettai and mugen-2; their function is C06718.)
void Common_ResetRanges84And94Elem14(gptr<void> self)
{
    resetRanges(self, 0x14u);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00133098, mugen-2 0x00133758; cluster C06718
// The same with 0x10-byte steps for the first range. (Only on zettai and mugen-2.)
void Common_ResetRanges84And94Elem10(gptr<void> self)
{
    resetRanges(self, 0x10u);
}
#endif

// orig zettai 0x0010abe8, mugen-1 0x0010ac48, mugen-2 0x0010ac68, eigou-1 0x0010ac48, eigou-2 0x0010ac48; cluster C00181
// Relocates a loaded image (`base` = the word at kData_Block_2b650c + 0). Copies the image's word +0x14 to block +8 and sets
// block +4 = base + word +0xc. With bias = base + word +0x20: the `word +8` entries of 0x20 bytes starting at base + word +4
// get their word +0 raised by bias; then the `word +0x10` entries of 0x18 bytes starting at block +4 get +4 raised by bias and,
// when their word +0 is 0, +8 as well (the count word +0x10 is read again only after such an entry). Then with
// table = base + word +0x18: block +0x10 = the table's first word (a count) and, when it is 0, block +0xc = 0; otherwise
// block +0xc = table + 4 and for each index below the count (re-read every time) the table's pointer slot is raised by
// `table` and the two words +0 and +4 of the record it points to are raised by bias.
void Common_RelocateImage()
{
    const uint32_t block = kData_Block_2b650c;
    const uint32_t a1 = at<uint32_t>(block);
    at<uint32_t>(block + 8u) = field<uint32_t>(gptr<void>(a1), 0x14);
    at<uint32_t>(block + 4u) = a1 + field<uint32_t>(gptr<void>(a1), 0xc);
    uint32_t t0 = 0u;
    const uint32_t t1 = a1 + field<uint32_t>(gptr<void>(a1), 0x20);
    const uint32_t first = a1 + field<uint32_t>(gptr<void>(a1), 0x4);
    const uint32_t count1 = field<uint32_t>(gptr<void>(a1), 0x8);
    if (count1 != 0u)
    {
        uint32_t a0 = first;
        uint32_t more;
        do
        {
            const uint32_t v0 = at<uint32_t>(a0);
            t0 = t0 + 1u;
            more = t0 < count1 ? 1u : 0u;
            at<uint32_t>(a0) = v0 + t1;
            a0 = a0 + 0x20u;
        } while (more != 0u);
    }
    uint32_t a2 = field<uint32_t>(gptr<void>(a1), 0x10);
    t0 = 0u;
    uint32_t a0 = at<uint32_t>(block + 4u);
    if (a2 != 0u)
    {
        do
        {
            const uint32_t v1 = at<uint32_t>(a0);
            at<uint32_t>(a0 + 4u) = at<uint32_t>(a0 + 4u) + t1;
            if (v1 == 0u)
            {
                at<uint32_t>(a0 + 8u) = at<uint32_t>(a0 + 8u) + t1;
                a2 = field<uint32_t>(gptr<void>(a1), 0x10); // reloaded only on this path
            }
            t0 = t0 + 1u;
            a0 = a0 + 0x18u;
        } while (t0 < a2);
    }
    const uint32_t t2 = a1 + field<uint32_t>(gptr<void>(a1), 0x18);
    const uint32_t count2 = at<uint32_t>(t2);
    at<uint32_t>(block + 0x10u) = count2;
    if (count2 == 0u)
    {
        at<uint32_t>(block + 0xcu) = 0u;
        return;
    }
    at<uint32_t>(block + 0xcu) = t2 + 4u;
    t0 = 0u;
    do
    {
        const uint32_t index4 = t0 << 2;
        const uint32_t slot = at<uint32_t>(block + 0xcu) + index4;
        t0 = t0 + 1u;
        at<uint32_t>(slot) = at<uint32_t>(slot) + t2;
        const uint32_t a1r = at<uint32_t>(block + 0xcu);
        const uint32_t a3 = at<uint32_t>(block + 0x10u);
        const uint32_t a0r = at<uint32_t>(index4 + a1r);
        const uint32_t more = t0 < a3 ? 1u : 0u;
        const uint32_t v0 = at<uint32_t>(a0r);
        const uint32_t v1 = at<uint32_t>(a0r + 4u);
        at<uint32_t>(a0r) = v0 + t1;
        at<uint32_t>(a0r + 4u) = v1 + t1;
        if (more == 0u)
            break;
    } while (true);
}
GA2_END_DISC_NS
