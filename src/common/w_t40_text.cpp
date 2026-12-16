// t40: Shift-JIS text helpers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t40.h"
#include "ga2/field.h"
#include "w_t40_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t40;

// orig zettai 0x10a2c8, mugen-1 0x10a328, mugen-2 0x10a348, eigou-1 0x10a328, eigou-2 0x10a328; cluster C00172
// Copies the NUL-terminated text at src into dst, turning every '\' into '/' and keeping Shift-JIS lead/trail pairs
// (C00189 tells the lead bytes) untouched. count is the capacity of dst including the terminator: running out of room
// returns -1 (without terminating), otherwise the terminator is stored and the length returned. A capacity of zero or
// less (the whole register is tested) returns -1.
int32_t Sjis_CopyPathSlashes_C00172(gptr<char> dst, gptr<const char> src, int64_t count)
{
    Entry g(kAddr_Sjis_CopyPathSlashes_C00172, 0x40);
    if (!(count > 0))
    {
        g.put(V0, ~0ull);
        g.leave(0x100u);
        return -1;
    }
    int32_t length = 0;
    uint32_t in = src.addr;
    bool first = true;
    while (static_cast<int8_t>(field<uint8_t>(gptr<void>(in), 0)) != 0)
    {
        if (!first)
            g.backedge(0xd0u, 0x50u);
        first = false;
        const uint32_t lead = field<uint8_t>(gptr<void>(in), 0);
        g.put(A0, lead);
        uint64_t ep = g.call(0x50u, kAddr_Sjis_IsLeadByte, 0x58u);
        const uint32_t isLead = Sjis_IsLeadByte(lead);
        if (!g.resume(ep))
            return 0;
        const int32_t next = static_cast<int32_t>(static_cast<uint32_t>(length) + 1u);
        const int32_t next2 = static_cast<int32_t>(static_cast<uint32_t>(length) + 2u);
        const uint32_t out = dst.addr + static_cast<uint32_t>(length);
        if (isLead != 0u)
        {
            if (!(static_cast<int64_t>(next2) < count))
            {
                g.put(V0, ~0ull);
                g.leave(0x100u);
                return -1;
            }
            field<uint8_t>(gptr<void>(out), 0) = field<uint8_t>(gptr<void>(in), 0);
            field<uint8_t>(gptr<void>(out), 1) = field<uint8_t>(gptr<void>(in), 1);
            in += 2u;
            length = next2;
        }
        else
        {
            if (!(static_cast<int64_t>(next) < count))
            {
                g.put(V0, ~0ull);
                g.leave(0x100u);
                return -1;
            }
            const int8_t signedByte = static_cast<int8_t>(field<uint8_t>(gptr<void>(in), 0));
            const uint8_t byte = field<uint8_t>(gptr<void>(in), 0);
            in += 1u;
            field<uint8_t>(gptr<void>(out), 0) = signedByte == 0x5c ? 0x2fu : byte;
            length = next;
        }
    }
    field<uint8_t>(gptr<void>(dst.addr + static_cast<uint32_t>(length)), 0) = 0u;
    g.put32(V0, static_cast<uint32_t>(length));
    g.leave(0x100u);
    return length;
}

