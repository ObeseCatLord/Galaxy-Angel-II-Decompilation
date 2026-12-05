// Axl path splitter (N6, fast-path native, group F, axl_pathutil.c). The original asserts (C05648, then `break`) in its
// inlined CopyString helper on a negative piece length: that call is declined.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // Is the byte range [p, p + len) RAM at both ends (len > 0)?
    inline bool ramRange(uint32_t p, uint32_t len)
    {
        return !Ps2IsSpecialAddress(p) && !Ps2IsSpecialAddress(p + len - 1u);
    }
    // CopyString's copy of `len` bytes of `src` into a buffer of n bytes (n >= 1): the whole piece with a terminator when
    // it is shorter than n, else the first n - 1 bytes with a terminator. true: the piece was copied whole.
    bool copyPiece(uint32_t out, uint32_t src, int32_t len, int32_t n)
    {
        if (len < n)
        {
            Libc_strncpy(gptr<char>(out), gptr<const char>(src), static_cast<uint32_t>(len));
            at<uint8_t>(out + static_cast<uint32_t>(len)) = 0;
            return true;
        }
        Libc_strncpy(gptr<char>(out), gptr<const char>(src), static_cast<uint32_t>(n - 1));
        at<uint8_t>(out + static_cast<uint32_t>(n) - 1u) = 0;
        return false;
    }
} // namespace

