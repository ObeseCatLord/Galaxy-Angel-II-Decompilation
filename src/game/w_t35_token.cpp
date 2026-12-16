// Wave t35, game: script text tokenizer (cluster C04186).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    int8_t ch(gptr<char> p, uint32_t i) { return *gptr<int8_t>(p.addr + i); }

    // CR, LF, "//", ';' or NUL: the characters that end a line of the script text
    bool endsLine(gptr<char> p)
    {
        const int8_t c = ch(p, 0);
        if (c == 13)
            return true;
        if (c == 10)
            return true;
        if (c == 0x2f && ch(p, 1) == c)
            return true;
        if (c == 0x3b)
            return true;
        return c == 0;
    }
}

// orig zettai 0x00204af8, mugen-1 0x0021e228, mugen-2 0x002065a0, eigou-1 0x0022aee0, eigou-2 0x0021f298; cluster C04186
// descriptive name: finds the next token of a line of script text. Spaces and tabs are skipped; CR, LF, "//", ';' or NUL
// before a token end the search (both outputs 0, returns 0). A token starting with '"' runs to the closing quote (a Shift-JIS
// lead byte, Sjis_IsLeadByte, hides the byte after it), CR, LF or NUL; the start is the character after the quote, the
// returned pointer is behind the closing quote (at the terminator when there is none). Any other token runs to a space, a tab
// or one of the line enders. *outStart gets the token start and *outEnd its end.
gptr<char> Game_NextScriptToken_C04186(gptr<char> p, gptr<uint32_t> outStart, gptr<uint32_t> outEnd)
{
    gptr<char> s0;
    for (;;)
    {
        if (endsLine(p))
        {
            s0 = gptr<char>(0u);
            break;
        }
        const int8_t c = ch(p, 0);
        const bool blank = c == 0x20 || c == 9;
        s0 = p;
        p = gptr<char>(p.addr + 1u);
        if (!blank)
            break;
    }
    if (s0.addr == 0u)
    {
        *outEnd = 0u;
        *outStart = 0u;
        return gptr<char>(0u);
    }
    if (ch(s0, 0) == 0x22)
    {
        s0 = gptr<char>(s0.addr + 1u);
        *outStart = s0.addr;
        for (;;)
        {
            const int8_t c = ch(s0, 0);
            if (c == 13 || c == 10 || c == 0)
            {
                *outEnd = s0.addr;
                break;
            }
            if (c == 0x22)
            {
                *outEnd = s0.addr;
                break;
            }
            if (Sjis_IsLeadByte(static_cast<uint8_t>(c)) != 0u)
                s0 = gptr<char>(s0.addr + 1u);
            s0 = gptr<char>(s0.addr + 1u);
        }
        return ch(s0, 0) == 0x22 ? gptr<char>(s0.addr + 1u) : s0;
    }
    *outStart = s0.addr;
    for (;;)
    {
        const int8_t c = ch(s0, 0);
        if (c == 0x20 || c == 9)
            break;
        if (endsLine(s0))
            break;
        s0 = gptr<char>(s0.addr + 1u);
    }
    *outEnd = s0.addr;
    return s0;
}
GA2_END_DISC_NS
