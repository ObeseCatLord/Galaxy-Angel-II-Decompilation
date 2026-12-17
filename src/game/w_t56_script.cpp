// Wave t56, game: three text readers of the script / text engine: the token node parser (C04108), the script record counter
// (C04189) and the glyph entry to byte string packer (C03283). Names are descriptive (no symbols); every number that differs
// between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t56.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x002013f8, mugen-1 0x0021ab18, mugen-2 0x00202ea0, eigou-1 0x00227780, eigou-2 0x0021bb88; cluster C04108
// descriptive name: a0 is not read. The text at text + *cursor must start with 'f' (kind 1) or 'v' (kind 0), else 0 is returned.
// Then Libc_strtoul(.., 10) reads a number, which must have digits (end differs from its start), one of the six strings of
// the table kData_StrTable_C04108 ({pointer, length}, compared with Libc_strncmp for its length) must follow, and a second
// number must follow that (digits again). A 16-byte node from C00059(0x10) then receives the kind (+0), the first number
// (+4, low word), the index of the matched string (+8) and the second number (+0xc, low word); *out is the node, *cursor the
// offset after the second number, and 1 is returned. Every other path returns 0 without writing *out or *cursor.
int32_t Game_ParseTokenNode_C04108(uint64_t unusedA0, gptr<char> text, gptr<int32_t> cursor, gptr<uint32_t> out)
{
    (void)unusedA0;
    ::ga2::GuestFrame frame(0x60u); // the original's frame size: +0 end pointer, +4 kind, +8 index of the string
    const gptr<void> sp(frame.addr());
    uint32_t offset = field<uint32_t>(cursor, 0);
    field<uint32_t>(sp, 8) = 0u;
    const int8_t letter = at<int8_t>(text.addr + offset);
    if (letter == 0x66) // 'f'
    {
        offset = offset + 1u;
        field<uint32_t>(sp, 4) = 1u;
    }
    else if (letter == 0x76) // 'v'
    {
        field<uint32_t>(sp, 4) = 0u;
        offset = offset + 1u;
    }
    else
    {
        return 0;
    }
    const uint32_t numberAt = text.addr + offset;
    const uint64_t first = Libc_strtoul(gptr<const char>(numberAt), gptr<gptr<const char>>(sp.addr), 10);
    uint32_t end = field<uint32_t>(sp, 0);
    if (numberAt == end)
        return 0;
    offset = offset + (end - numberAt);
    const uint32_t nameAt = text.addr + offset;
    uint32_t index = 0u;
    uint32_t entry = kData_StrTable_C04108;
    for (;;)
    {
        const uint32_t str = at<uint32_t>(entry);
        const uint32_t len = at<uint32_t>(entry + 4u);
        entry += 8u;
        const int32_t cmp = Libc_strncmp(gptr<const uint8_t>(nameAt), gptr<const uint8_t>(str), len);
        if (cmp == 0)
        {
            const uint32_t matchedLen = at<uint32_t>(entry - 4u);
            field<uint32_t>(sp, 8) = index;
            offset = offset + matchedLen;
            break;
        }
        index = index + 1u;
        if (!(index < 6u))
            break;
    }
    if (index == 6u)
        return 0;
    const uint32_t secondAt = text.addr + offset;
    const uint64_t second = Libc_strtoul(gptr<const char>(secondAt), gptr<gptr<const char>>(sp.addr), 10);
    end = field<uint32_t>(sp, 0);
    if (secondAt == end)
        return 0;
    offset = offset + (end - secondAt);
    const gptr<void> node = C00059(0x10u);
    field<uint32_t>(node, 4) = static_cast<uint32_t>(first);
    const uint32_t matched = field<uint32_t>(sp, 8);
    field<uint32_t>(node, 0xC) = static_cast<uint32_t>(second);
    field<uint32_t>(node, 8) = matched;
    field<uint32_t>(out, 0) = node.addr;
    field<uint32_t>(cursor, 0) = offset;
    const uint32_t kind = field<uint32_t>(sp, 4);
    field<uint32_t>(node, 0) = kind;
    return 1;
}

