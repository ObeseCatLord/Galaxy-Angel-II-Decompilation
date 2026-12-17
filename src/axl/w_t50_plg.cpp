// Axl plg vertex packet builders of wave t50 (cluster file gap/axl/plg_default_to_plg_multitex): two chunked writers that
// convert a vertex array (stride 0x70) into several VIF unpack sections per chunk. The sections that both functions share are
// helpers here; they follow the listings' loops (the write cursor word is kept in a local pointer and stored back where the
// original stores it). Names are descriptive.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    // The address of vertex `index` (a 32 bit wrapping count) of the array at `rec + 8`: ((index * 7) << 4) + array.
    inline uint32_t vertexAt(uint32_t array, uint32_t index) { return ((index << 3) - index) * 16u + array; }

    // x as the original converts it: CVT.W.S, and for x >= 2^31 (c.le.s 0x4F000000, x) the conversion of x - 2^31 with bit 31
    // set. `scale` is 1 or 0x45800000 (4096.0) multiplied in first (mul.s).
    inline uint32_t fixedOf(float x)
    {
        const float k2p31 = ::ga2::floatFromBits(0x4f000000u);
        if (k2p31 <= x)
        {
            const float y = x - k2p31;
            return static_cast<uint32_t>(::ga2::cvtWS(y)) | 0x80000000u;
        }
        return static_cast<uint32_t>(::ga2::cvtWS(x));
    }
    inline uint32_t fixedScaled(float x)
    {
        const float k4096 = ::ga2::floatFromBits(0x45800000u);
        return fixedOf(x * k4096);
    }

    // The four-word copy loop: the first four words of each vertex to the cursor (16 bytes each). Returns the new cursor.
    uint32_t copyFourWords(uint32_t cursorWord, uint32_t dst, uint32_t src, uint32_t count)
    {
        uint32_t t1 = dst;
        uint32_t t0 = src;
        uint32_t t3 = 0u;
        bool again;
        do
        {
            uint32_t v0 = at<uint32_t>(t0);
            t3 += 1u;
            again = t3 < count;
            at<uint32_t>(t1) = v0;
            t1 += 4u;
            const uint32_t a0 = t1;
            uint32_t v1 = at<uint32_t>(t0 + 4u);
            t1 = a0 + 0xcu;
            at<uint32_t>(a0) = v1;
            v0 = at<uint32_t>(t0 + 8u);
            at<uint32_t>(a0 + 4u) = v0;
            v1 = at<uint32_t>(t0 + 0xcu);
            t0 += 0x70u;
            at<uint32_t>(a0 + 8u) = v1;
        } while (again);
        at<uint32_t>(cursorWord) = t1;
        return t1;
    }

    // Two fixed point words per vertex: ((fixed(v[a] * 4096) << 16) | (fixed(v[b] * 4096) & 0xffff)) and the same for (c, d).
    // The cursor word is stored back after the first and the second word of every vertex. Returns the new cursor.
    uint32_t fixedPairs(uint32_t cursorWord, uint32_t vertex, uint32_t count, uint32_t offA, uint32_t offB, uint32_t offC,
                        uint32_t offD)
    {
        uint32_t a1 = vertex;
        uint32_t t2 = 0u;
        uint32_t a0;
        bool again;
        do
        {
            a0 = at<uint32_t>(cursorWord);
            const uint32_t first = fixedScaled(at<float>(a1 + offA)) << 16;
            const uint32_t second = fixedScaled(at<float>(a1 + offB)) & 0xffffu;
            const float c = at<float>(a1 + offC);
            at<uint32_t>(a0) = first | second;
            a0 += 4u;
            const uint32_t a3 = a0 + 4u;
            at<uint32_t>(cursorWord) = a0;
            const uint32_t third = fixedScaled(c) << 16;
            const uint32_t fourth = fixedScaled(at<float>(a1 + offD)) & 0xffffu;
            a1 += 0x70u;
            t2 += 1u;
            again = t2 < count;
            at<uint32_t>(cursorWord) = a3;
            at<uint32_t>(a0) = third | fourth;
        } while (again);
        return a0 + 4u;
    }

    // One packed word per vertex from the floats at +0x2c, +0x20, +0x24 and +0x28 (converted without the 4096 scale):
    // (fixed(+0x2c) << 24) | (fixed(+0x20) & 0xff) | ((fixed(+0x24) & 0xff) << 8) | ((fixed(+0x28) & 0xff) << 16).
    void packedBytes(uint32_t cursorWord, uint32_t vertex, uint32_t count)
    {
        uint32_t a0 = vertex;
        uint32_t t3 = 0u;
        bool again;
        do
        {
            uint32_t t0 = at<uint32_t>(cursorWord);
            const uint32_t a1 = fixedOf(at<float>(a0 + 0x2cu)) << 24;
            const uint32_t b = fixedOf(at<float>(a0 + 0x20u)) & 0xffu; // the original's andi 0xFF after the OR of bit 31
            const uint32_t t1 = a1 | b;
            const uint32_t c = (fixedOf(at<float>(a0 + 0x24u)) & 0xffu) << 8;
            const uint32_t d = (fixedOf(at<float>(a0 + 0x28u)) & 0xffu) << 16;
            a0 += 0x70u;
            t3 += 1u;
            again = t3 < count;
            at<uint32_t>(t0) = t1 | (c | d);
            t0 += 4u;
            at<uint32_t>(cursorWord) = t0;
        } while (again);
    }

    // The end word of a chunk: 0x17000000 when the flag is not 0; otherwise 0x14000000 and the flag becomes 1.
    inline void endWord(uint32_t cursorWord, uint64_t &flag)
    {
        uint32_t a0 = at<uint32_t>(cursorWord);
        at<uint32_t>(a0) = 0x01000404u;
        a0 += 4u;
        at<uint32_t>(cursorWord) = a0;
        uint32_t v1;
        if (flag != 0u)
        {
            v1 = a0 + 4u;
            at<uint32_t>(a0) = 0x17000000u;
        }
        else
        {
            v1 = a0 + 4u;
            at<uint32_t>(a0) = 0x14000000u;
            flag = 1u;
        }
        at<uint32_t>(cursorWord) = v1;
    }
}

