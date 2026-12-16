// t37: file path normalisation (C00170).
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/field.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    int32_t lb(uint32_t addr) { return static_cast<int32_t>(field<int8_t>(gptr<void>(addr), 0)); }
    uint32_t lbu(uint32_t addr) { return field<uint8_t>(gptr<void>(addr), 0); }
    void sb(uint32_t addr, uint32_t v) { field<uint8_t>(gptr<void>(addr), 0) = static_cast<uint8_t>(v); }
}

// orig zettai 0x0010a038, mugen-1 0x0010a098, mugen-2 0x0010a0b8, eigou-1 0x0010a098, eigou-2 0x0010a098; cluster C00170
// Builds a device path in dst (capacity cap): the 7-byte device prefix (the first bytes of the 8-byte string at
// kData_Str_C00170_prefix) is copied from src when it starts with it, or written first (followed by a backslash unless
// src starts with '/' or '\\'); then the rest is copied with lower case letters upper-cased, '/' turned into '\\' and
// two-byte Shift-JIS characters copied as they are; ";1" is appended when the result does not end with it. Returns the
// length, or -1 when the capacity is too small. cap is tested as a whole 64-bit register (SLTIU s3,9 / SLTIU s3,8 and
// SLT against it).
int32_t Common_BuildDevicePath_C00170(gptr<char> dst, gptr<const char> src, int64_t cap)
{
    T37Entry g(kAddr_Common_BuildDevicePath_C00170, 0x50);
    ::ga2::GuestFrame frame(0x50); // the original's 8-byte local at sp+0
    const uint32_t local = frame.addr();
    const uint32_t s1 = dst.addr;
    uint32_t s0 = src.addr;
    int32_t s2 = 0;
    const int64_t s3 = cap;
    ::ga2::store<uint64_t>(local, ::ga2::load<uint64_t>(kData_Str_C00170_prefix));

    g.w(A0, s0);
    g.w(A1, local);
    g.w(A2, 7u);
    uint64_t ep = g.begin(0x4cu, kAddr_Libc_strncmp, 0x54u);
    const int32_t same = Libc_strncmp(gptr<const uint8_t>(s0), gptr<const uint8_t>(local), 7u);
    if (!g.resume(ep))
        return -1;
    uint32_t v1;
    if (same != 0)
    {
        if (static_cast<uint64_t>(s3) < 9u)
            goto L_fail;
        g.w(A0, s1);
        g.w(A1, local);
        ep = g.begin(0x94u, kAddr_Libc_strcpy, 0x9cu);
        Libc_strcpy(gptr<char>(s1), gptr<const char>(local));
        if (!g.resume(ep))
            return -1;
        v1 = lbu(s0);
        {
            const int32_t first = lb(s0);
            s2 = 7;
            if (first != 0x2f && first != 0x5c)
            {
                sb(s1 + 7u, 0x5cu);
                s2 = 8;
                v1 = lbu(s0);
            }
        }
    }
    else
    {
        if (static_cast<uint64_t>(s3) < 8u)
            goto L_fail;
        g.w(A0, s1);
        g.w(A1, s0);
        g.w(A2, 7u);
        ep = g.begin(0x74u, kAddr_Libc_strncpy, 0x7cu);
        Libc_strncpy(gptr<char>(s1), gptr<const char>(s0), 7u);
        if (!g.resume(ep))
            return -1;
        s0 += 7u;
        v1 = lbu(s0);
        s2 = 7;
    }
    if (v1 != 0u)
    {
        do
        {
            g.w(A0, lbu(s0));
            ep = g.begin(0xd8u, kAddr_Sjis_IsLeadByte, 0xe0u);
            const uint32_t lead = Sjis_IsLeadByte(lbu(s0));
            if (!g.resume(ep))
                return -1;
            if (lead != 0u)
            {
                const int32_t next = s2 + 2;
                if (!(static_cast<int64_t>(next) < s3))
                    goto L_fail;
                const uint32_t out = s1 + static_cast<uint32_t>(s2);
                s2 = next;
                sb(out, lbu(s0));
                sb(out + 1u, lbu(s0 + 1u));
                s0 += 2u;
            }
            else
            {
                const int32_t next = s2 + 1;
                if (!(static_cast<int64_t>(next) < s3))
                    goto L_fail;
                const uint32_t c = lbu(s0);
                const uint32_t out = s1 + static_cast<uint32_t>(s2);
                if (c - 0x61u < 0x1au)
                    sb(out, c - 0x20u);
                else if (lb(s0) == 0x2f)
                    sb(out, 0x5cu);
                else
                    sb(out, c);
                s2 = next;
                s0 += 1u;
            }
        } while (lb(s0) != 0);
    }
    {
        const uint32_t end = s1 + static_cast<uint32_t>(s2);
        const int32_t grown = s2 + 3;
        if (lb(end - 2u) == 0x3b && lb(end - 1u) == 0x31)
        {
            sb(end, 0u);
            s2 += 1;
        }
        else
        {
            if (s3 < static_cast<int64_t>(grown))
                goto L_fail;
            sb(end, 0x3bu);
            s2 = grown;
            sb(end + 1u, 0x31u);
            sb(end + 2u, 0u);
        }
    }
    g.w(V0, static_cast<uint32_t>(s2));
    g.leave(0x1fcu);
    return s2;
L_fail:
    g.w(V0, 0xffffffffu);
    g.leave(0x1fcu);
    return -1;
}

