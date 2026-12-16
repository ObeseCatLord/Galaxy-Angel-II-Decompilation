// t37: the IDX text parser (C00233): counts the sections and keys of a text, allocates the arrays of the table and
// fills them (types/CIdxRead.h describes the result).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t37.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "w_t37_entry.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using namespace ::ga2t37;

namespace
{
    uint32_t lw(uint32_t addr) { return ::ga2::load<uint32_t>(addr); }
    void sw(uint32_t addr, uint32_t v) { ::ga2::store<uint32_t>(addr, v); }
    int32_t lb(uint32_t addr) { return static_cast<int32_t>(field<int8_t>(gptr<void>(addr), 0)); }
    void sb(uint32_t addr, uint32_t v) { field<uint8_t>(gptr<void>(addr), 0) = static_cast<uint8_t>(v); }

    // The start of the next line: after the first CR or LF, past any run of CRs and LFs, the first other character; 0
    // when the text ends first (the listing's two scanning loops).
    uint32_t nextLine(uint32_t p)
    {
        for (;;)
        {
            const int32_t c = lb(p);
            if (c == 0)
                return 0u;
            if (c == 0x0d || c == 0x0a)
                break;
            p += 1u;
        }
        for (;;)
        {
            const int32_t c = lb(p);
            if (c == 0)
                return 0u;
            if (c == 0x0d)
            {
                p += 1u;
                continue;
            }
            if (c != 0x0a)
                return p;
            p += 1u;
        }
    }

    // h = h * 0x25 + byte over the bytes before the NUL (the table's text hash).
    uint32_t textHash(uint32_t p)
    {
        uint32_t h = 0;
        if (lb(p) != 0)
        {
            do
            {
                h = h * 0x25u + static_cast<uint32_t>(field<uint8_t>(gptr<void>(p), 0));
                p += 1u;
            } while (lb(p) != 0);
        }
        return h;
    }
}

