// Axl VIF packet builders for vertex arrays (N5, group C). Both walk an array of 0x70 byte vertex records (mesh +8, count at
// +0xc) and append four UNPACK blocks per batch (positions as raw words, two 16 bit fixed point values per word scaled by 4096,
// two raw words, four bytes per word) between a header and a footer to the buffer whose write pointer is the guest word cursor.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    // The float to unsigned word conversion the original open codes: c.le.s 2^31 <= f, then cvt.w.s of f - 2^31 with bit 31 set,
    // else a plain cvt.w.s (saturating).
    uint32_t f2u(float f)
    {
        if (2147483648.0f <= f)
        {
            const float g = f - 2147483648.0f;
            return static_cast<uint32_t>(::ga2::cvtWS(g)) | 0x80000000u;
        }
        return static_cast<uint32_t>(::ga2::cvtWS(f));
    }

    // The vertex's two scaled halfword words: (f[0x14]*4096 << 16 | f[0x10]*4096 & 0xffff, f[0x1c]*4096 << 16 | f[0x18]*4096 & 0xffff).
    void packScaled(uint32_t e, uint32_t &w0, uint32_t &w1)
    {
        const gptr<void> v(e);
        const uint32_t a = f2u(field<float>(v, 0x14) * 4096.0f);
        const uint32_t b = f2u(field<float>(v, 0x10) * 4096.0f);
        const uint32_t c = f2u(field<float>(v, 0x1c) * 4096.0f);
        const uint32_t d = f2u(field<float>(v, 0x18) * 4096.0f);
        w0 = (a << 16) | (b & 0xffffu);
        w1 = (c << 16) | (d & 0xffffu);
    }

    // The vertex's colour word: f[0x2c] << 24 | f[0x20] & 0xff | (f[0x24] & 0xff) << 8 | (f[0x28] & 0xff) << 16.
    uint32_t packBytes(uint32_t e)
    {
        const gptr<void> v(e);
        const uint32_t a = f2u(field<float>(v, 0x2c));
        const uint32_t b = f2u(field<float>(v, 0x20));
        const uint32_t c = f2u(field<float>(v, 0x24));
        const uint32_t d = f2u(field<float>(v, 0x28));
        return (a << 24) | (b & 0xffu) | ((c & 0xffu) << 8) | ((d & 0xffu) << 16);
    }

    struct Out
    {
        uint32_t cur;
        void put(uint32_t w)
        {
            *gptr<uint32_t>(cur) = w;
            cur += 4u;
        }
    };
}

