// Path helpers of the common library (N5, group B): scanning one component of a '/'-separated path, looking a path up
// in the global path table (24 byte entries; kind 1 is a directory whose children are a run of entries), and splitting
// a path into directory, name and extension. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x0010af70, mugen-1 0x0010afd0, mugen-2 0x0010aff0, eigou-1 0x0010afd0, eigou-2 0x0010afd0; cluster 186
// Counts the characters before the first '/' or the end of the string and stores the count through outLen. Returns 1
// when a '/' ended the scan, 0 when the string ended.
uint32_t Common_ScanToSlash(gptr<const char> s, gptr<int32_t> outLen)
{
    int32_t n = 0;
    uint32_t p = s.addr;
    for (;;)
    {
        const int32_t c = at<int8_t>(p);
        p += 1u;
        if (c == 0x2f)
        {
            *outLen = n;
            return 1u;
        }
        if (c == 0)
        {
            *outLen = n;
            return 0u;
        }
        n += 1;
    }
}

// orig zettai 0x0010a848, mugen-1 0x0010a8a8, mugen-2 0x0010a8c8, eigou-1 0x0010a8a8, eigou-2 0x0010a8a8; cluster 179
// Looks the path up in the global table (pointer kData_PathTableBase, top level entry count kData_PathTableCount).
// Each component is searched by binary search in the current run of 24 byte entries (name pointer at +4, compared
// character by character up to the component's length: the entry name must end exactly there). The final component
// returns its entry unless that is of kind 1 (word +0 == 1); an inner component must be of kind 1, and the search
// continues in the run its word +0xc (first entry) and +8 (count) name. 0 when the table is empty or nothing matches.
gptr<void> Common_FindPathEntry(gptr<const char> path)
{
    uint32_t s1 = at<uint32_t>(kData_PathTableBase);
    if (s1 == 0u)
        return gptr<void>(0u);
    ::ga2::GuestFrame frame(0x40); // the original's frame size; the local is at its sp + 0
    const gptr<int32_t> lenSlot = frame.ptr<int32_t>(0);
    uint32_t s0 = at<uint32_t>(kData_PathTableCount);
    uint32_t s2 = path.addr;
    for (;;)
    {
        const uint32_t t7 = Common_ScanToSlash(gptr<const char>(s2), lenSlot);
        const int32_t t5 = *lenSlot;
        uint32_t a0 = s1;
        uint32_t t4 = (((s0 << 1) + s0) << 3) + a0;
        uint32_t a2 = 0u;
        if (a0 < t4)
        {
            for (;;)
            {
                // the entry count (bytes / 24) as the original computes it: bytes / 8 times 0xaaaaaaab, then / 2
                int32_t v0 = static_cast<int32_t>(t4 - a0) >> 3;
                v0 = static_cast<int32_t>(static_cast<uint32_t>(v0) * 0xaaaaaaabu);
                const uint32_t sign = static_cast<uint32_t>(v0) >> 31;
                v0 = static_cast<int32_t>(static_cast<uint32_t>(v0) + sign);
                const int32_t t1 = v0 >> 1;
                const uint32_t t3 = static_cast<uint32_t>(t1) << 1;
                const uint32_t mid = (((t3 + static_cast<uint32_t>(t1)) << 3)) + a0;
                const uint32_t entryName = at<uint32_t>(mid + 4u);
                int32_t v1;
                int32_t t2 = 0;
                for (;; ++t2)
                {
                    const int32_t a3 = at<int8_t>(entryName + static_cast<uint32_t>(t2));
                    v1 = 0;
                    if ((t5 ^ t2) != 0)
                        v1 = -1; // movn: the entry name ended before the component did
                    if (a3 == 0)
                        break;
                    v1 = 1; // the component ended first
                    if (t5 == t2)
                        break;
                    const int32_t c = at<int8_t>(s2 + static_cast<uint32_t>(t2));
                    const bool entryLess = a3 < c;
                    if (c < a3)
                        break; // the component is smaller
                    v1 = -1;
                    if (entryLess)
                        break; // the component is larger
                }
                if (v1 == 0)
                {
                    a2 = mid;
                    break;
                }
                if (v1 < 0)
                    a0 = mid + 0x18u;
                else
                    t4 = mid;
                if (!(a0 < t4))
                {
                    a2 = 0u;
                    break;
                }
            }
        }
        if (a2 == 0u)
            return gptr<void>(0u);
        if (at<uint32_t>(a2) != 1u)
            return gptr<void>(t7 == 0u ? a2 : 0u);
        if (t7 == 0u)
            return gptr<void>(0u);
        const uint32_t next = s2 + static_cast<uint32_t>(t5);
        const uint32_t childStart = at<uint32_t>(a2 + 0xcu);
        const uint32_t tableBase = at<uint32_t>(kData_PathTableBase);
        s2 = next + 1u;
        s0 = at<uint32_t>(a2 + 8u);
        s1 = tableBase + (((childStart << 1) + childStart) << 3);
    }
}