// orig zettai 0x0010a9e8, mugen-1 0x0010aa48, mugen-2 0x0010aa68, eigou-1 0x0010aa48, eigou-2 0x0010aa48; cluster C00180
// Looks the directory path up in the global path table like Common_FindPathEntry (C00179): each component is searched by
// binary search in the current run of 24-byte entries; every component but the last must be a directory (kind 1) and
// must be followed by a '/'. When the consumed length equals the path's length the directory's run (pointer to its
// first entry and entry count) is stored at out[0] and out[1] and 1 is returned; otherwise 0.
uint32_t Common_FindPathDirectory_C00180(gptr<uint32_t> out, gptr<const char> path)
{
    T37Entry g(kAddr_Common_FindPathDirectory_C00180, 0x50);
    uint32_t s1 = field<uint32_t>(gptr<void>(kData_PathTableBase), 0);
    if (s1 == 0u)
    {
        g.w(V0, 0u);
        g.leave(0x1f8u);
        return 0u;
    }
    ::ga2::GuestFrame frame(0x50); // the original's local at sp+0 receives the component length
    const gptr<int32_t> lenSlot = frame.ptr<int32_t>(0);
    g.w(A0, path.addr);
    uint64_t ep = g.begin(0x6cu, kAddr_Libc_strlen, 0x74u);
    const uint32_t s5 = Libc_strlen(path);
    if (!g.resume(ep))
        return 0u;
    uint32_t s0 = field<uint32_t>(gptr<void>(kData_PathTableCount), 0);
    uint32_t s2 = path.addr;
    uint32_t s3 = 0;
    for (;;)
    {
        g.w(A0, s2);
        g.w(A1, frame.addr());
        ep = g.begin(0x8cu, kAddr_Common_ScanToSlash, 0x94u);
        const uint32_t t8 = Common_ScanToSlash(gptr<const char>(s2), lenSlot);
        if (!g.resume(ep))
            return 0u;
        const int32_t a1 = *lenSlot;
        uint32_t a0 = s1;
        uint32_t t5 = (((s0 << 1) + s0) << 3) + a0;
        uint32_t a2 = 0u;
        if (a0 < t5)
        {
            for (;;)
            {
                // the entry count (bytes / 24) as the original computes it: bytes / 8 times 0xaaaaaaab, then / 2
                int32_t v0 = static_cast<int32_t>(t5 - a0) >> 3;
                v0 = static_cast<int32_t>(static_cast<uint32_t>(v0) * 0xaaaaaaabu);
                const uint32_t sign = static_cast<uint32_t>(v0) >> 31;
                v0 = static_cast<int32_t>(static_cast<uint32_t>(v0) + sign);
                const int32_t t1 = v0 >> 1;
                const uint32_t t4 = static_cast<uint32_t>(t1) << 1;
                const uint32_t mid = ((t4 + static_cast<uint32_t>(t1)) << 3) + a0;
                const uint32_t entryName = field<uint32_t>(gptr<void>(mid + 4u), 0);
                int32_t v1;
                int32_t t3 = 0;
                for (;; ++t3)
                {
                    const int32_t c3 = lb(entryName + static_cast<uint32_t>(t3));
                    v1 = 0;
                    if ((a1 ^ t3) != 0)
                        v1 = -1; // MOVN: the entry name ended before the component did
                    if (c3 == 0)
                        break;
                    v1 = 1; // the component ended first
                    if (a1 == t3)
                        break;
                    const int32_t c = lb(s2 + static_cast<uint32_t>(t3));
                    const bool entryLess = c3 < c;
                    if (c < c3)
                        break;
                    v1 = -1;
                    if (entryLess)
                        break;
                }
                if (v1 == 0)
                {
                    a2 = mid;
                    break;
                }
                if (v1 < 0)
                    a0 = mid + 0x18u;
                else
                    t5 = mid;
                if (!(a0 < t5))
                {
                    a2 = 0u;
                    break;
                }
            }
        }
        if (a2 == 0u || field<uint32_t>(gptr<void>(a2), 0) != 1u)
        {
            g.w(V0, 0u);
            g.leave(0x1f8u);
            return 0u;
        }
        const uint32_t a3 = s3 + static_cast<uint32_t>(a1);
        if (a3 == s5)
        {
            const uint32_t base = field<uint32_t>(gptr<void>(kData_PathTableBase), 0);
            const uint32_t first = field<uint32_t>(gptr<void>(a2), 0xc);
            field<uint32_t>(out, 0) = base + (((first << 1) + first) << 3);
            field<uint32_t>(out, 4) = field<uint32_t>(gptr<void>(a2), 8);
            g.w(V0, 1u);
            g.leave(0x1f8u);
            return 1u;
        }
        if (t8 == 0u)
        {
            g.w(V0, 0u);
            g.leave(0x1f8u);
            return 0u;
        }
        const uint32_t child = field<uint32_t>(gptr<void>(a2), 0xc);
        const uint32_t base = field<uint32_t>(gptr<void>(kData_PathTableBase), 0);
        s2 = s2 + static_cast<uint32_t>(a1) + 1u;
        s0 = field<uint32_t>(gptr<void>(a2), 8);
        s3 = a3 + 1u;
        s1 = base + (((child << 1) + child) << 3);
    }
}
GA2_END_DISC_NS