// orig zettai 0x0023da78, mugen-1 0x002574f8, mugen-2 0x0023f528, eigou-1 0x002641f8, eigou-2 0x00258568; cluster 4925
// Emits the vertices of mesh in batches of at most 63 (each batch starts at the last vertex of the one before: the next batch's
// first index is the previous batch's last), each batch as: header (0x01000404, 0x6c018000, mesh word +4, 0, batch number, count,
// 0x01000104, count<<16 | 0x68008001), UNPACK 0x68008001 (words +0, +4, +8 of each vertex), 0x6d008002 (scaled halfword pairs
// of +0x14/+0x10 and +0x1c/+0x18), 0x64008003 (words +0x30, +0x34), 0x6e00c004 (colour bytes from the floats at +0x2c, +0x20, +0x24,
// +0x28) and a footer (0x01000404 and 0x14000000 for the first batch when flag is 0, else 0x17000000). The cursor word at
// *cursorPtr is advanced as the buffer fills. Names the original's own file hint (axl_axo_to_plg_default_01, a gap file) only as
// context; the primitive type the GIF tag selects is not decoded here.
// UNVERIFIED: the "t5 != 0" guards before the element loops (kept as the original has them) are never false: a batch always has at
// least one vertex.
void Axl_EmitVifVertexBatches(gptr<uint32_t> cursorPtr, gptr<void> mesh, int32_t flag)
{
    uint32_t t6 = field<uint32_t>(mesh, 0xc);
    uint32_t s0 = 0u; // batch number
    uint32_t t7 = 0u; // first vertex of the batch
    uint32_t a2 = static_cast<uint32_t>(flag);
    if (t6 == 0u)
        return;
    Out o;
    o.cur = *cursorPtr;
    do
    {
        const uint32_t t5 = (t6 < 0x40u) ? t6 : 0x3fu;
        const uint32_t t4 = t5 << 16;
        o.put(0x01000404u);
        o.put(0x6c018000u);
        o.put(field<uint32_t>(mesh, 4));
        o.put(0u);
        o.put(s0);
        o.put(t5);
        o.put(0x01000104u);
        o.put(t4 | 0x68008001u);
        const uint32_t base = field<uint32_t>(mesh, 8);
        uint32_t t2;
        if (t5 != 0u)
        {
            uint32_t e = t7 * 0x70u + base;
            for (t2 = 0; t2 < t5; ++t2)
            {
                o.put(field<uint32_t>(gptr<void>(e), 0x0));
                o.put(field<uint32_t>(gptr<void>(e), 0x4));
                o.put(field<uint32_t>(gptr<void>(e), 0x8));
                e += 0x70u;
            }
        }
        o.put(0x8002u | t4 | 0x6d000000u);
        if (t5 != 0u)
        {
            uint32_t e = t7 * 0x70u + field<uint32_t>(mesh, 8);
            for (t2 = 0; t2 < t5; ++t2)
            {
                uint32_t w0, w1;
                packScaled(e, w0, w1);
                o.put(w0);
                o.put(w1);
                e += 0x70u;
            }
        }
        o.put(t4 | 0x64008003u);
        if (t5 != 0u)
        {
            uint32_t e = t7 * 0x70u + field<uint32_t>(mesh, 8);
            for (t2 = 0; t2 < t5; ++t2)
            {
                o.put(field<uint32_t>(gptr<void>(e), 0x30));
                o.put(field<uint32_t>(gptr<void>(e), 0x34));
                e += 0x70u;
            }
        }
        o.put(4u | 0xc000u | t4 | 0x6e000000u);
        uint32_t t4i = t7;
        if (t5 != 0u)
        {
            uint32_t e = t7 * 0x70u + field<uint32_t>(mesh, 8);
            for (t2 = 0; t2 < t5; ++t2)
            {
                o.put(packBytes(e));
                e += 0x70u;
                t4i += 1u;
            }
        }
        o.put(0x01000404u);
        if (a2 == 0u)
        {
            o.put(0x14000000u);
            a2 = 1u;
        }
        else
        {
            o.put(0x17000000u);
        }
        t6 = t6 - t5;
        t7 = t4i - 1u;
        if (t6 != 0u)
            t6 = t6 + 1u;
        s0 += 1u;
    } while (t6 != 0u);
    *cursorPtr = o.cur;
}