// orig zettai 0x109e90, mugen-1 0x109ef0, mugen-2 0x109f10, eigou-1 0x109ef0, eigou-2 0x109ef0; cluster C00169
// Builds a device-relative path in dst (capacity cap): the 6-character device prefix (the string at
// kData_Str_C00169_prefix, 7 bytes with its NUL, copied to a local) is taken from src when src starts with it and is
// written first otherwise; the rest of src is copied with upper case letters lowered, '\' turned into '/' and Shift-JIS
// pairs kept. Returns the length, or -1 when the capacity runs out (cap is tested as a whole register: SLTIU against 7,
// SLT against the running length). Sibling of C00170 (which upper-cases and appends ";1").
int32_t Common_BuildLowerPath_C00169(gptr<char> dst, gptr<const char> src, int64_t cap)
{
    Entry g(kAddr_Common_BuildLowerPath_C00169, 0x50);
    ::ga2::GuestFrame frame(0x50); // the original's frame; the 7-byte local is at sp + 0
    const uint32_t local = frame.addr();
    const uint32_t out = dst.addr;
    uint32_t in = src.addr;
    for (uint32_t i = 0; i != 7u; ++i)
        field<uint8_t>(gptr<void>(local), i) = field<uint8_t>(gptr<void>(kData_Str_C00169_prefix), i);

    g.put32(A0, in);
    g.put32(A1, local);
    g.put32(A2, 6u);
    uint64_t ep = g.call(0x64u, kAddr_Libc_strncmp, 0x6cu);
    const int32_t same = Libc_strncmp(gptr<const uint8_t>(in), gptr<const uint8_t>(local), 6u);
    if (!g.resume(ep))
        return -1;
    const bool small = static_cast<uint64_t>(cap) < 7u;
    if (same != 0)
    {
        if (small)
            goto fail;
        g.put32(A0, out);
        g.put32(A1, local);
        ep = g.call(0xb0u, kAddr_Libc_strcpy, 0xb8u);
        Libc_strcpy(gptr<char>(out), gptr<const char>(local));
        if (!g.resume(ep))
            return -1;
    }
    else
    {
        if (small)
            goto fail;
        g.put32(A0, out);
        g.put32(A1, in);
        g.put32(A2, 6u);
        ep = g.call(0x8cu, kAddr_Libc_strncpy, 0x94u);
        Libc_strncpy(gptr<char>(out), gptr<const char>(in), 6u);
        if (!g.resume(ep))
            return -1;
        in += 6u;
    }
    {
        int32_t length = 6;
        bool first = true;
        while (static_cast<int8_t>(field<uint8_t>(gptr<void>(in), 0)) != 0)
        {
            if (!first)
                g.backedge(0x170u, 0xd0u);
            first = false;
            const uint32_t c = field<uint8_t>(gptr<void>(in), 0);
            g.put32(A0, c);
            ep = g.call(0xd0u, kAddr_Sjis_IsLeadByte, 0xd8u);
            const uint32_t lead = Sjis_IsLeadByte(c);
            if (!g.resume(ep))
                return -1;
            if (lead != 0u)
            {
                const int32_t next = static_cast<int32_t>(static_cast<uint32_t>(length) + 2u);
                if (!(static_cast<int64_t>(next) < cap))
                    goto fail;
                const uint32_t at = out + static_cast<uint32_t>(length);
                field<uint8_t>(gptr<void>(at), 0) = field<uint8_t>(gptr<void>(in), 0);
                field<uint8_t>(gptr<void>(at), 1) = field<uint8_t>(gptr<void>(in), 1);
                length = next;
                in += 2u;
            }
            else
            {
                const int32_t next = static_cast<int32_t>(static_cast<uint32_t>(length) + 1u);
                if (!(static_cast<int64_t>(next) < cap))
                    goto fail;
                const uint32_t at = out + static_cast<uint32_t>(length);
                if (c - 0x41u < 0x1au)
                    field<uint8_t>(gptr<void>(at), 0) = static_cast<uint8_t>(c + 0x20u);
                else if (static_cast<int8_t>(c) == 0x5c)
                    field<uint8_t>(gptr<void>(at), 0) = 0x2fu;
                else
                    field<uint8_t>(gptr<void>(at), 0) = static_cast<uint8_t>(c);
                length = next;
                in += 1u;
            }
        }
        field<uint8_t>(gptr<void>(out + static_cast<uint32_t>(length)), 0) = 0u;
        g.put32(V0, static_cast<uint32_t>(length));
        g.leave(0x1a0u);
        return length;
    }
fail:
    g.put(V0, ~0ull);
    g.leave(0x1a0u);
    return -1;
}
GA2_END_DISC_NS
