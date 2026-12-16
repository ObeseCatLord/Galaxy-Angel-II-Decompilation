// t37: colour statistics of one group of palette entries (C00978).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    uint32_t lw(uint32_t addr) { return ::ga2::load<uint32_t>(addr); }
    void sw(uint32_t addr, uint32_t v) { ::ga2::store<uint32_t>(addr, v); }
    uint32_t lbu(uint32_t addr) { return field<uint8_t>(gptr<void>(addr), 0); }
    void sb(uint32_t addr, uint32_t v) { field<uint8_t>(gptr<void>(addr), 0) = static_cast<uint8_t>(v); }
    bool bitSet(uint32_t rec, uint32_t channel, int32_t index)
    {
        return ((lbu(rec + 0x20u + 0x20u * channel + static_cast<uint32_t>(index >> 3)) >> (index & 7)) & 1u) != 0u;
    }
}

// orig zettai 0x00138b68, mugen-1 0x001396e0, mugen-2 0x00139390, eigou-1 0x00139840, eigou-2 0x0013a3f8; cluster C00978
// Record idx (0xa0 bytes each, at base) collects the statistics of the palette entries (16 bytes: R, G, B, A bytes, +4
// weight, +0xc group) of the global table whose group equals idx: weighted channel sums (+8 R, +0xc G, +0x10 B, +0x14 A)
// and weight sum (+0x18), and four 256-bit bitmaps (+0x20 R, +0x40 G, +0x60 B, +0x80 A) of the values seen. With no
// entry the flag at +0x1c is set; otherwise the sums become averages (unsigned DIVU, the last two through the pipe-1
// DIVU1) and for each channel the lowest and highest set bit are folded into the bytes +0..3 (highest) and +4..7
// (lowest) as the listing's compares decide. idx is compared as a whole 64-bit register (BNE lw,s1).
void Common_ColourStats_C00978(gptr<void> base, int64_t idx)
{
    T37Entry g(kAddr_Common_ColourStats_C00978, 0x30);
    const uint32_t rec = base.addr + static_cast<uint32_t>(static_cast<uint32_t>(idx) * 0xa0u);
    sw(rec + 0x18, 0u);
    sw(rec + 0x14, 0u);
    sw(rec + 0x10, 0u);
    sw(rec + 0xc, 0u);
    g.w(A0, rec + 0x20u);
    g.w(A1, 0u);
    g.w(A2, 0x80u);
    uint64_t ep = g.begin(0x4cu, kAddr_Libc_memset, 0x54u);
    sw(rec + 0x8, 0u); // the JAL's delay slot
    Libc_memset(gptr<void>(rec + 0x20u), 0, 0x80u);
    if (!g.resume(ep))
        return;
    const int32_t count = static_cast<int32_t>(lw(kData_Word_C00978_count));
    for (int32_t i = 0; i < count; ++i)
    {
        const uint32_t entry = lw(kData_Word_C00978_table) + static_cast<uint32_t>(i) * 16u;
        if (static_cast<int64_t>(static_cast<int32_t>(lw(entry + 0xc))) != idx)
            continue;
        const uint32_t weight = lw(entry + 4);
        sw(rec + 0x8, lw(rec + 0x8) + lbu(entry) * weight);
        sw(rec + 0xc, lw(rec + 0xc) + lbu(entry + 1) * weight);
        sw(rec + 0x10, lw(rec + 0x10) + lbu(entry + 2) * weight);
        sw(rec + 0x18, lw(rec + 0x18) + weight);
        sw(rec + 0x14, lw(rec + 0x14) + lbu(entry + 3) * weight);
        for (uint32_t ch = 0; ch != 4u; ++ch)
        {
            const uint32_t v = lbu(lw(kData_Word_C00978_table) + i * 16u + ch);
            const uint32_t at = rec + 0x20u + 0x20u * ch + (v >> 3);
            sb(at, lbu(at) | (1u << (v & 7u)));
        }
    }
    const uint32_t total = lw(rec + 0x18);
    if (total == 0u)
    {
        sw(rec + 0x1c, 1u);
        g.leave(0x318u);
        return;
    }
    const uint32_t g0 = lw(rec + 0xc), r0 = lw(rec + 0x8);
    sw(rec + 0x8, r0 / total);
    sw(rec + 0xc, g0 / total);
    const uint32_t b0 = lw(rec + 0x10), a0 = lw(rec + 0x14);
    sw(rec + 0x10, b0 / total);
    sw(rec + 0x14, a0 / total);
    if (g)
    {
        g.ctx()->lo = sext(b0 / total);
        g.ctx()->hi = sext(b0 % total);
        g.ctx()->lo1 = sext(a0 / total);
        g.ctx()->hi1 = sext(a0 % total);
    }
    for (uint32_t ch = 0; ch != 4u; ++ch)
    {
        int32_t a = 0;
        if (!bitSet(rec, ch, 0))
        {
            a = 1;
            while (a < 0x100 && !bitSet(rec, ch, a))
                ++a;
        }
        if (!(static_cast<int32_t>(lbu(rec + ch)) < a))
            sb(rec + 4u + ch, static_cast<uint32_t>(a));
        a = 0xff;
        if (!(((lbu(rec + 0x3fu + 0x20u * ch - 0u) >> 7) & 1u) != 0u))
        {
            a = 0xfe;
            while (a >= 0 && !bitSet(rec, ch, a))
                --a;
        }
        if (!(a < static_cast<int32_t>(lbu(rec + 4u + ch))))
            sb(rec + ch, static_cast<uint32_t>(a));
    }
    g.leave(0x318u);
}
GA2_END_DISC_NS