// orig zettai 0x00205038, mugen-1 0x0021e768, mugen-2 0x00206ae0, eigou-1 0x0022b420, eigou-2 0x0021f7d8; cluster C04189
// descriptive name: counts the lines of `text` (null gives 0) that Game_ParseScriptRecord_C04188(line, 0, 0) accepts, up to the
// first line Game_FindSectionName_C04185 takes for a `[section]` header (the count so far is returned there). After each line the
// scan goes to the next CR or LF (the end of the text returns the count), skips every CR and LF there and continues at the
// first other character (a NUL ends the scan).
int32_t Game_CountScriptRecords_C04189(gptr<char> text)
{
    ::ga2::GuestFrame frame(0x30u); // the original's frame size; the section name length goes to +0
    int32_t count = 0;
    if (text.addr == 0u)
        return 0;
    uint32_t p = text.addr;
    for (;;)
    {
        if (Game_FindSectionName_C04185(gptr<const char>(p), frame.ptr<int32_t>(0u)).addr != 0u)
            return count;
        if (Game_ParseScriptRecord_C04188(gptr<char>(p), gptr<void>(0u), gptr<int32_t>(0u)) != 0)
            count = count + 1;
        for (;;)
        {
            const int8_t c = at<int8_t>(p);
            if (c == 0)
                return count;
            if (c == 0xD || c == 0xA)
                break;
            p = p + 1u;
        }
        for (;;)
        {
            const int8_t c = at<int8_t>(p);
            if (c == 0)
                return count;
            if (c != 0xD && c != 0xA)
                break;
            p = p + 1u;
        }
    }
}

// orig zettai 0x001cea98, mugen-1 0x001e65a0, mugen-2 0x001d0538, eigou-1 0x001f04f0, eigou-2 0x001e7180; cluster C03283
// descriptive name: parses `src` with Game_ParseTextToGlyphEntries (at most 0x200 entries of 8 bytes, attr 0x12, color 0x80000000,
// no speeds) into a 0x1000 byte local buffer and packs the entries into dst as bytes: an entry whose halfword at +2 has a non-zero
// high byte gives two bytes (its low byte, then that high byte), any other entry one byte (the low byte). A byte pair needs
// count + 2 < maxLen (64 bit compare), a single byte count + 1 < maxLen, else packing stops. dst gets a NUL after the bytes
// and the byte count is returned.
int32_t Game_ParseTextToBytes_C03283(gptr<void> dst, int64_t maxLen, gptr<const uint8_t> src)
{
    ::ga2::GuestFrame frame(0x1020u); // the original's frame size; the entries are at sp + 0
    const int32_t entries = Game_ParseTextToGlyphEntries(frame.ptr<void>(0u), src, 0x200, 0x12u, 0x80000000u, gptr<uint16_t>(0u));
    int32_t count = 0;
    uint32_t out = dst.addr;
    uint32_t entry = frame.addr();
    for (int32_t i = 0; i < entries; ++i)
    {
        const uint32_t high = field<uint16_t>(gptr<void>(entry), 2) & 0xFF00u;
        if (high != 0u)
        {
            const int32_t next = count + 2;
            if (!(static_cast<int64_t>(next) < maxLen))
                break;
            const uint8_t low = field<uint8_t>(gptr<void>(entry), 2);
            count = next;
            field<uint8_t>(gptr<void>(out), 1) = static_cast<uint8_t>(high >> 8);
            field<uint8_t>(gptr<void>(out), 0) = low;
            out = out + 2u;
        }
        else
        {
            const int32_t next = count + 1;
            if (!(static_cast<int64_t>(next) < maxLen))
                break;
            const uint8_t low = field<uint8_t>(gptr<void>(entry), 2);
            count = next;
            field<uint8_t>(gptr<void>(out), 0) = low;
            out = out + 1u;
        }
        entry = entry + 8u;
    }
    field<uint8_t>(gptr<void>(dst.addr + static_cast<uint32_t>(count)), 0) = 0u;
    return count;
}
GA2_END_DISC_NS
