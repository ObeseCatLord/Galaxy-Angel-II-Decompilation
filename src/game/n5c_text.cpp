// Text escape parser of the game proper (N5, group C): turns a string with backslash commands into 8 byte glyph entries.
// Calls Sjis_IsLeadByte (native).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig zettai 0x001ce0a0, mugen-1 0x001e5ba8, mugen-2 0x001cfb40, eigou-1 0x001efae8, eigou-2 0x001e6788; cluster 3264
// Parses the zero terminated string src into at most maxCount 8 byte entries at dst and returns how many it wrote.
// Entry layout written: +0 byte 0, +1 byte (attr & 0xff, changed by \sNN), +2 halfword (the character; a Shift-JIS lead byte
// (Sjis_IsLeadByte) and its trail byte as lead | trail << 8, a lone lead byte at the end of the string ends the parse), +4 word
// (the colour & 0x00ffffff). Backslash commands emit nothing: \sNN (up to 2 digits) sets the attribute byte to the number,
// \cXXXXXXXX (up to 8 hex digits) sets the colour to the per-byte (x + 1) >> 1 of the number, \vNNN (up to 3 digits) sets the speed
// (0 gives 1, above 1000 gives 1000, default 100). Any other backslash emits a backslash and skips only it. A newline is a
// character like any other. If speeds is not 0, entry n's speed is stored as a halfword at speeds[n] (the speed in effect after
// the commands before the character). Stops at the terminating zero, at the count, or at a lead byte with a zero trail byte.
int32_t Game_ParseTextToGlyphEntries(gptr<void> dst, gptr<const uint8_t> src, int32_t maxCount, uint32_t attr, uint32_t color,
                                     gptr<uint16_t> speeds)
{
    int32_t i = 0;
    uint32_t speed = 100u;      // s5
    uint32_t colorWord = color; // s6 (only the low 24 bits reach memory)
    uint32_t attrByte = attr & 0xffu; // s7
    uint32_t p = src.addr;      // s1
    for (;;)
    {
        if (!(i < maxCount))
            return i;
        const uint32_t c = *gptr<uint8_t>(p); // s0
        uint32_t glyph;
        if (Sjis_IsLeadByte(c) != 0u)
        {
            if (*gptr<uint8_t>(p + 1u) == 0u)
                return i;
            const uint32_t trail = *gptr<uint8_t>(p + 1u);
            const uint32_t lead = *gptr<uint8_t>(p);
            p += 2u;
            glyph = lead | (trail << 8);
        }
        else if (c == 0x0au)
        {
            p += 1u;
            glyph = c;
        }
        else if (c == 0u)
        {
            return i;
        }
        else if (c != 0x5cu)
        {
            p += 1u;
            glyph = c;
        }
        else
        {
            const uint32_t v1 = *gptr<uint8_t>(p + 1u);
            if (v1 == 0x73u) // \s
            {
                uint32_t a2 = 0u;
                uint32_t a3 = 0u;
                for (;;)
                {
                    if (!(a2 < 2u))
                        break;
                    const uint32_t d = *gptr<uint8_t>(p + a2 + 2u) - 0x30u;
                    if (!(d < 10u))
                        break;
                    a3 = ((a3 << 2) + a3) << 1;
                    a3 = a3 + d;
                    a2 += 1u;
                }
                p = p + a2 + 2u;
                attrByte = a3 & 0xffu;
                continue;
            }
            if (v1 == 0x63u) // \c
            {
                uint32_t a3 = 0u;
                uint32_t t1 = 0u;
                for (;;)
                {
                    const uint32_t a0 = *gptr<uint8_t>(p + t1 + 2u);
                    uint32_t dig;
                    if (a0 - 0x30u < 10u)
                        dig = a0 - 0x30u;
                    else if (a0 - 0x61u < 6u)
                        dig = a0 - 0x57u;
                    else if (a0 - 0x41u < 6u)
                        dig = a0 - 0x37u;
                    else
                        break;
                    t1 += 1u;
                    a3 = (a3 << 4) | dig;
                    if (!(t1 < 8u))
                        break;
                }
                uint32_t a1 = ((a3 >> 8) & 0xffu) + 1u;
                uint32_t v1c = ((a3 >> 16) & 0xffu) + 1u;
                uint32_t a0 = (a3 >> 24) + 1u;
                uint32_t v0 = (a3 & 0xffu) + 1u;
                a1 >>= 1;
                v1c >>= 1;
                a0 >>= 1;
                v0 >>= 1;
                a0 <<= 24;
                v1c <<= 16;
                a1 <<= 8;
                v0 |= a0;
                v1c |= a1;
                colorWord = v0 | v1c;
                p = p + t1 + 2u;
                continue;
            }
            if (v1 == 0x76u) // \v
            {
                uint32_t a2 = 0u;
                uint32_t a3 = 0u;
                for (;;)
                {
                    if (!(a3 < 3u))
                        break;
                    const uint32_t d = *gptr<uint8_t>(p + a3 + 2u) - 0x30u;
                    if (!(d < 10u))
                        break;
                    a2 = ((a2 << 2) + a2) << 1;
                    a2 = a2 + d;
                    a3 += 1u;
                }
                p = p + a3 + 2u;
                if (a2 == 0u)
                {
                    speed = 1u;
                }
                else
                {
                    speed = a2;
                    if (!(speed < 0x3e9u))
                        speed = 0x3e8u; // UNVERIFIED: three digits never reach 1001
                }
                continue;
            }
            // any other character after the backslash: emit the backslash and skip only it
            p += 1u;
            glyph = 0x5cu;
        }
        const uint32_t ent = dst.addr + (static_cast<uint32_t>(i) << 3);
        *gptr<uint16_t>(ent + 2u) = static_cast<uint16_t>(glyph);
        *gptr<uint8_t>(ent + 0u) = 0u;
        *gptr<uint8_t>(ent + 1u) = static_cast<uint8_t>(attrByte);
        *gptr<uint32_t>(ent + 4u) = colorWord & 0x00ffffffu;
        if (speeds.addr != 0u)
            *gptr<uint16_t>(speeds.addr + (static_cast<uint32_t>(i) << 1)) = static_cast<uint16_t>(speed);
        i += 1;
    }
}
GA2_END_DISC_NS
