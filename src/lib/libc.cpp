// The C library routines of the program (N1): memory and string functions, and the float helpers the compiler's
// runtime calls. The program carries one newlib-derived copy of each (same bytes on all five discs), so every
// function here is a cluster present on all discs. Closed leaves: no callees.
//
// The original string and memory routines move whole aligned quadwords (lq/sq, MMI byte compares) when the pointers
// allow it; the plain definition is observably the same except where source and destination overlap (copied
// forwards in 32 byte steps), which is why the copy loops below keep the original's step structure. Names are the
// library routines' (the program has no symbols); the prefix keeps them apart from the host's declarations.
#include "ga2gen.h"

#include "ga2/libc_host.h"
#include "ga2/bits.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    constexpr bool special(uint32_t a) { return Ps2IsSpecialAddress(a); }

    // 16 bytes read, then written (the original's lq / sq pair); both addresses are 16-byte aligned here.
    inline void copy16(uint32_t d, uint32_t s)
    {
        const uint64_t lo = ::ga2::load<uint64_t>(s);
        const uint64_t hi = ::ga2::load<uint64_t>(s + 8);
        ::ga2::store<uint64_t>(d, lo);
        ::ga2::store<uint64_t>(d + 8, hi);
    }

    // The forward copy of memcpy and of the non-overlapping-backwards case of memmove: 32 bytes per step while at
    // least 32 are left and both pointers are 16-byte aligned, then 8 bytes per step while at least 8 are left, then
    // single bytes. (Below 32 bytes, or unaligned, everything is single bytes.)
    void copyForward(uint32_t d, uint32_t s, uint32_t n)
    {
        if (n >= 0x20 && ((s | d) & 0xf) == 0)
        {
            do
            {
                copy16(d, s);
                copy16(d + 0x10, s + 0x10);
                s += 0x20;
                d += 0x20;
                n -= 0x20;
            } while (n >= 0x20);
            while (n >= 8)
            {
                ::ga2::store<uint64_t>(d, ::ga2::load<uint64_t>(s));
                n -= 8;
                s += 8;
                d += 8;
            }
        }
        while (n != 0)
        {
            ::ga2::store<uint8_t>(d, ::ga2::load<uint8_t>(s));
            --n;
            ++s;
            ++d;
        }
    }

    bool disjointRam(uint32_t d, uint32_t s, uint32_t n)
    {
        if (n == 0)
            return true;
        if (special(d) || special(s) || special(d + n - 1) || special(s + n - 1))
            return false;
        return d + n <= s || s + n <= d;
    }
}

// orig zettai 0x00267240, mugen-1 0x00282e48, mugen-2 0x00268cf0, eigou-1 0x0028fbc8, eigou-2 0x00283eb8; cluster 5641
// memcpy: returns dst. Copies forwards in the original's steps (observable when the blocks overlap).
gptr<void> Libc_memcpy(gptr<void> dst, gptr<const void> src, uint32_t n)
{
    if (disjointRam(dst.addr, src.addr, n))
    {
        // No overlap and no special address: the result of the stepwise copy is the plain copy.
        if (n != 0)
            std::memcpy(dst.cast<uint8_t>().get(), src.cast<const uint8_t>().get(), n);
    }
    else
    {
        copyForward(dst.addr, src.addr, n);
    }
    return dst;
}

// orig zettai 0x002672f0, mugen-1 0x00282ef8, mugen-2 0x00268da0, eigou-1 0x0028fc78, eigou-2 0x00283f68; cluster 5642
// memmove: returns dst. When dst lies inside the source block (src < dst < src + n) the bytes are copied backwards;
// otherwise it is the forward copy of memcpy.
gptr<void> Libc_memmove(gptr<void> dst, gptr<const void> src, uint32_t n)
{
    const uint32_t d = dst.addr;
    const uint32_t s = src.addr;
    if (s < d && d < s + n)
    {
        uint32_t i = n;
        while (i != 0)
        {
            --i;
            ::ga2::store<uint8_t>(d + i, ::ga2::load<uint8_t>(s + i));
        }
    }
    else if (disjointRam(d, s, n))
    {
        if (n != 0)
            std::memcpy(dst.cast<uint8_t>().get(), src.cast<const uint8_t>().get(), n);
    }
    else
    {
        copyForward(d, s, n);
    }
    return dst;
}

