// Text helpers of the common library (N4, group B): Shift-JIS path tests and normalisation, a font record lookup and the
// line parser of a "key = value" configuration text. Shift-JIS lead bytes are tested with Sjis_IsLeadByte (N1).
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    int8_t sbyte(uint32_t a) { return at<int8_t>(a); }
    uint32_t ubyte(uint32_t a) { return at<uint8_t>(a); }

    // The line-end test the parser repeats (inlined): the (signed) character c at p is CR, LF, NUL, ';' or the start of
    // "//". Only a '/' looks at the next byte.
    bool lineEnd(int8_t c, uint32_t p)
    {
        if (c == 0xd)
            return true;
        if (c == 0xa)
            return true;
        if (c == 0x2f && sbyte(p + 1u) == c)
            return true;
        if (c == 0x3b)
            return true;
        return c == 0;
    }
}

// orig zettai 0x0010a240, mugen-1 0x0010a2a0, mugen-2 0x0010a2c0, eigou-1 0x0010a2a0, eigou-2 0x0010a2a0; cluster 171
// 1 when the last character of the Shift-JIS string is '/' or '\' (a double byte character is stepped over as a whole;
// a lead byte followed by NUL gives 0); 0 for an empty string.
uint32_t Sjis_EndsWithPathSeparator(gptr<const char> path)
{
    uint32_t s0 = path.addr;
    uint32_t v1 = s0;
    if (sbyte(v1) != 0)
    {
        for (;;)
        {
            s0 = v1;
            if (Sjis_IsLeadByte(ubyte(s0)) != 0u)
            {
                if (sbyte(s0 + 1u) == 0)
                    return 0u;
                v1 = s0 + 2u;
            }
            else
            {
                v1 = s0 + 1u;
            }
            if (sbyte(v1) == 0)
                break;
        }
    }
    const int8_t c = static_cast<int8_t>(ubyte(s0));
    if (c == 0x2f)
        return 1u;
    if (c != 0x5c)
        return 0u;
    return 1u;
}

// orig zettai 0x0010a3e8, mugen-1 0x0010a448, mugen-2 0x0010a468, eigou-1 0x0010a448, eigou-2 0x0010a448; cluster 174
// Copies a path into dst (size bytes including the NUL): a leading "./" or ".\" is dropped, 'A'..'Z' become lower case,
// '\' becomes '/', a double byte character is copied unchanged (both bytes). Returns the length written, or -1 when the
// text does not fit (nothing is terminated then). The loop is entered only when the (shortened) source is not empty.
int32_t Sjis_NormalizePath(gptr<char> dst, gptr<const char> src, int32_t size)
{
    const uint32_t s2 = dst.addr;
    uint32_t s0 = src.addr;
    int32_t s1 = 0;
    uint32_t a0 = ubyte(s0);
    if (sbyte(s0) == 0x2e)
    {
        const int8_t v1 = sbyte(s0 + 1u);
        if (v1 == 0x2f || v1 == 0x5c)
            s0 = s0 + 2u;
        a0 = ubyte(s0);
    }
    if (a0 != 0u)
    {
        for (;;)
        {
            const uint32_t lead = Sjis_IsLeadByte(ubyte(s0));
            if (lead != 0u)
            {
                const int32_t a1 = s1 + 2;
                if (!(a1 < size))
                    return -1;
                const uint32_t b0 = ubyte(s0);
                const uint32_t out = s2 + static_cast<uint32_t>(s1);
                s1 = a1;
                at<uint8_t>(out) = static_cast<uint8_t>(b0);
                const uint32_t b1 = ubyte(s0 + 1u);
                s0 = s0 + 2u;
                at<uint8_t>(out + 1u) = static_cast<uint8_t>(b1);
            }
            else
            {
                const int32_t a1 = s1 + 1;
                if (!(a1 < size))
                    return -1;
                const uint32_t c = ubyte(s0);
                const uint32_t out = s2 + static_cast<uint32_t>(s1);
                if (c - 0x41u < 0x1au)
                {
                    at<uint8_t>(out) = static_cast<uint8_t>(c + 0x20u);
                }
                else
                {
                    if (static_cast<int8_t>(c) == 0x5c)
                        at<uint8_t>(out) = 0x2f;
                    else
                        at<uint8_t>(out) = static_cast<uint8_t>(c);
                }
                s1 = a1;
                s0 = s0 + 1u;
            }
            if (sbyte(s0) == 0)
                break;
        }
    }
    at<uint8_t>(s2 + static_cast<uint32_t>(s1)) = 0;
    return s1;
}

