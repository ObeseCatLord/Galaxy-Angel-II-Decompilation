// t37: the line-wrapping text appender (C00290).
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    int32_t lw(uint32_t addr) { return static_cast<int32_t>(::ga2::load<uint32_t>(addr)); }
    void sw(uint32_t addr, int32_t v) { ::ga2::store<uint32_t>(addr, static_cast<uint32_t>(v)); }
    uint32_t lbu(uint32_t addr) { return field<uint8_t>(gptr<void>(addr), 0); }
    void sb(uint32_t addr, uint32_t v) { field<uint8_t>(gptr<void>(addr), 0) = static_cast<uint8_t>(v); }
    // DIV / MFHI: the signed remainder. A zero divisor is the original's BREAK 7 trap (UNVERIFIED: not modelled, the
    // remainder is taken as 0); INT_MIN % -1 is 0.
    int32_t rem(int32_t a, int32_t b) { return (b == 0 || b == -1) ? 0 : a % b; }
}

// orig zettai 0x00112468, mugen-1 0x001124d0, mugen-2 0x001124e8, eigou-1 0x001124d0, eigou-2 0x001124d0; cluster C00290
// Appends text to a ring of fixed-width text rows. Object: +0xc row width, +0x14 buffer (rows of that width), +0x1c row
// count (ring size), +0x20 first row, +0x24 used rows, +0x28 scroll counter (decremented when the ring scrolls), +0x2c
// cursor column. Text goes at the cursor of the last row (or a new row when the cursor is 0); '\n' and '\r' end the line
// (one character consumed), two-byte Shift-JIS characters (Sjis_IsLeadByte) are not split, a full row continues on the
// next one. Each written row gets a NUL when it is not full. The cursor ends at 0 after a line end or a full row.
void Common_AppendTextToRows_C00290(gptr<void> obj, gptr<const char> text)
{
    T37Entry g(kAddr_Common_AppendTextToRows_C00290, 0x70);
    const uint32_t s2 = obj.addr;
    uint32_t s7 = text.addr;
    int32_t s5, row;
    const int32_t col = lw(s2 + 0x2c);
    if (col > 0)
    {
        s5 = col;
        row = rem(lw(s2 + 0x20) + lw(s2 + 0x24) - 1, lw(s2 + 0x1c));
    }
    else
    {
        s5 = 0;
        row = rem(lw(s2 + 0x20) + lw(s2 + 0x24), lw(s2 + 0x1c));
    }
    g.w(A0, s7);
    uint64_t ep = g.begin(0x98u, kAddr_Libc_strlen, 0xa0u);
    int32_t s6 = static_cast<int32_t>(Libc_strlen(text));
    if (!g.resume(ep))
        return;
    for (;;)
    {
        const int32_t width = lw(s2 + 0xc);
        uint32_t s0 = s7;
        int32_t written = 0;
        const int32_t room = width - s5;
        bool newline = false;
        uint32_t s1 = static_cast<uint32_t>(lw(s2 + 0x14)) + static_cast<uint32_t>(row * width) + static_cast<uint32_t>(s5);
        for (;;)
        {
            const uint32_t c = lbu(s0);
            if (c == 0u)
                break;
            g.w(A0, c);
            ep = g.begin(0x118u, kAddr_Sjis_IsLeadByte, 0x120u);
            const uint32_t lead = Sjis_IsLeadByte(c);
            if (!g.resume(ep))
                return;
            if (lead == 0u)
            {
                s0 += 1u;
                if (c == 0x0au || c == 0x0du)
                {
                    newline = true;
                    break;
                }
                if (room < written + 1)
                    break;
                sb(s1, c);
                s1 += 1u;
                written += 1;
            }
            else
            {
                if (room < written + 2)
                    break;
                sb(s1, c);
                sb(s1 + 1u, lbu(s0 + 1u));
                s0 += 2u;
                s1 += 2u;
                written += 2;
            }
        }
        s6 -= written;
        s7 += static_cast<uint32_t>(written);
        if (newline)
        {
            s6 -= 1;
            s7 += 1u;
        }
        const int32_t width2 = lw(s2 + 0xc);
        if (s5 + written < width2)
            sb(static_cast<uint32_t>(lw(s2 + 0x14)) + static_cast<uint32_t>(row * width2) + static_cast<uint32_t>(s5) +
                   static_cast<uint32_t>(written),
               0u);
        if (s5 == 0)
        {
            const int32_t used = lw(s2 + 0x24);
            const int32_t ring = lw(s2 + 0x1c);
            if (used != ring)
                sw(s2 + 0x24, used + 1);
            else
            {
                const int32_t scroll = lw(s2 + 0x28);
                sw(s2 + 0x20, rem(lw(s2 + 0x20) + 1, used));
                if (scroll > 0)
                    sw(s2 + 0x28, scroll - 1);
            }
        }
        if (s6 != 0)
        {
            row = rem(row + 1, lw(s2 + 0x1c));
            s5 = 0;
            continue;
        }
        if (newline)
            sw(s2 + 0x2c, 0);
        else
        {
            const int32_t next = s5 + written;
            sw(s2 + 0x2c, next < lw(s2 + 0xc) ? next : 0);
        }
        break;
    }
    g.leave(0x270u);
}
GA2_END_DISC_NS