// orig zettai 0x0010e258, mugen-1 0x0010e2c0, mugen-2 0x0010e2d8, eigou-1 0x0010e2c0, eigou-2 0x0010e2c0; cluster C00233
// Parses the text (modified in place: NULs at the ends of names, keys and values) into the IdxData at self->data:
// a first pass over the lines counts the sections ("[name]", Common_FindSectionName) and the key lines
// (Common_ParseKeyValueLine); the section array (12 bytes each, +8) and key array (20 bytes each, +0xc) are allocated
// from the default heap (C00023 when bit 2 of self->flags is set, C00022 otherwise, with the file string and the lines
// of the original) and the counts stored at +0x10 and +0x14; a second pass fills them: a section holds the name's
// hash, the name and the index of its first key, a key holds the hash, the number after '#' (strtol base 10) or -1, the
// key, the value and the value length. A line is scanned to its end before its strings are terminated.
void Common_ParseIdxText_C00233(gptr<::ga2::types::CIdxRead> self, gptr<char> text)
{
    T37Entry g(kAddr_Common_ParseIdxText_C00233, 0x60);
    ::ga2::GuestFrame frame(0x60); // the original's locals: +0 value pointer, +4 length of name/key, +8 value length
    const uint32_t local = frame.addr();
    const gptr<int32_t> lenSlot = frame.ptr<int32_t>(4);
    const gptr<gptr<const char>> valueSlot = frame.ptr<gptr<const char>>(0);
    const gptr<int32_t> valueLenSlot = frame.ptr<int32_t>(8);
    const uint32_t s5 = self.addr;
    const uint32_t s7 = text.addr;
    uint64_t ep;

    // calls
    const auto findSection = [&](uint32_t line, uint32_t site) -> uint32_t {
        g.w(A0, line);
        g.w(A1, local + 4u);
        ep = g.begin(site, kAddr_Common_FindSectionName, site + 8u);
        const uint32_t r = Common_FindSectionName(gptr<const char>(line), lenSlot).addr;
        return r;
    };
    const auto parseKey = [&](uint32_t line, uint32_t site) -> uint32_t {
        g.w(A0, line);
        g.w(A1, local + 4u);
        g.w(A2, local);
        g.w(A3, local + 8u);
        ep = g.begin(site, kAddr_Common_ParseKeyValueLine, site + 8u);
        const uint32_t r =
            Common_ParseKeyValueLine(gptr<const char>(line), lenSlot, valueSlot, valueLenSlot).addr;
        return r;
    };

    int32_t s3 = 0, s4 = 0;
    uint32_t s0 = s7;
    for (;;)
    {
        const uint32_t sectionName = findSection(s0, 0x48u);
        if (!g.resume(ep))
            return;
        if (sectionName != 0u)
            s3 += 1;
        else
        {
            const uint32_t key = parseKey(s0, 0x70u);
            if (!g.resume(ep))
                return;
            if (key != 0u)
                s4 += 1;
        }
        s0 = nextLine(s0);
        if (s0 == 0u)
            break;
    }
    const uint32_t s2 = lw(s5 + 0xc);
    const bool fromHeap2 = (lw(s5 + 4) & 4u) != 0u;
    const gptr<void> heap(kData_Obj_DefaultHeap);
    const gptr<const char> file(kData_Str_C00233_file);
    const auto allocate = [&](bool second, uint32_t site, uint32_t size, uint32_t line) -> uint32_t {
        g.w(A0, kData_Obj_DefaultHeap);
        g.w(A1, size);
        g.w(A2, 0x10u);
        g.w(A3, 0u);
        g.w(T0, kData_Str_C00233_file);
        g.w(T1, line);
        ep = g.begin(site, second ? kAddr_C00023 : kAddr_C00022, site + 8u);
        return (second ? C00023(heap, sext(size), 0x10u, gptr<const char>(0), file, line)
                       : C00022(heap, sext(size), 0x10u, gptr<const char>(0), file, line))
            .addr;
    };
    const uint32_t sectionBytes = (static_cast<uint32_t>(s3) * 3u) << 2;
    const uint32_t keyBytes = (static_cast<uint32_t>(s4) * 5u) << 2;
    if (fromHeap2)
    {
        sw(s2 + 8u, allocate(true, 0x150u, sectionBytes, 0x10cu));
        if (!g.resume(ep))
            return;
        sw(s2 + 0xcu, allocate(true, 0x178u, keyBytes, 0x10du));
        if (!g.resume(ep))
            return;
    }
    else
    {
        sw(s2 + 8u, allocate(false, 0x1b4u, sectionBytes, 0x111u));
        if (!g.resume(ep))
            return;
        sw(s2 + 0xcu, allocate(false, 0x1dcu, keyBytes, 0x112u));
        if (!g.resume(ep))
            return;
    }
    sw(s2 + 0x10u, static_cast<uint32_t>(s3));
    sw(s2 + 0x14u, static_cast<uint32_t>(s4));

    uint32_t sectionOffset = 0, keyOffset = 0;
    int32_t sectionIndex = 0, keyIndex = 0;
    (void)sectionIndex;
    s3 = 0;
    s4 = 0;
    s0 = s7;
    (void)keyIndex;
    for (;;)
    {
        const uint32_t name = findSection(s0, 0x208u);
        if (!g.resume(ep))
            return;
        if (name != 0u)
        {
            const uint32_t next = nextLine(s0);
            sb(name + static_cast<uint32_t>(*lenSlot), 0u);
            const uint32_t entry = static_cast<uint32_t>(sectionOffset) + lw(lw(s5 + 0xc) + 8u);
            sw(entry + 4u, name);
            sw(entry + 8u, static_cast<uint32_t>(s4));
            sw(entry, textHash(name));
            sectionOffset += 0xcu;
            s0 = next;
        }
        else
        {
            const uint32_t key = parseKey(s0, 0x320u);
            if (!g.resume(ep))
                return;
            if (key != 0u)
            {
                const uint32_t next = nextLine(s0);
                s0 = next;
                sb(key + static_cast<uint32_t>(*lenSlot), 0u);
                const uint32_t value = lw(local);
                sb(value + lw(local + 8u), 0u);
                const uint32_t data = lw(s5 + 0xc);
                const uint32_t entry = keyOffset + lw(data + 0xc);
                sw(entry + 0xcu, value);
                sw(entry + 0x10u, lw(local + 8u));
                sw(entry + 8u, key);
                if (lb(key) == 0x23)
                {
                    g.w(A0, key + 1u);
                    g.w(A1, 0u);
                    g.w(A2, 10u);
                    ep = g.begin(0x410u, kAddr_Libc_strtol, 0x418u);
                    const int64_t id = Libc_strtol(gptr<const char>(key + 1u), gptr<gptr<const char>>(0), 10);
                    if (!g.resume(ep))
                        return;
                    sw(keyOffset + lw(lw(s5 + 0xc) + 0xc) + 4u, static_cast<uint32_t>(id));
                }
                else
                    sw(entry + 4u, 0xffffffffu);
                sw(keyOffset + lw(lw(s5 + 0xc) + 0xc), textHash(key));
                keyOffset += 0x14u;
                s4 += 1;
            }
            else
                s0 = nextLine(s0);
        }
        if (s0 == 0u)
            break;
    }
    g.leave(0x550u);
}
GA2_END_DISC_NS