// orig zettai 0x00235000, mugen-1 0x0024ea60, mugen-2 0x00236ab0, eigou-1 0x0025b760, eigou-2 0x0024fad0; cluster 4818
// Splits a path into its pieces: drive (up to and including the first ':' before any '/' or '\\'), directory (up to the
// last '/' or '\\', after the drive), file name (up to the last '.'), extension (from the last '.' to the end, or to a
// trailing ";1" version suffix) and the version suffix (";1", or empty), each piece into its buffer (any buffer may be 0:
// skipped) of `n` bytes (a piece that does not fit is cut to n - 1 bytes). Returns 1 when every requested piece fitted,
// else 0 (also 0 for n <= 0, and for n == 1, where the four main buffers are just set to ""; the version buffer is not
// written). The original's inlined CopyString asserts on negative piece lengths (assert strings CopyString /
// axl_pathutil.c / iDstLen >= 1 / iSrcLen >= 0). Descriptive name.
// Decline condition: a requested piece has a negative length (UNVERIFIED): only the extension can (a ";1" suffix with no
// '.' in the name, so that the extension would end before it starts; a negative drive, directory or name length cannot occur,
// but is tested as well). Hoisting: every length is computed from the path and from pointers found before the first
// piece is written (the scans read the path only), so the whole condition is decided at entry; the copies then follow
// the original's order through the same natives, so aliasing between a buffer and the path behaves as in the original.
// A non-RAM address also declines.
int32_t Axl_SplitPathParts(gptr<const char> path, gptr<char> drive, gptr<char> dir, gptr<char> name, gptr<char> ext, gptr<char> version, int32_t n)
{
    if (n <= 0)
        return 0;
    if (n == 1)
    {
        if (Ps2IsSpecialAddress(drive.addr) || Ps2IsSpecialAddress(dir.addr) || Ps2IsSpecialAddress(name.addr) || Ps2IsSpecialAddress(ext.addr))
            ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
        at<uint8_t>(ext.addr) = 0;
        at<uint8_t>(name.addr) = 0;
        at<uint8_t>(dir.addr) = 0;
        at<uint8_t>(drive.addr) = 0;
        return 0;
    }
    const uint32_t src = path.addr;
    if (Ps2IsSpecialAddress(src))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    const uint32_t length = Libc_strlen(path);
    if (Ps2IsSpecialAddress(src + length) || Ps2IsSpecialAddress(src + length - 2u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    // drive end: after the first ':' when it comes before any separator
    uint32_t driveEnd = src;
    {
        const int8_t first = static_cast<int8_t>(at<uint8_t>(src));
        if (first != '/' && first != '\\' && first != 0)
        {
            if (first == ':')
                driveEnd = src + 1u;
            else
            {
                uint32_t p = src + 1u;
                for (;;)
                {
                    const int8_t c = static_cast<int8_t>(at<uint8_t>(p));
                    if (c == '/' || c == '\\' || c == 0)
                        break;
                    if (c == ':')
                    {
                        driveEnd = p + 1u;
                        break;
                    }
                    ++p;
                }
            }
        }
    }
    // name start: after the last '/' (else the last '\\'), else the drive end
    uint32_t sep = Libc_strrchr(path, '/').addr;
    if (sep == 0u)
        sep = Libc_strrchr(path, '\\').addr;
    const uint32_t nameStart = sep != 0u ? sep + 1u : driveEnd;
    // last '.' of the name (within the remaining length)
    uint32_t dot = 0;
    {
        const int32_t offset = static_cast<int32_t>(nameStart - src);
        const int32_t remain = static_cast<int32_t>(length) - offset;
        const int8_t first = static_cast<int8_t>(at<uint8_t>(nameStart));
        if (first != 0 && remain != 0)
        {
            uint32_t p = nameStart;
            uint32_t count = 0;
            for (;;)
            {
                const int8_t c = static_cast<int8_t>(at<uint8_t>(p));
                ++count;
                const bool more = count < static_cast<uint32_t>(remain);
                if (c == '.')
                    dot = p;
                ++p;
                if (at<uint8_t>(p) == 0u)
                    break;
                if (!more)
                    break;
            }
        }
    }
    const uint32_t end = src + length;
    const uint32_t extStart = dot != 0u ? dot : end;
    const uint32_t extEnd = (static_cast<int8_t>(at<uint8_t>(end - 2u)) == ';' && static_cast<int8_t>(at<uint8_t>(end - 1u)) == '1') ? end - 2u : end;
    const int32_t lenDrive = static_cast<int32_t>(driveEnd - src);
    const int32_t lenDir = static_cast<int32_t>(nameStart - driveEnd);
    const int32_t lenName = static_cast<int32_t>(extStart - nameStart);
    const int32_t lenExt = static_cast<int32_t>(extEnd - extStart);
    const int32_t lenVersion = static_cast<int32_t>(end - extEnd);
    if ((drive.addr != 0u && lenDrive < 0) || (dir.addr != 0u && lenDir < 0) || (name.addr != 0u && lenName < 0) ||
        (ext.addr != 0u && lenExt < 0) || (version.addr != 0u && lenVersion < 0))
        ::ga2::decline("assert C05648"); // UNVERIFIED: the assert (a negative piece length)
    const struct
    {
        gptr<char> buf;
        uint32_t from;
        int32_t len;
    } pieces[4] = {{drive, src, lenDrive}, {dir, driveEnd, lenDir}, {name, nameStart, lenName}, {ext, extStart, lenExt}};
    for (const auto &piece : pieces)
        if (piece.buf.addr != 0u && !ramRange(piece.buf.addr, static_cast<uint32_t>(n)))
            ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (version.addr != 0u && !ramRange(version.addr, 3u))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    int32_t result = 1;
    for (const auto &piece : pieces)
    {
        if (piece.buf.addr == 0u)
            continue;
        if (!copyPiece(piece.buf.addr, piece.from, piece.len, n))
            result = 0;
    }
    if (version.addr != 0u)
    {
        if (lenVersion < 3)
        {
            Libc_strncpy(version, gptr<const char>(extEnd), static_cast<uint32_t>(lenVersion));
            at<uint8_t>(version.addr + static_cast<uint32_t>(lenVersion)) = 0;
        }
        else
        {
            Libc_strncpy(version, gptr<const char>(extEnd), 2u);
            at<uint8_t>(version.addr + 2u) = 0;
        }
    }
    return result;
}

GA2_END_DISC_NS