// orig zettai 0x002673f4, mugen-1 0x00282ffc, mugen-2 0x00268ea4, eigou-1 0x0028fd7c, eigou-2 0x0028406c; cluster 5643
// memset: returns dst; stores the low byte of c into the n bytes at dst (a quadword fill when n >= 8 and dst is
// 16-byte aligned, the same bytes either way).
gptr<void> Libc_memset(gptr<void> dst, int32_t c, uint32_t n)
{
    const uint8_t b = static_cast<uint8_t>(c);
    if (n != 0)
    {
        if (!special(dst.addr) && !special(dst.addr + n - 1))
        {
            std::memset(dst.cast<uint8_t>().get(), b, n);
        }
        else
        {
            for (uint32_t i = 0; i < n; ++i)
                ::ga2::store<uint8_t>(dst.addr + i, b);
        }
    }
    return dst;
}

// orig zettai 0x00268d6c, mugen-1 0x00284974, mugen-2 0x0026a81c, eigou-1 0x002916f4, eigou-2 0x002859e4; cluster 5671
// strcmp: 0 when equal, else the difference of the first differing bytes (as unsigned).
int32_t Libc_strcmp(gptr<const char> a, gptr<const char> b)
{
    return host::strcmp(a, b);
}

// orig zettai 0x00268eb0, mugen-1 0x00284ab8, mugen-2 0x0026a960, eigou-1 0x00291838, eigou-2 0x00285b28; cluster 5672
// strcpy: copies the string with its NUL, returns dst.
gptr<char> Libc_strcpy(gptr<char> dst, gptr<const char> src)
{
    host::strcpy(dst, src);
    return dst;
}

// orig zettai 0x00268fc4, mugen-1 0x00284bcc, mugen-2 0x0026aa74, eigou-1 0x0029194c, eigou-2 0x00285c3c; cluster 5673
// strlen
uint32_t Libc_strlen(gptr<const char> s)
{
    return host::strlen(s);
}

// orig zettai 0x00269100, mugen-1 0x00284d08, mugen-2 0x0026abb0, eigou-1 0x00291a88, eigou-2 0x00285d78; cluster 5674
// strncpy: copies at most n bytes of src (up to and including its NUL) and fills the rest of the n bytes with zeros; returns dst.
gptr<char> Libc_strncpy(gptr<char> dst, gptr<const char> src, uint32_t n)
{
    uint32_t i = 0;
    for (; i < n;)
    {
        const char c = ::ga2::load<char>(src.addr + i);
        ::ga2::store<char>(dst.addr + i, c);
        ++i;
        if (c == '\0')
            break;
    }
    for (; i < n; ++i)
        ::ga2::store<char>(dst.addr + i, '\0');
    return dst;
}

// orig zettai 0x002692c0, mugen-1 0x00284ec8, mugen-2 0x0026ad70, eigou-1 0x00291c48, eigou-2 0x00285f38; cluster 5675
// strrchr: the last occurrence of the character (its low byte, as a signed char) in the string, the terminating NUL
// when the character is 0, else 0.
gptr<char> Libc_strrchr(gptr<const char> s, int32_t c)
{
    const int8_t want = static_cast<int8_t>(c);
    uint32_t last = 0;
    uint32_t p = s.addr;
    int8_t cur = ::ga2::load<int8_t>(p);
    while (cur != 0)
    {
        if (cur == want)
            last = p;
        ++p;
        cur = ::ga2::load<int8_t>(p);
    }
    return gptr<char>(want != 0 ? last : p);
}

