// Wave t52, game: the script record parser (cluster C04188). It reads the tokens of a line of script text with the tokenizer
// (Game_NextScriptToken_C04186) and the integer scanner (Game_ParseIntToken_C04187) into a record.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x00204e38, mugen-1 0x0021e568, mugen-2 0x002068e0, eigou-1 0x0022b220, eigou-2 0x0021f5d8; cluster C04188
// descriptive name: parses the line `text`: name token, integer, a mode letter token, integer, integer. A null record only
// walks the tokens. The values go to the record (when its token was found): +0x24 = low byte of the first integer, +0x25 =
// 0 / 1 / 2 for the mode letter 'L' / 'C' / 'R' (any other letter ends the parse with 0), +0x26 = low halfword of the second
// integer, +0x28 = the third integer: relative to the word *cursor when its text starts with '+' or its value is negative
// (the sum is stored in *cursor and the halfword in +0x28), else the value itself; *cursor then gets the sign extended halfword.
// When the third integer is missing +0x28 is the halfword at *cursor. The name token is copied to the start of the record
// (at most 0x24 bytes) and the byte +0x23 is cleared. Returns 1 when the line was parsed through the letter, 0 when a token
// is missing earlier.
int32_t Game_ParseScriptRecord_C04188(gptr<char> text, gptr<void> record, gptr<int32_t> cursor)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    // sp + 0: start, +4: end (the integer scanner and the second token), +8 / +0xc: the first token, +0x10: the value
    const auto word = [&](uint32_t off) -> uint32_t & { return field<uint32_t>(gptr<void>(sp), off); };
    gptr<char> p = Game_NextScriptToken_C04186(text, gptr<uint32_t>(sp + 8u), gptr<uint32_t>(sp + 0xCu));
    if (p.addr == 0u)
        return 0;
    gptr<const char> q = Game_ParseIntToken_C04187(gptr<const char>(p.addr), gptr<uint32_t>(sp), gptr<uint32_t>(sp + 4u),
                                                   gptr<int32_t>(sp + 0x10u));
    if (q.addr == 0u)
        return 0;
    if (word(0) != 0u && record.addr != 0u)
        field<uint8_t>(record, 0x24) = static_cast<uint8_t>(word(0x10));
    p = Game_NextScriptToken_C04186(gptr<char>(q.addr), gptr<uint32_t>(sp), gptr<uint32_t>(sp + 4u));
    if (p.addr == 0u)
        return 0;
    if (word(0) != 0u && record.addr != 0u)
    {
        const int8_t letter = field<int8_t>(gptr<void>(word(0)), 0);
        if (letter == 0x4C) // 'L'
            field<uint8_t>(record, 0x25) = 0;
        else if (letter == 0x43) // 'C'
            field<uint8_t>(record, 0x25) = 1;
        else if (letter == 0x52) // 'R'
            field<uint8_t>(record, 0x25) = 2;
        else
            return 0;
    }
    q = Game_ParseIntToken_C04187(gptr<const char>(p.addr), gptr<uint32_t>(sp), gptr<uint32_t>(sp + 4u), gptr<int32_t>(sp + 0x10u));
    if (q.addr == 0u)
        return 0;
    if (word(0) != 0u && record.addr != 0u)
        field<uint16_t>(record, 0x26) = static_cast<uint16_t>(word(0x10));
    const gptr<const char> third = Game_ParseIntToken_C04187(gptr<const char>(q.addr), gptr<uint32_t>(sp), gptr<uint32_t>(sp + 4u),
                                                            gptr<int32_t>(sp + 0x10u));
    if (third.addr != 0u && word(0) != 0u)
    {
        if (record.addr != 0u)
        {
            const int32_t value = static_cast<int32_t>(word(0x10));
            if (field<int8_t>(gptr<void>(word(0)), 0) == 0x2B || value < 0)
            {
                *cursor = *cursor + value;
                field<uint16_t>(record, 0x28) = static_cast<uint16_t>(*cursor);
            }
            else
            {
                field<uint16_t>(record, 0x28) = static_cast<uint16_t>(value);
            }
            *cursor = static_cast<int32_t>(field<int16_t>(record, 0x28));
        }
    }
    else if (record.addr != 0u)
    {
        field<uint16_t>(record, 0x28) = field<uint16_t>(cursor, 0);
    }
    if (word(8) != 0u && record.addr != 0u)
    {
        const int64_t length = static_cast<int32_t>(word(0xC) - word(8));
        const uint32_t n = static_cast<uint64_t>(length) < 0x25u ? static_cast<uint32_t>(length) : 0x24u;
        Libc_memcpy(record, gptr<const void>(word(8)), n);
        field<uint8_t>(record, 0x23) = 0;
    }
    return 1;
}
GA2_END_DISC_NS