// orig zettai 0x0023f790, mugen-1 0x002592d0, mugen-2 0x00241240, eigou-1 0x00265fd0, eigou-2 0x0025a340; cluster C04948
// Descriptive name: appends vertex packets for the record `rec` (+4: a word for each chunk header, +8: the vertex array,
// stride 0x70, +0xc: the vertex count) to the buffer whose write cursor word is at `cursor`, for mode 1 or 2 (mode - 1 is a
// 32 bit unsigned compare, but "mode is 1" tests the whole register); any other mode writes nothing. Chunks of at most 0x2a
// vertices (every chunk after the first repeats the last two vertices of the one before, 2 more in the count); each chunk is
// a header (0x01000404, 0x6c018000, rec[4], 0, chunk index, count, 0x01000104, count << 16 | 0x6c008001), the first four
// words of the vertices, then unpack sections: +0x14/+0x10/+0x1c/+0x18 of each vertex as 4096-scaled fixed point halfwords
// (0x6d008002), +0x30/+0x34 of each vertex (0x64008003; mode 1) or +0x30/+0x34/+0x40/+0x44 (0x6c008003; mode 2), the packed
// bytes of +0x2c/+0x20/+0x24/+0x28 (0x6e00c004) and a closing word 0x01000404, 0x17000000 for a flag that is not 0 (the whole
// register), else 0x14000000 for the first chunk, which sets the flag to 1. The other entry point in the cluster's bytes
// (+0x570, a constant initialiser) is a separate routine.
void Axl_BuildPlgVertexPackets_C04948(::ga2::gptr<void> cursor, ::ga2::gptr<void> rec, uint64_t flag, int64_t mode)
{
    const uint32_t t2 = cursor.addr;
    const uint32_t t8 = rec.addr;
    const uint64_t s0 = static_cast<uint64_t>(mode);
    if (!(static_cast<uint32_t>(s0) - 1u < 2u)) // addiu s0, -1 (32 bit) then sltiu 2
        return;
    uint32_t t9 = at<uint32_t>(t8 + 0xcu);
    uint64_t a2 = 0u; // the chunk index (delay slot of the branch on t9)
    if (t9 == 0u)
        return;
    uint64_t a3 = flag;
    uint32_t s4 = 0u, s5 = 0u, s3 = 0u, s2 = 0u, s1 = 0u;
    do
    {
        uint32_t v1 = at<uint32_t>(t2);
        const bool fits = t9 < 0x2bu;
        at<uint32_t>(v1) = 0x01000404u;
        v1 += 4u;
        const uint32_t t6 = a2 != 0u ? 2u : 0u;
        uint32_t t5 = fits ? t9 : 0x2au;
        at<uint32_t>(v1) = 0x6c018000u;
        t5 += t6;
        const uint32_t t7 = t5 << 16;
        const uint32_t t0 = v1 + 0x1cu;
        at<uint32_t>(v1 + 4u) = at<uint32_t>(t8 + 4u);
        at<uint32_t>(v1 + 0x14u) = 0x01000104u;
        at<uint32_t>(v1 + 0x18u) = t7 | 0x8001u | 0x6c000000u;
        at<uint32_t>(v1 + 8u) = 0u;
        at<uint32_t>(v1 + 0xcu) = static_cast<uint32_t>(a2);
        at<uint32_t>(v1 + 0x10u) = t5;
        at<uint32_t>(t2) = t0;
        if (t5 != 0u)
            copyFourWords(t2, t0, vertexAt(at<uint32_t>(t8 + 8u), s1 - t6), t5);

        // +0x148: the fixed point section
        uint32_t v0 = at<uint32_t>(t2);
        at<uint32_t>(v0) = t7 | 0x8002u | 0x6d000000u;
        v0 += 4u;
        at<uint32_t>(t2) = v0;
        if (t5 != 0u)
            fixedPairs(t2, vertexAt(at<uint32_t>(t8 + 8u), s2 - t6), t5, 0x14u, 0x10u, 0x1cu, 0x18u);

        uint32_t t4;
        if (s0 == 1u)
        {
            v0 = at<uint32_t>(t2);
            at<uint32_t>(v0) = 0x8003u | t7 | 0x64000000u;
            v0 += 4u;
            at<uint32_t>(t2) = v0;
            t4 = 4u;
            if (t5 != 0u)
            {
                uint32_t t0v = vertexAt(at<uint32_t>(t8 + 8u), s3 - t6);
                uint32_t t3 = 0u;
                bool again;
                do
                {
                    const uint32_t w0 = at<uint32_t>(t0v + 0x30u);
                    t3 += 1u;
                    uint32_t at0 = at<uint32_t>(t2);
                    again = t3 < t5;
                    at<uint32_t>(at0) = w0;
                    at0 += 4u;
                    const uint32_t nextCursor = at0 + 4u;
                    const uint32_t w1 = at<uint32_t>(t0v + 0x34u);
                    t0v += 0x70u;
                    at<uint32_t>(t2) = nextCursor;
                    at<uint32_t>(at0) = w1;
                } while (again);
            }
        }
        else
        {
            uint32_t a0 = at<uint32_t>(t2);
            at<uint32_t>(a0) = 0x8003u | t7 | 0x6c000000u;
            t4 = 4u;
            a0 += 4u;
            at<uint32_t>(t2) = a0;
            if (t5 != 0u)
            {
                uint32_t t0v = vertexAt(at<uint32_t>(t8 + 8u), s5 - t6);
                uint32_t t1 = a0;
                uint32_t t3 = 0u;
                bool again;
                do
                {
                    const uint32_t w0 = at<uint32_t>(t0v + 0x30u);
                    t3 += 1u;
                    again = t3 < t5;
                    at<uint32_t>(t1) = w0;
                    t1 += 4u;
                    const uint32_t d = t1;
                    const uint32_t w1 = at<uint32_t>(t0v + 0x34u);
                    t1 = d + 0xcu;
                    at<uint32_t>(d) = w1;
                    const uint32_t w2 = at<uint32_t>(t0v + 0x40u);
                    at<uint32_t>(d + 4u) = w2;
                    const uint32_t w3 = at<uint32_t>(t0v + 0x44u);
                    t0v += 0x70u;
                    at<uint32_t>(d + 8u) = w3;
                } while (again);
                at<uint32_t>(t2) = t1;
            }
        }

        // +0x3a0: the packed byte section
        uint32_t a0 = at<uint32_t>(t2);
        at<uint32_t>(a0) = (t4 | 0xc000u) | t7 | 0x6e000000u;
        a0 += 4u;
        at<uint32_t>(t2) = a0;
        if (t5 != 0u)
            packedBytes(t2, vertexAt(at<uint32_t>(t8 + 8u), s4 - t6), t5);

        endWord(t2, a3);
        const uint32_t consumed = t5 - t6;
        s4 += 0x2au;
        t9 -= consumed;
        s5 += 0x2au;
        s3 += 0x2au;
        s2 += 0x2au;
        s1 += 0x2au;
        a2 += 1u;
    } while (t9 != 0u);
}