// orig zettai 0x0010dea0, mugen-1 0x0010df08, mugen-2 0x0010df20, eigou-1 0x0010df08, eigou-2 0x0010df08; cluster 232
// Parses one line of a text configuration. Blanks (space, tab) before the key are skipped; a line that is empty or
// starts with a comment (';' or "//") gives 0. The key runs to a blank or '='; after a blank the text is searched for the
// '='. A line end (CR, LF, NUL, ';' or "//") before the '=' gives 0, as does an empty key and a key that is a prefix of
// the string "#end" in the program's data (Libc_strncmp of the key's length). The value starts after the '=': when it
// begins with '"' it is the text up to the next unescaped '"' (a backslash escapes the next character, a double byte
// character is stepped over; CR, LF or NUL end it too), otherwise the text up to a blank or a line end.
// Stores the key length through keyLen, the value's start through value and its length through valueLen (in that order)
// and returns the key's start; on 0 nothing is stored.
gptr<char> Common_ParseKeyValueLine(gptr<const char> line, gptr<int32_t> keyLen, gptr<gptr<const char>> value,
                                    gptr<int32_t> valueLen)
{
    uint32_t s0 = line.addr;
    uint32_t s2 = 0u;
    uint32_t a2 = 0u;
    // leading blanks: s2 is the first character that is not blank, unless the line ends first
    for (;;)
    {
        const uint32_t a0 = ubyte(s0);
        const int8_t c = static_cast<int8_t>(a0);
        if (lineEnd(c, s0))
            break;
        if (!(c == 0x20 || c == 9))
        {
            s2 = s0;
            break;
        }
        s0 = s0 + 1u;
    }
    if (s2 == 0u)
        return gptr<char>(0u);
    // the key: to a blank, '=' or a line end
    uint32_t a0 = ubyte(s0);
    for (;;)
    {
        const int8_t c = static_cast<int8_t>(a0);
        if (lineEnd(c, s0))
            break; // a2 is still 0
        if (c == 0x3d)
        {
            a2 = s0;
            break;
        }
        if (!(c == 0x20 || c == 9))
        {
            s0 = s0 + 1u;
            a0 = ubyte(s0);
            continue;
        }
        // a blank ends the key; the '=' is searched for (the end of the key is the blank)
        a2 = s0;
        if (sbyte(s0) == 0x3d)
            break; // UNVERIFIED: cannot happen (the character is a blank here)
        for (;;)
        {
            if (lineEnd(static_cast<int8_t>(a0), s0))
                return gptr<char>(0u);
            s0 = s0 + 1u;
            const int8_t v0 = sbyte(s0);
            a0 = ubyte(s0);
            if (v0 == 0x3d)
                break;
        }
        break;
    }
    if (a2 == 0u)
        return gptr<char>(0u);
    if (!(s2 < a2))
        return gptr<char>(0u);
    const uint32_t s7 = a2 - s2;
    const int32_t cmp = Libc_strncmp(gptr<const uint8_t>(s2), gptr<const uint8_t>(kData_ParseEndKeyString), s7);
    s0 = s0 + 1u;
    if (cmp == 0)
        return gptr<char>(0u);
    const int8_t first = sbyte(s0);
    const uint32_t fp = s2;
    a0 = ubyte(s0);
    if (first != 0x22)
    {
        // the value up to a blank or a line end
        s2 = s0;
        for (;;)
        {
            const int8_t c = static_cast<int8_t>(a0);
            if (lineEnd(c, s0))
                break;
            if (c == 0x20 || c == 9)
                break;
            s0 = s0 + 1u;
            a0 = ubyte(s0);
        }
    }
    else
    {
        // the quoted value
        s2 = s0 + 1u;
        uint32_t s1 = 0u;
        s0 = s2;
        for (;;)
        {
            a0 = ubyte(s0);
            const int8_t c = static_cast<int8_t>(a0);
            if (c == 0xd || c == 0xa || c == 0)
                break;
            if (s1 == 0u && c == 0x22)
                break;
            if (c == 0x5c)
            {
                s1 = 1u;
            }
            else
            {
                s1 = 0u;
                if (Sjis_IsLeadByte(ubyte(s0)) != 0u)
                    s0 = s0 + 1u;
            }
            s0 = s0 + 1u;
        }
    }
    const uint32_t length = s0 - s2;
    at<uint32_t>(value.addr) = s2;
    at<uint32_t>(valueLen.addr) = length;
    at<uint32_t>(keyLen.addr) = s7;
    return gptr<char>(fp);
}

// orig zettai 0x00110a30, mugen-1 0x00110a98, mugen-2 0x00110ab0, eigou-1 0x00110a98, eigou-2 0x00110a98; cluster 274
// The record of the Shift-JIS character at text in a table of 0x120 byte records: the two bytes are turned into a
// JIS-style row/column index ((lead - 0x81) * 188 for leads below 0xa0, (lead - 0xc1) * 188 from 0xe0, plus trail - 0x40,
// one less above 0x7f), then three index ranges are compacted (below 0x2b2 as is, 0x582 .. 0x1116 minus 0x2d0,
// 0x1142 .. 0x1e7f minus 0x2fb, everything else is record 0xbe). A lead byte of 0xa0 .. 0xdf, a trail byte below 0x40, 0x7f
// or from 0xfd on give 0.
gptr<void> Sjis_FindGlyphRecord(gptr<const uint8_t> text, gptr<void> table)
{
    const uint32_t s = text.addr;
    const uint32_t lead = ubyte(s);
    uint32_t v0;
    if (lead < 0xa0u)
    {
        v0 = 188u * lead - 0x5ebcu;
    }
    else if (lead < 0xe0u)
    {
        v0 = 0xffffu;
        goto resolved;
    }
    else
    {
        v0 = 188u * lead + 0x7244u;
    }
    {
        const uint32_t a0 = v0 & 0xffffu;
        const uint32_t trail = ubyte(s + 1u);
        if (trail < 0x40u)
            v0 = 0xffffu;
        else if (trail == 0x7fu)
            v0 = 0xffffu;
        else if (!(trail < 0xfdu))
            v0 = 0xffffu;
        else if (trail < 0x7fu)
            v0 = a0 + trail - 0x40u;
        else
            v0 = a0 + trail - 0x41u;
    }
resolved:
    const uint32_t a0 = v0 & 0xffffu;
    if (a0 == 0xffffu)
        return gptr<void>(0u);
    uint32_t a2;
    if (a0 < 0x2b2u)
    {
        a2 = a0;
    }
    else if (((a0 + 0xfa7eu) & 0xffffu) < 0xb95u)
    {
        a2 = a0 - 0x2d0u;
    }
    else
    {
        a2 = 0xbeu;
        if (((a0 + 0xeebeu) & 0xffffu) < 0xd3eu)
            a2 = a0 - 0x2fbu;
    }
    return gptr<void>(table.addr + a2 * 288u);
}
GA2_END_DISC_NS