// orig zettai 0x00269310, mugen-1 0x00284f18, mugen-2 0x0026adc0, eigou-1 0x00291c98, eigou-2 0x00285f88; cluster 5676
// strstr: the first occurrence of needle in hay (hay itself when needle is empty), else 0.
gptr<char> Libc_strstr(gptr<const char> hay, gptr<const char> needle)
{
    int8_t first = ::ga2::load<int8_t>(needle.addr);
    if (::ga2::load<int8_t>(hay.addr) == 0)
        return gptr<char>(first == 0 ? hay.addr : 0u);
    uint32_t h = hay.addr;
    for (;;)
    {
        if (first == 0)
            return gptr<char>(h);
        if (first == ::ga2::load<int8_t>(h))
        {
            uint32_t i = 1;
            for (;;)
            {
                const int8_t nc = ::ga2::load<int8_t>(needle.addr + i);
                if (nc == 0)
                    return gptr<char>(h);
                if (nc != ::ga2::load<int8_t>(h + i))
                    break;
                ++i;
            }
        }
        ++h;
        if (::ga2::load<int8_t>(h) == 0)
            break;
        first = ::ga2::load<int8_t>(needle.addr);
    }
    return gptr<char>(0u);
}

// orig zettai 0x0025d288, mugen-1 0x00276e88, mugen-2 0x0025ed38, eigou-1 0x00283c08, eigou-2 0x00277ef8; cluster 5474
// strncmp: compares at most n bytes (as unsigned); 0 when equal up to n or up to a common NUL, else the difference.
int32_t Libc_strncmp(gptr<const uint8_t> a, gptr<const uint8_t> b, uint32_t n)
{
    uint32_t i = 0;
    while (n != 0)
    {
        --n;
        const uint8_t x = ::ga2::load<uint8_t>(a.addr + i);
        const uint8_t y = ::ga2::load<uint8_t>(b.addr + i);
        ++i;
        if (x != y)
            return static_cast<int32_t>(static_cast<uint32_t>(x) - static_cast<uint32_t>(y));
        if (x == 0)
            return 0;
    }
    return 0;
}

// orig zettai 0x0025d630, mugen-1 0x00277490, mugen-2 0x0025f0e0, eigou-1 0x00284210, eigou-2 0x00278500; cluster 5479
// fabsf: clears the sign bit (the original goes through memory: the bit pattern is cut, no float operation).
float Libc_fabsf(float x)
{
    return ::ga2::floatFromBits(::ga2::bitsOfFloat(x) & 0x7fffffffu);
}

// orig zettai 0x0025d658, mugen-1 0x002774b8, mugen-2 0x0025f108, eigou-1 0x00284238, eigou-2 0x00278528; cluster 5480
// modff: returns the fractional part of x and stores the integral part (both with x's sign) at *ip. Works on the bit
// pattern like the library: exponent below 0 gives a signed zero integral part; exponent 23 and above gives x itself
// as the integral part and a signed zero fraction.
float Libc_modff(float x, gptr<float> ip)
{
    const uint32_t bits = ::ga2::bitsOfFloat(x);
    const int32_t e = static_cast<int32_t>((static_cast<int32_t>(bits) >> 23) & 0xff) - 0x7f;
    if (e < 0x17)
    {
        if (e < 0)
        {
            ::ga2::store<uint32_t>(ip.addr, bits & 0x80000000u);
            return x;
        }
        const uint32_t mask = 0x7fffffu >> (static_cast<uint32_t>(e) & 0x1f);
        const uint32_t whole = bits & ~mask;
        if ((bits & mask) != 0)
        {
            const float w = ::ga2::floatFromBits(whole);
            ::ga2::store<uint32_t>(ip.addr, whole);
            return x - w;
        }
    }
    ::ga2::store<float>(ip.addr, x);
    return ::ga2::floatFromBits(bits & 0x80000000u);
}

// orig zettai 0x0025fa20, mugen-1 0x0027b588, mugen-2 0x002614d0, eigou-1 0x00288308, eigou-2 0x0027c5f8; cluster 5508
// The compiler runtime's 64-bit multiply (low 64 bits of the product).
uint64_t Libc_muldi3(uint64_t a, uint64_t b)
{
    return a * b;
}
GA2_END_DISC_NS
