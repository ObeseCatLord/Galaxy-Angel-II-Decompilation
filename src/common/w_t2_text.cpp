// Text scanning of the common library (wave t2): the bracketed section name of an ini-style line, as read by the
// configuration parser (Common_ParseKeyValueLine and Sjis_NormalizePath are its neighbours in src/common/n4b_text.cpp).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // End of line or comment at p: CR, LF, "//", ';' or NUL (the original's chain of compares; the byte after a '/' is
    // read only when the byte itself is '/').
    bool endsLine(uint32_t p)
    {
        const int8_t c = at<int8_t>(p);
        if (c == '\r')
            return true;
        if (c == '\n')
            return true;
        if (c == '/' && at<int8_t>(p + 1u) == c)
            return true;
        if (c == ';')
            return true;
        return c == 0;
    }
}

// orig zettai 0x0010dcd8, mugen-1 0x0010dd40, mugen-2 0x0010dd58, eigou-1 0x0010dd40, eigou-2 0x0010dd40; cluster C00230
// Finds a `[name]` section header: skips blanks (space, tab) from the start; the first other character must be '['
// (a line end or comment before it, or any other character, gives 0). The name is scanned from the '[' itself (which is
// stepped over like any character) to the first ']', skipping the trail byte of each Shift-JIS lead byte
// (Sjis_IsLeadByte); a line end or comment first gives 0. A name of length 0 or less gives 0. Otherwise *outLength is
// the name's length and the result its first character's address.
gptr<const char> Common_FindSectionName(gptr<const char> text, gptr<int32_t> outLength)
{
    uint32_t p = text.addr;
    for (;;)
    {
        if (endsLine(p))
            return gptr<const char>(0u);
        const int8_t c = at<int8_t>(p);
        if (c == ' ' || c == '\t')
        {
            p = p + 1u;
            continue;
        }
        if (c != '[')
            return gptr<const char>(0u);
        break;
    }
    const uint32_t nameStart = p + 1u;
    uint32_t nameEnd = 0u;
    for (;;)
    {
        if (endsLine(p))
            return gptr<const char>(0u);
        if (at<int8_t>(p) == ']')
        {
            nameEnd = p;
            break;
        }
        if (Sjis_IsLeadByte(at<uint8_t>(p)) != 0)
            p = p + 1u;
        p = p + 1u;
    }
    const int32_t length = static_cast<int32_t>(nameEnd - nameStart);
    if (!(length > 0))
        return gptr<const char>(0u);
    *outLength = length;
    return gptr<const char>(nameStart);
}
GA2_END_DISC_NS
