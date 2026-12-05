// memchr and memcmp of the program's C library (N6, group B). The originals compare whole aligned quadwords with MMI
// instructions (PXOR, PSUBB, PAND, PNOR) when the pointers and the length allow it and fall back to bytes; the result is
// the plain byte definition (the quadword steps only read bytes inside the given length). Reads go through ga2::load, so
// an address in the scratchpad takes the slow path like any load. Leaves: no callees.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
}

// orig zettai 0x0026e04c, mugen-1 0x00289c54, mugen-2 0x0026fafc, eigou-1 0x002969d4, eigou-2 0x0028acc4; cluster 5706
// memchr: the address of the first of the n bytes at s that equals the low byte of c, else 0.
gptr<void> Libc_memchr(gptr<const void> s, int32_t c, uint32_t n)
{
    const uint32_t want = static_cast<uint32_t>(c) & 0xffu;
    uint32_t p = s.addr;
    for (uint32_t i = 0; i < n; ++i, ++p)
    {
        if (::ga2::load<uint8_t>(p) == want)
            return gptr<void>(p);
    }
    return gptr<void>(0u);
}

// orig zettai 0x0027d6dc, mugen-1 0x0029923c, mugen-2 0x0027f19c, eigou-1 0x002a5fbc, eigou-2 0x0029a2bc; cluster 6063
// memcmp: 0 when the n bytes at a and b are equal, else the difference of the first differing bytes (unsigned bytes,
// a's minus b's).
int32_t Libc_memcmp(gptr<const void> a, gptr<const void> b, uint32_t n)
{
    for (uint32_t i = 0; i < n; ++i)
    {
        const int32_t x = ::ga2::load<uint8_t>(a.addr + i);
        const int32_t y = ::ga2::load<uint8_t>(b.addr + i);
        if (x != y)
            return x - y;
    }
    return 0;
}
GA2_END_DISC_NS
