// Wave t45, game: the integer token reader of the script text parser (cluster C04187).
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00204d10, mugen-1 0x0021e440, mugen-2 0x002067b8, eigou-1 0x0022b0f8, eigou-2 0x0021f4b0; cluster C04187
// descriptive name: skips blanks (space, tab) from str up to the first other character. A line end ('\r', '\n', NUL), ';' or
// "//" before that ends the token: *startOut and *endOut become 0 and 0 is returned. Otherwise *startOut is that
// character's address, Libc_strtol(it, endOut, 10) reads a number; with no digits (*endOut equals the start) both words are
// cleared and the start is returned, else the low 32 bits of the number are stored through valueOut and the end of the
// number is returned.
gptr<const char> Game_ParseIntToken_C04187(gptr<const char> str, gptr<uint32_t> startOut, gptr<uint32_t> endOut,
                                           gptr<int32_t> valueOut)
{
    uint32_t cur = str.addr;
    uint32_t found = 0;
    for (;;)
    {
        const int32_t c = field<int8_t>(gptr<void>(cur), 0);
        bool terminator = false;
        if (c == '\r' || c == '\n')
            terminator = true;
        else if (c == '/' && field<int8_t>(gptr<void>(cur), 1) == c)
            terminator = true;
        else if (c == ';' || c == 0)
            terminator = true;
        if (terminator)
        {
            found = 0;
            break;
        }
        found = cur;
        const bool blank = (c == ' ' || c == '\t');
        cur += 1;
        if (!blank)
            break;
    }
    if (found == 0)
    {
        *endOut = 0u;
        *startOut = 0u;
        return gptr<const char>(0u);
    }
    *startOut = found;
    const int64_t number = Libc_strtol(gptr<const char>(found), gptr<gptr<const char>>(endOut.addr), 10);
    const uint32_t end = *endOut;
    if (end == *startOut)
    {
        *endOut = 0u;
        *startOut = 0u;
        return gptr<const char>(found);
    }
    *valueOut = static_cast<int32_t>(number);
    return gptr<const char>(end);
}
GA2_END_DISC_NS