// orig zettai 0x0010ae60, mugen-1 0x0010aec0, mugen-2 0x0010aee0, eigou-1 0x0010aec0, eigou-2 0x0010aec0; cluster 184
// Looks the path up (Common_FindPathEntry) and, when found, copies the entry's words +8, +0xc, +0x10 and +0x14 to
// out[0..3] and returns 1; returns 0 and writes nothing when not found.
uint32_t Common_GetPathEntryInfo(gptr<const char> path, gptr<uint32_t> out)
{
    const gptr<void> entry = Common_FindPathEntry(path);
    if (entry.addr == 0u)
        return 0u;
    field<uint32_t>(out, 0) = field<uint32_t>(entry, 8);
    field<uint32_t>(out, 4) = field<uint32_t>(entry, 0xc);
    field<uint32_t>(out, 8) = field<uint32_t>(entry, 0x10);
    field<uint32_t>(out, 0xc) = field<uint32_t>(entry, 0x14);
    return 1u;
}

// orig zettai 0x0010a530, mugen-1 0x0010a590, mugen-2 0x0010a5b0, eigou-1 0x0010a590, eigou-2 0x0010a590; cluster 175
// Splits a path (copied into a 0x100 byte local first) into directory (dir, the part up to and including the last '\\'
// or else '/'), name (name) and extension (ext, from the last '.' on, the '.' included; it is taken first, from the
// whole path); each output may be null. Without a separator the name is the whole path (less the extension) and dir
// gets one byte, the first of the data byte kData_SplitPathNoDirByte. No result value (the original leaves the last
// callee's). UNVERIFIED: a path of 256 bytes or more overflows the original's local and its saved registers; this
// does not reproduce that.
void Common_SplitPath(gptr<const char> path, gptr<char> dir, gptr<char> name, gptr<char> ext)
{
    ::ga2::GuestFrame frame(0x130); // the original's frame size; the buffer is at its sp + 0
    const gptr<char> buf = frame.ptr<char>(0);
    Libc_strcpy(buf, path);
    Libc_strlen(gptr<const char>(buf.addr)); // the result is not used
    gptr<char> s0 = Libc_strrchr(gptr<const char>(buf.addr), 0x2e);
    if (s0.addr != 0u)
    {
        if (ext.addr != 0u)
            Libc_strcpy(ext, gptr<const char>(s0.addr));
        at<uint8_t>(s0.addr) = 0;
    }
    s0 = Libc_strrchr(gptr<const char>(buf.addr), 0x5c);
    if (s0.addr == 0u)
        s0 = Libc_strrchr(gptr<const char>(buf.addr), 0x2f);
    if (s0.addr != 0u)
    {
        s0 = gptr<char>(s0.addr + 1u);
        if (name.addr != 0u)
            Libc_strcpy(name, gptr<const char>(s0.addr));
        at<uint8_t>(s0.addr) = 0;
        if (dir.addr != 0u)
            Libc_strcpy(dir, gptr<const char>(buf.addr));
        return;
    }
    if (name.addr != 0u)
        Libc_strcpy(name, gptr<const char>(buf.addr));
    if (dir.addr != 0u)
        at<uint8_t>(dir.addr) = at<uint8_t>(kData_SplitPathNoDirByte);
}
GA2_END_DISC_NS
