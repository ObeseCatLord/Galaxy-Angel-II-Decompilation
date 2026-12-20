// t136: the median-cut colour quantiser of common/qcol.c (C00979); neighbours C00978 (box statistics), C00980 / C00981
// (palette mapping).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t136.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    uint32_t lw(uint32_t a) { return at<uint32_t>(a); }
    void sw(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }
    uint32_t lbu(uint32_t a) { return at<uint8_t>(a); }
    void sb(uint32_t a, uint32_t v) { at<uint8_t>(a) = static_cast<uint8_t>(v); }
    // MULT with three operands: LO (and rd) take the low word, HI the high word of the signed product
    void setHiLo(const T37Entry &g, int32_t a, int32_t b)
    {
        if (!g)
            return;
        const int64_t product = static_cast<int64_t>(a) * static_cast<int64_t>(b);
        g.ctx()->lo = sext(static_cast<uint32_t>(product));
        g.ctx()->hi = sext(static_cast<uint32_t>(static_cast<uint64_t>(product) >> 32));
    }
}

// orig zettai 0x00138e88, mugen-1 0x00139a00, mugen-2 0x001396b0, eigou-1 0x00139b60, eigou-2 0x0013a718; cluster C00979
// Descriptive name (source file string common/qcol.c, in the gap range qcol_to_scene_omake). Median-cut quantiser: reduces the
// distinct colours of `count` pixels at `src` (mode 0: words, mode 1: packed R, G, B bytes; the whole register is compared, any
// other mode ends the function with 0) to at most `maxColours` palette entries, written as words to `out` (256 words are cleared
// first) sorted by C00985 (luma 0xbad / 0x16ea / 0x479 times R / G / B, then alpha). `work` is the scratch block (0xf000 bytes
// plus 16 per pixel; the whole register is tested, zero means allocate it with C00022 and release it with C00024 at the end).
// C00976 / C00977 index the pixels into a table of 16-byte entries (global pointer and count): +0 colour bytes R, G, B, A,
// +4 weight, +0xc group. With maxColours at or above the entry count the entries are the palette (zero filled to 256 words,
// returns the entry count). Otherwise boxes of 0xa0 bytes (C00978 layout, at work + 16 * count + 0x4000) are split
// maxColours - 1 times: the non-empty box with the largest (high - low) * weight over its four channels (first one on ties)
// is cut at the weighted average of its widest channel (first one on ties): entries with a larger value move to the new box
// (group = its index), the bounds are adjusted and C00978 recomputes both boxes. The palette word of box i is the low bytes
// of its four averages. The return value is the whole register of the final entry count (maxColours in the cut case).
// Frame 0x50 (s0..s7, fp and ra are saved at +0..+0x48 by the original).
uint64_t Common_QuantizeColours_C00979(gptr<void> out, gptr<const void> src, int64_t mode, int32_t count, int64_t maxColours,
                                       uint64_t work)
{
    T37Entry g(kAddr_Common_QuantizeColours_C00979, 0x50);
    const uint32_t kTable = kData_Word_C00979_table, kCount = kData_Word_C00979_count;
    uint64_t s2 = 0;            // the result
    uint32_t s7 = 0;            // the block allocated here
    uint32_t s0 = static_cast<uint32_t>(work);
    uint32_t s3 = 0;
    bool valid = true;

    if (work == 0u)
    {
        const uint32_t size = static_cast<uint32_t>(count) * 16u + 0xF000u; // a1 = 0xf000 + (s1 << 4)
        if (g)
        {
            g.w(A0, kData_Heap_C00979);
            g.w(A1, size);
            g.w(A2, 0x10u);
            g.w(A3, kData_Str_C00979_name);
            g.w(T0, kData_Str_C00979_file);
            g.w(T1, 0x268u);
        }
        const uint64_t ep = g.begin(0x78u, kAddr_C00022, 0x80u);
        const gptr<void> block = C00022(gptr<void>(kData_Heap_C00979), sext(size), 0x10u,
                                        gptr<const char>(kData_Str_C00979_name), gptr<const char>(kData_Str_C00979_file),
                                        0x268u);
        if (!g.resume(ep))
            return 0;
        s7 = block.addr;
        s0 = s7;
    }
    if (mode == 0)
    {
        if (g)
        {
            g.w(A0, src.addr);
            g.w(A1, static_cast<uint32_t>(count));
            g.w(A2, s0);
        }
        const uint64_t ep = g.begin(0x98u, kAddr_C00976, 0xa0u);
        (void)C00976(gptr<const uint32_t>(src.addr), count, gptr<void>(s0));
        if (!g.resume(ep))
            return 0;
    }
    else if (mode == 1)
    {
        if (g)
        {
            g.w(A0, src.addr);
            g.w(A1, static_cast<uint32_t>(count));
            g.w(A2, s0);
        }
        const uint64_t ep = g.begin(0xb4u, kAddr_C00977, 0xbcu);
        (void)C00977(gptr<const uint8_t>(src.addr), count, gptr<void>(s0));
        if (!g.resume(ep))
            return 0;
    }
    else
        valid = false;

    if (valid)
    {
        const int32_t entries = static_cast<int32_t>(lw(kCount));                               // a2
        s0 = s0 + (static_cast<uint32_t>(count) << 4) + 0x4000u;                                // the boxes
        s3 = 0xA000u + s0;                                                                     // the palette words
        if (!(maxColours < static_cast<int64_t>(entries)))
        {
            // few entries: the palette is the entry table
            if (entries > 0)
            {
                const uint32_t table = lw(kTable);
                for (int32_t i = 0; i != entries; ++i)
                    sw(s3 + static_cast<uint32_t>(i) * 4u, lw(table + static_cast<uint32_t>(i) * 16u));
            }
            s2 = sext(static_cast<uint32_t>(entries));
            if (entries < 0x100)
            {
                uint32_t p = s3 + (static_cast<uint32_t>(entries) << 2);
                int32_t i = entries;
                do
                {
                    ++i;
                    sw(p, 0u);
                    p += 4u;
                } while (i < 0x100);
            }
        }
        else
        {
            if (g)
            {
                g.w(A0, s0);
                g.w(A1, 0u);
                g.w(A2, 0xA0u);
            }
            uint64_t ep = g.begin(0x164u, kAddr_Libc_memset, 0x16cu);
            Libc_memset(gptr<void>(s0), 0, 0xA0u);
            if (!g.resume(ep))
                return 0;
            sb(s0 + 0, 0xffu);
            sb(s0 + 3, 0xffu);
            sb(s0 + 2, 0xffu);
            sb(s0 + 1, 0xffu);
            {
                const int32_t n = static_cast<int32_t>(lw(kCount));
                if (n > 0)
                {
                    uint32_t group = lw(kTable) + 0xCu;
                    for (int32_t left = n; left != 0; --left)
                    {
                        sw(group, 0u);
                        group += 0x10u;
                    }
                }
            }
            if (g)
            {
                g.w(A0, s0);
                g.w(A1, 0u);
            }
            const int32_t s4 = static_cast<int32_t>(static_cast<uint32_t>(maxColours) - 1u); // delay slot of the JAL
            ep = g.begin(0x1c4u, kAddr_Common_ColourStats_C00978, 0x1ccu);
            Common_ColourStats_C00978(gptr<void>(s0), 0);
            if (!g.resume(ep))
                return 0;
            int32_t boxes = 1; // s2
            if (s4 > 0)
            {
                int32_t k = 0; // t3: the box the previous cut created
                do
                {
                    int32_t best = -1;  // a1
                    int32_t t4 = -1;    // the box to cut
                    if (boxes > 0)
                    {
                        int32_t t0 = 0;
                        uint32_t box = s0;
                        do
                        {
                            if (lw(box + 0x1c) == 0u)
                            {
                                const int32_t weight = static_cast<int32_t>(lw(box + 0x18));
                                uint32_t at8 = s0 + static_cast<uint32_t>(t0) * 0xA0u;
                                int32_t a3 = 3;
                                do
                                {
                                    const int32_t range = static_cast<int32_t>(lbu(at8) - lbu(at8 + 4));
                                    const int32_t score = static_cast<int32_t>(static_cast<uint32_t>(range) * static_cast<uint32_t>(weight));
                                    setHiLo(g, range, weight);
                                    if (best < score)
                                    {
                                        best = score;
                                        t4 = t0;
                                    }
                                    ++at8;
                                    --a3;
                                } while (a3 >= 0);
                            }
                            ++t0;
                            box += 0xA0u;
                        } while (t0 < boxes);
                    }
                    const uint32_t src8 = s0 + static_cast<uint32_t>(t4) * 0xA0u;      // a2: the box to cut
                    const int32_t s1 = k + 1;
                    const uint32_t dst = s0 + static_cast<uint32_t>(k) * 0xA0u + 0xA0u; // t2: the new box
                    int32_t widest = -1; // t1
                    int32_t channel = 0; // t3
                    for (int32_t a3 = 0; a3 < 4; ++a3)
                    {
                        const int32_t range = static_cast<int32_t>(lbu(src8 + static_cast<uint32_t>(a3)) - lbu(src8 + 4u + static_cast<uint32_t>(a3)));
                        if (widest < range)
                        {
                            widest = range;
                            channel = a3;
                        }
                    }
                    for (uint32_t i = 0; i != 0xA0u; ++i) // five rounds of four doublewords (LDL/LDR or LD in the original)
                        sb(dst + i, lbu(src8 + i));
                    const uint32_t average = src8 + 8u + (static_cast<uint32_t>(channel) << 2); // the channel's average word
                    const uint32_t newLow = dst + 4u + static_cast<uint32_t>(channel);
                    const uint32_t oldHigh = src8 + static_cast<uint32_t>(channel);
                    sb(newLow, lbu(average) + 1u);
                    sb(oldHigh, lbu(average));
                    const int32_t low = static_cast<int32_t>(lbu(newLow)); // a1 (the delay slot of the BLEZ)
                    if (static_cast<int32_t>(lw(kCount)) > 0)
                    {
                        uint32_t entry = lw(kTable);
                        int32_t left = static_cast<int32_t>(lw(kCount));
                        do
                        {
                            if (static_cast<int32_t>(lw(entry + 0xC)) == t4)
                            {
                                if (!(static_cast<int32_t>(lbu(entry + static_cast<uint32_t>(channel))) < low))
                                    sw(entry + 0xC, static_cast<uint32_t>(s1));
                            }
                            --left;
                            entry += 0x10u;
                        } while (left != 0);
                    }
                    if (g)
                    {
                        g.w(A0, s0);
                        g.w(A1, static_cast<uint32_t>(t4));
                    }
                    ep = g.begin(0x3e8u, kAddr_Common_ColourStats_C00978, 0x3f0u);
                    Common_ColourStats_C00978(gptr<void>(s0), static_cast<int64_t>(t4));
                    if (!g.resume(ep))
                        return 0;
                    ++boxes; // the delay slot of the second JAL
                    if (g)
                    {
                        g.w(A0, s0);
                        g.w(A1, static_cast<uint32_t>(s1));
                    }
                    ep = g.begin(0x3f8u, kAddr_Common_ColourStats_C00978, 0x400u);
                    Common_ColourStats_C00978(gptr<void>(s0), static_cast<int64_t>(s1));
                    if (!g.resume(ep))
                        return 0;
                    k = s1;
                } while (k < s4);
            }
            if (maxColours > 0)
            {
                int32_t t3 = 0;
                uint32_t box = s0;
                uint32_t word = s3;
                do
                {
                    const uint32_t r = lbu(box + 8u);
                    ++t3;
                    sb(word, r);
                    sb(word + 1, lbu(box + 0xCu));
                    sb(word + 2, lbu(box + 0x10u));
                    sb(word + 3, lbu(box + 0x14u));
                    box += 0xA0u;
                    word += 4u;
                } while (static_cast<int64_t>(t3) < maxColours);
            }
            s2 = static_cast<uint64_t>(maxColours);
        }

        // both ways meet here: clear the output, build the sort records (index, luma, alpha) after the palette and sort them
        if (g)
        {
            g.w(A0, out.addr);
            g.w(A1, 0u);
            g.w(A2, 0x400u);
        }
        uint64_t ep = g.begin(0x488u, kAddr_Libc_memset, 0x490u);
        Libc_memset(out, 0, 0x400u);
        if (!g.resume(ep))
            return 0;
        const uint32_t records = s3 + 0x400u; // s0, set in the delay slot of that call
        if (s2 != 0u)
        {
            int32_t t0 = 0;
            uint32_t entry = s3; // a2
            uint32_t record = records;
            bool more;
            do
            {
                sw(record, static_cast<uint32_t>(t0));
                ++t0;
                more = static_cast<uint64_t>(static_cast<int64_t>(t0)) < s2;
                const uint32_t r = lbu(entry), gg = lbu(entry + 1), b = lbu(entry + 2);
                sw(record + 4u, r * 0xBADu + gg * 0x16EAu + b * 0x479u);
                setHiLo(g, static_cast<int32_t>(b), 0x479);
                if (g)
                {
                    g.ctx()->lo1 = sext(gg * 0x16EAu);
                    g.ctx()->hi1 = 0u;
                }
                const uint32_t alpha = lbu(entry + 3);
                entry += 4u;
                sw(record + 8u, alpha);
                record += 12u;
            } while (more);
        }
        if (g)
        {
            g.w(A0, records);
            g.w(A1, static_cast<uint32_t>(s2));
            g.w(A2, 0xCu);
            g.w(A3, kAddr_Common_CompareRecordWords_C00985);
        }
        ep = g.begin(0x504u, kAddr_Libc_qsort, 0x50cu);
        Libc_qsort(sext(records), static_cast<uint32_t>(s2), 0xCu, kAddr_Common_CompareRecordWords_C00985);
        if (!g.resume(ep))
            return 0;
        if (s2 != 0u)
        {
            int32_t t0 = 0;
            uint32_t to = out.addr;
            uint32_t record = records;
            bool more;
            do
            {
                const uint32_t index = lw(record);
                record += 12u;
                ++t0;
                more = static_cast<uint64_t>(static_cast<int64_t>(t0)) < s2;
                sw(to, lw(s3 + (index << 2)));
                to += 4u;
            } while (more);
        }
    }

    if (s7 != 0u)
    {
        if (g)
        {
            g.w(A0, kData_Heap_C00979);
            g.w(A1, s7);
            g.w(A2, kData_Str_C00979_file);
            g.w(A3, 0x2C3u);
        }
        const uint64_t ep = g.begin(0x560u, kAddr_C00024, 0x568u);
        (void)C00024(gptr<void>(kData_Heap_C00979), gptr<void>(s7), sext(kData_Str_C00979_file), 0x2C3u);
        if (!g.resume(ep))
            return s2;
    }
    g.reg(V0, s2);
    g.leave(0x598u);
    return s2;
}
GA2_END_DISC_NS
