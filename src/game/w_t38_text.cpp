// Section name scan of the game proper (wave t38, cluster C04185): the game's own copy of the bracketed section header reader
// of the common library (Common_FindSectionName, cluster C00230).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    // End of line or comment at p: CR, LF, "//", ';' or NUL (the original's chain of compares; the byte after a '/' is read
    // only when the byte itself is '/').
    bool endsLineAt(uint32_t p)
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

// orig zettai 0x00204930, mugen-1 0x0021e060, mugen-2 0x002063d8, eigou-1 0x0022ad18, eigou-2 0x0021f0d0; cluster C04185
// descriptive name: finds a `[name]` section header, like Common_FindSectionName. Blanks (space, tab) are skipped from the
// start; the first other character must be '[' (a line end or comment before it, or any other character, gives 0). The name
// is scanned from the '[' itself to the first ']', skipping the trail byte of each Shift-JIS lead byte (Sjis_IsLeadByte); a
// line end or comment first gives 0. A name of length 0 or less gives 0. Otherwise *outLength is the name's length and the
// result its first character's address.
gptr<const char> Game_FindSectionName_C04185(gptr<const char> text, gptr<int32_t> outLength)
{
    uint32_t p = text.addr;
    for (;;)
    {
        if (endsLineAt(p))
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
        if (endsLineAt(p))
            return gptr<const char>(0u);
        if (at<int8_t>(p) == ']')
        {
            nameEnd = p;
            break;
        }
        if (Sjis_IsLeadByte(at<uint8_t>(p)) != 0u)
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
