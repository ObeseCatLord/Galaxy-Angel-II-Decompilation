// t60, lib: strchr of the program's C library (cluster C05670).
#include "ga2gen.h"

#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x00268bdc, mugen-1 0x002847e4, mugen-2 0x0026a68c, eigou-1 0x00291564, eigou-2 0x00285854; cluster C05670
// strchr (SDK symbol database match). The listing scans 16 or 8 bytes at a time (pcpyld/psubb/pnor masks on the quadword
// path, dsubu/nor masks on the doubleword path) and only to find the first chunk that holds a NUL byte or a byte equal to
// c & 0xff; it then walks that chunk byte by byte from its start. The bit tests flag a chunk exactly when it contains such
// a byte, so the result is that of the plain byte loop: the address of the first byte that is 0 or equals c & 0xff,
// returned when it equals c & 0xff (so c == 0 finds the terminator), else 0.
::ga2::gptr<char> Libc_strchr(::ga2::gptr<const char> s, int32_t c)
{
    const uint32_t want = static_cast<uint32_t>(c) & 0xffu;
    uint32_t p = s.addr;
    uint32_t b = ::ga2::load<uint8_t>(p);
    while (b != 0u && b != want)
    {
        p += 1u;
        b = ::ga2::load<uint8_t>(p);
    }
    return ::ga2::gptr<char>(b == want ? p : 0u);
}
GA2_END_DISC_NS