// orig zettai 0x00241130, mugen-1 0x0025ad30, mugen-2 0x00242be0, eigou-1 0x00267a30, eigou-2 0x0025bda0; cluster C04973
// Descriptive name: as Axl_BuildPlgVertexPackets_C04948 without the mode and without the two vertex overlap: chunks of at most
// 0x23 vertices (the vertices of a chunk start at 0x23 * chunk index). Each chunk is a header (0x01000404, 0x6c018000, rec[4],
// (chunk index & 1) << 5, chunk index, count, 0x01000106, count << 16 | 0x6c008001), the first four words of the vertices and
// the sections 0x6d008002 (fixed point halfwords of +0x14/+0x10/+0x1c/+0x18), 0x64008003 (+0x30/+0x34), 0x6e00c004 (packed
// bytes of +0x2c/+0x20/+0x24/+0x28), 0x6d008005 (the same fixed point halfwords of +0x54/+0x50/+0x5c/+0x58) and 0x6e00c006
// (bytes of +0x68, +0x60, +0x64, +0x6c packed to (b6c << 26) | (b60 << 2 & 0xff) | (b64 << 10 & 0xfc00) | ((b68 << 2 & 0xff)
// << 16)), then the closing word as in C04948 (flag handled the same way; the whole register is tested).
void Axl_BuildPlgVertexPackets_C04973(::ga2::gptr<void> cursor, ::ga2::gptr<void> rec, uint64_t flag)
{
    const uint32_t t1 = cursor.addr;
    const uint32_t t4 = rec.addr;
    uint64_t t8 = flag;
    uint32_t t7 = at<uint32_t>(t4 + 0xcu);
    uint32_t t6 = 0u;
    if (t7 == 0u)
        return;
    uint32_t s5 = 0u, s2 = 0u, s3 = 0u, s0 = 0u, s1 = 0u, t9 = 0u;
    do
    {
        uint32_t v1 = at<uint32_t>(t1);
        const bool fits = t7 < 0x24u;
        at<uint32_t>(v1) = 0x01000404u;
        v1 += 4u;
        at<uint32_t>(v1) = 0x6c018000u;
        const uint32_t parity = (t6 & 1u) << 5;
        const uint32_t t3 = fits ? t7 : 0x23u;
        const uint32_t t5 = t3 << 16;
        const uint32_t a3 = v1 + 0x1cu;
        at<uint32_t>(v1 + 4u) = at<uint32_t>(t4 + 4u);
        at<uint32_t>(v1 + 8u) = parity;
        at<uint32_t>(v1 + 0x14u) = 0x01000106u;
        at<uint32_t>(v1 + 0x18u) = t5 | 0x6c008001u;
        at<uint32_t>(v1 + 0xcu) = t6;
        at<uint32_t>(v1 + 0x10u) = t3;
        at<uint32_t>(t1) = a3;
        if (t3 != 0u)
            copyFourWords(t1, a3, vertexAt(at<uint32_t>(t4 + 8u), t9 - t6), t3);

        // +0x120: fixed point section A
        uint32_t v0 = at<uint32_t>(t1);
        at<uint32_t>(v0) = t5 | 0x6d008002u;
        v0 += 4u;
        at<uint32_t>(t1) = v0;
        if (t3 != 0u)
            fixedPairs(t1, vertexAt(at<uint32_t>(t4 + 8u), s1 - t6), t3, 0x14u, 0x10u, 0x1cu, 0x18u);

        // +0x270: two words per vertex
        uint32_t a0 = at<uint32_t>(t1);
        at<uint32_t>(a0) = t5 | 0x64008003u;
        a0 += 4u;
        at<uint32_t>(t1) = a0;
        if (t3 != 0u)
        {
            uint32_t a1 = vertexAt(at<uint32_t>(t4 + 8u), s0 - t6);
            uint32_t t2 = 0u;
            bool again;
            do
            {
                const uint32_t w0 = at<uint32_t>(a1 + 0x30u);
                t2 += 1u;
                again = t2 < t3;
                at<uint32_t>(a0) = w0;
                a0 += 4u;
                const uint32_t w1 = at<uint32_t>(a1 + 0x34u);
                a1 += 0x70u;
                at<uint32_t>(a0) = w1;
                a0 += 4u;
            } while (again);
            at<uint32_t>(t1) = a0;
        }

        // +0x2dc: packed bytes
        v1 = at<uint32_t>(t1);
        at<uint32_t>(v1) = t5 | 0x6e00c004u;
        v1 += 4u;
        at<uint32_t>(t1) = v1;
        if (t3 != 0u)
            packedBytes(t1, vertexAt(at<uint32_t>(t4 + 8u), s3 - t6), t3);

        // +0x418: fixed point section B
        v1 = at<uint32_t>(t1);
        at<uint32_t>(v1) = t5 | 0x6d008005u;
        v1 += 4u;
        at<uint32_t>(t1) = v1;
        if (t3 != 0u)
            fixedPairs(t1, vertexAt(at<uint32_t>(t4 + 8u), s2 - t6), t3, 0x54u, 0x50u, 0x5cu, 0x58u);

        // +0x568: byte section
        uint32_t a1 = at<uint32_t>(t1);
        at<uint32_t>(a1) = t5 | 0x6e00c006u;
        a1 += 4u;
        at<uint32_t>(t1) = a1;
        if (t3 != 0u)
        {
            uint32_t t0 = a1;
            uint32_t a3v = vertexAt(at<uint32_t>(t4 + 8u), s5 - t6);
            uint32_t t2 = 0u;
            bool again;
            do
            {
                const uint32_t b68 = at<uint8_t>(a3v + 0x68u);
                t2 += 1u;
                const uint32_t b60 = at<uint8_t>(a3v + 0x60u);
                again = t2 < t3;
                const uint32_t b64 = at<uint8_t>(a3v + 0x64u);
                const uint32_t b6c = at<uint8_t>(a3v + 0x6cu);
                a3v += 0x70u;
                const uint32_t x = ((b68 << 2) & 0xffu) << 16;
                const uint32_t y = (b60 << 2) & 0xffu;
                const uint32_t z = (b64 << 10) & 0xfc00u;
                const uint32_t w = b6c << 26;
                at<uint32_t>(t0) = (w | y) | (z | x);
                t0 += 4u;
            } while (again);
            at<uint32_t>(t1) = t0;
        }

        endWord(t1, t8);
        t7 -= t3;
        s5 += 0x24u;
        s2 += 0x24u;
        s3 += 0x24u;
        s0 += 0x24u;
        s1 += 0x24u;
        t9 += 0x24u;
        t6 += 1u;
    } while (t7 != 0u);
}

GA2_END_DISC_NS