// orig zettai 0x0023dec0, mugen-1 0x00257940, mugen-2 0x0023f970, eigou-1 0x00264640, eigou-2 0x002589b0; cluster 4926
// The fan variant: needs at least 3 vertices. Vertex 0 (the fan centre) and the last vertex of the previous batch (vertex 1 for the
// first) lead every batch of at most 61 further vertices (count + 2 in the header, batch number at +0x10, (batch & 1) << 5 at +0xc);
// the UNPACK blocks are as in Axl_EmitVifVertexBatches (0x6c008001 with 4 words per vertex, 0x6d008002, 0x64008003, 0x6e00c004) with the
// two leading vertices first. Footer as there (flag 0: 0x14000000 and the flag is taken as set, else 0x17000000).
// UNVERIFIED: the "t5 != 0" guards before the element loops are never false (a batch has at least one vertex besides the leads).
void Axl_EmitVifVertexFanBatches(gptr<uint32_t> cursorPtr, gptr<void> mesh, int32_t flag)
{
    uint32_t t7 = field<uint32_t>(mesh, 0xc);
    if (t7 < 3u)
        return;
    const uint32_t base0 = field<uint32_t>(mesh, 8);
    uint32_t lead[2];
    lead[0] = base0;
    lead[1] = base0 + 0x70u;
    const uint32_t t9 = base0 + 0xe0u;
    t7 = t7 - 2u;
    uint32_t t8 = 0u; // batch number
    uint32_t s0 = static_cast<uint32_t>(flag);
    if (t7 == 0u) // UNVERIFIED: never taken, the count is at least 3 here so t7 >= 1
        return;
    uint32_t off = 0u; // the original keeps four registers (s2..s5) that all start at 0 and grow by 0x3c per batch
    Out o;
    o.cur = *cursorPtr;
    do
    {
        const uint32_t t5 = (t7 < 0x3eu) ? t7 : 0x3du;
        const uint32_t t0 = t5 + 2u;
        const uint32_t t6 = t0 << 16;
        o.put(0x01000404u);
        o.put(0x6c018000u);
        o.put(field<uint32_t>(mesh, 4));
        o.put((t8 & 1u) << 5);
        o.put(t8);
        o.put(t0);
        o.put(0x01000104u);
        o.put(t6 | 0x6c008001u);
        uint32_t t2;
        for (t2 = 0; t2 < 2u; ++t2)
        {
            const gptr<void> e(lead[t2]);
            o.put(field<uint32_t>(e, 0x0));
            o.put(field<uint32_t>(e, 0x4));
            o.put(field<uint32_t>(e, 0x8));
            o.put(field<uint32_t>(e, 0xc));
        }
        if (t5 != 0u)
        {
            uint32_t e = (off + t8) * 0x70u + t9;
            for (t2 = 0; t2 < t5; ++t2)
            {
                o.put(field<uint32_t>(gptr<void>(e), 0x0));
                o.put(field<uint32_t>(gptr<void>(e), 0x4));
                o.put(field<uint32_t>(gptr<void>(e), 0x8));
                o.put(field<uint32_t>(gptr<void>(e), 0xc));
                e += 0x70u;
            }
        }
        o.put(0x8002u | t6 | 0x6d000000u);
        for (t2 = 0; t2 < 2u; ++t2)
        {
            uint32_t w0, w1;
            packScaled(lead[t2], w0, w1);
            o.put(w0);
            o.put(w1);
        }
        if (t5 != 0u)
        {
            uint32_t e = (off + t8) * 0x70u + t9;
            for (t2 = 0; t2 < t5; ++t2)
            {
                uint32_t w0, w1;
                packScaled(e, w0, w1);
                o.put(w0);
                o.put(w1);
                e += 0x70u;
            }
        }
        o.put(t6 | 0x64008003u);
        for (t2 = 0; t2 < 2u; ++t2)
        {
            const gptr<void> e(lead[t2]);
            o.put(field<uint32_t>(e, 0x30));
            o.put(field<uint32_t>(e, 0x34));
        }
        if (t5 != 0u)
        {
            uint32_t e = (off + t8) * 0x70u + t9;
            for (t2 = 0; t2 < t5; ++t2)
            {
                o.put(field<uint32_t>(gptr<void>(e), 0x30));
                o.put(field<uint32_t>(gptr<void>(e), 0x34));
                e += 0x70u;
            }
        }
        o.put(4u | 0xc000u | t6 | 0x6e000000u);
        for (t2 = 0; t2 < 2u; ++t2)
            o.put(packBytes(lead[t2]));
        if (t5 != 0u)
        {
            uint32_t e = (off + t8) * 0x70u + t9;
            for (t2 = 0; t2 < t5; ++t2)
            {
                o.put(packBytes(e));
                e += 0x70u;
            }
        }
        o.put(0x01000404u);
        if (s0 == 0u)
        {
            o.put(0x14000000u);
            s0 = 1u;
        }
        else
        {
            o.put(0x17000000u);
        }
        t8 += 1u;
        t7 = t7 - t5;
        off += 0x3cu;
        lead[1] = t8 * 0x1ab0u + t9 - 0x70u;
    } while (t7 != 0u);
    *cursorPtr = o.cur;
}
GA2_END_DISC_NS
