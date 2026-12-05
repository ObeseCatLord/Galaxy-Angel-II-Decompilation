// MPEG-2 program stream header readers of the SDK library code (N4, group C). The reader state is a block with a 64-bit
// bit buffer at +0 (the next bit is bit 63), the number of bits consumed in total at +8, the read pointer at +0x14, the
// bit count of the buffer at +0x18 (int), the wrap-around address at +0x1c and the end address at +0x20; bytes are added
// below the buffer's bits while the count is below 0x39. The field layout read below is that of the pack header (34 bits
// of start code and marker, three SCR parts of 3, 15 and 15 bits with markers, a 9 bit extension, a 30 bit rate/reserved
// block, a 3 bit stuffing length and the stuffing bytes) and of the system header (the P-STD loop); the names follow that
// syntax, nothing in the program names them.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    // Consumes n bits (1..63): shifts the buffer left, lowers the bit count and refills it byte by byte below 0x39 bits,
    // then adds n to the total. Returns the buffer as it was before the shift (the caller takes the top n bits of it).
    uint64_t take(gptr<void> st, uint32_t n)
    {
        const uint64_t v = field<uint64_t>(st, 0);
        int32_t cnt = field<int32_t>(st, 0x18) - static_cast<int32_t>(n);
        field<uint64_t>(st, 0) = v << n;
        field<int32_t>(st, 0x18) = cnt;
        if (cnt < 0x39)
        {
            const uint32_t end = field<uint32_t>(st, 0x20);
            do
            {
                uint32_t p = field<uint32_t>(st, 0x14);
                const int32_t c = field<int32_t>(st, 0x18);
                const uint64_t b = ::ga2::load<uint8_t>(p);
                const uint64_t cur = field<uint64_t>(st, 0);
                const uint64_t nv = cur | (b << (static_cast<uint32_t>(0x38 - c) & 63u));
                p += 1u;
                field<uint64_t>(st, 0) = nv;
                field<uint32_t>(st, 0x14) = p;
                if (!(p < end))
                    field<uint32_t>(st, 0x14) = field<uint32_t>(st, 0x1c);
                cnt = c + 8;
                field<int32_t>(st, 0x18) = cnt;
            } while (cnt < 0x39);
        }
        field<uint64_t>(st, 8) = field<uint64_t>(st, 8) + n;
        return v;
    }
}

// orig zettai 0x00250958, mugen-1 0x0026a558, mugen-2 0x00252408, eigou-1 0x002772d0, eigou-2 0x0026b5c8; cluster 5279
// Skips the rest of a system header after its start code: 56 bits and 40 bits, then 24 bits at a time while the next bit
// is set. Always returns 1. (The original's second argument is not used.)
int32_t Mpeg_SkipSystemHeader(gptr<void> st)
{
    take(st, 56);
    take(st, 40);
    uint64_t a0 = field<uint64_t>(st, 0);
    if ((a0 >> 63) != 1u)
        return 1;
    do
    {
        take(st, 24);
        a0 = field<uint64_t>(st, 0);
    } while ((a0 >> 63) == 1u);
    return 1;
}

// orig zettai 0x00250b28, mugen-1 0x0026a728, mugen-2 0x002525d8, eigou-1 0x002774a0, eigou-2 0x0026b798; cluster 5280
// Reads a pack header into out: skips 34 bits, reads the system clock reference as 3, 15 and 15 bits (each part followed
// by a skipped marker bit; out[1] gets bits 31..0 of the reference, out[2] its bit 32), a 9 bit extension (out[0]), skips
// 30 bits, reads the 3 bit stuffing length and skips that many bytes. out[3] is 1 and Mpeg_SkipSystemHeader is called when
// the top 32 bits of the buffer then equal 0x1bb (system header start code), else out[3] is 0. Returns 1.
int32_t Mpeg_ReadPackHeader(gptr<void> st, gptr<void> out)
{
    take(st, 34);
    const uint32_t a1 = static_cast<uint32_t>(take(st, 3) >> 61);
    const uint32_t t7 = a1 >> 2;
    const uint32_t t6 = a1 << 30;
    take(st, 1);
    const uint32_t a3 = static_cast<uint32_t>(take(st, 15) >> 49);
    const uint32_t t3 = a3 << 15;
    take(st, 1);
    const uint32_t t8 = static_cast<uint32_t>(take(st, 15) >> 49);
    take(st, 1);
    const uint32_t t2 = static_cast<uint32_t>(take(st, 9) >> 55);
    field<uint32_t>(out, 0) = t2;
    take(st, 30);
    const uint32_t t4 = static_cast<uint32_t>(take(st, 3) >> 61);
    field<uint32_t>(out, 4) = t6 | t3 | t8;
    field<uint32_t>(out, 8) = t7;
    if (t4 != 0u)
    {
        uint32_t i = 0;
        do
        {
            take(st, 8);
            i = i + 1u;
        } while (i < t4);
    }
    if (field<uint32_t>(st, 4) != 0x1bbu)
    {
        field<uint32_t>(out, 0xc) = 0;
        return 1;
    }
    field<uint32_t>(out, 0xc) = 1;
    Mpeg_SkipSystemHeader(st);
    return 1;
}
GA2_END_DISC_NS
