// Axl path splitter (N6, group F, axl_pathutil.c). Its inlined CopyString helper asserts (then `break`) on a destination
// size below 1 or a negative piece length, and copies anyway.
#include "ga2gen.h"

#include "ga2/assert_trap.h"
#include "ga2/data_addr_wave_fp.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // The inlined CopyString: `len` bytes of `src` into a buffer of n bytes: the whole piece with a terminator when it is
    // shorter than n, else the first n - 1 bytes with a terminator. true: the piece was copied whole. breakSize and
    // breakLength are the offsets of this expansion's two `break`s.
    bool copyPiece(uint32_t out, uint32_t src, int32_t len, int32_t n, uint32_t breakSize, uint32_t breakLength)
    {
        if (n <= 0)
            trap::assertionFailed({kData_Str_PathAssertFormat_fp, kData_Str_PathAssertFile_fp, 0x77u, kData_Str_PathCopyFunction_fp,
                                          kData_Str_PathSizeExpression_fp},
                                         kAddr_Axl_SplitPathParts + breakSize);
        if (len < 0)
            trap::assertionFailed({kData_Str_PathAssertFormat_fp, kData_Str_PathAssertFile_fp, 0x78u, kData_Str_PathCopyFunction_fp,
                                          kData_Str_PathLengthExpression_fp},
                                         kAddr_Axl_SplitPathParts + breakLength);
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
// Only the extension can have a negative length (a ";1" suffix with no '.' in the name, so that the extension would end
// before it starts): it asserts and then copies with that length.
int32_t Axl_SplitPathParts(gptr<const char> path, gptr<char> drive, gptr<char> dir, gptr<char> name, gptr<char> ext, gptr<char> version, int32_t n)
{
    if (n <= 0)
        return 0;
    if (n == 1)
    {
        at<uint8_t>(ext.addr) = 0;
        at<uint8_t>(name.addr) = 0;
        at<uint8_t>(dir.addr) = 0;
        at<uint8_t>(drive.addr) = 0;
        return 0;
    }
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t src = path.addr;
    const uint32_t length = Libc_strlen(path);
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
    int32_t result = 1;
    if (drive.addr != 0u && !copyPiece(drive.addr, src, lenDrive, n, 0x1f8u, 0x22cu))
        result = 0;
    if (dir.addr != 0u && !copyPiece(dir.addr, driveEnd, lenDir, n, 0x2bcu, 0x2f0u))
        result = 0;
    if (name.addr != 0u && !copyPiece(name.addr, nameStart, lenName, n, 0x388u, 0x3bcu))
        result = 0;
    if (ext.addr != 0u && !copyPiece(ext.addr, extStart, lenExt, n, 0x460u, 0x494u))
        result = 0;
    if (version.addr != 0u)
    {
        if (lenVersion < 0)
            trap::assertionFailed({kData_Str_PathAssertFormat_fp, kData_Str_PathAssertFile_fp, 0x78u, kData_Str_PathCopyFunction_fp,
                                          kData_Str_PathLengthExpression_fp},
                                         kAddr_Axl_SplitPathParts + 0x540u);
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
