// t43: a segment/plane intersection (VU0 macro dot products, FPU division) and the ARZ stream opener of the common library.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    namespace vu = ::ga2::vu0;

    // vmul.xyzw; vaddy.x; vaddz.x; vaddw.x: ((x*x' + y*y') + z*z') + w*w' in the x lane
    float dot4(vu::Vec a, vu::Vec b)
    {
        vu::Vec p = vu::mul<vu::XYZW>(a, a, b);
        p = vu::add<vu::X>(p, p, vu::bc<vu::y>(p));
        p = vu::add<vu::X>(p, p, vu::bc<vu::z>(p));
        p = vu::add<vu::X>(p, p, vu::bc<vu::w>(p));
        // Both dot products leave their packed result and plane in vf4/vf5.
        vu::set(4, p);
        vu::set(5, b);
        return vu::lane<vu::x>(p);
    }

    // The method digit of an ARZ header ("ARZ" or " 3;" followed by 0-9 or a-f): -1 when absent
    int32_t arzMethod(gptr<const uint8_t> src, int64_t size)
    {
        if (size < 4)
            return -1;
        const uint32_t c0 = field<uint8_t>(src, 0), c1 = field<uint8_t>(src, 1), c2 = field<uint8_t>(src, 2);
        const bool arz = c0 == 0x41u && c1 == 0x52u && c2 == 0x5au;
        const bool alt = c0 == 0x20u && c1 == 0x33u && c2 == 0x3bu;
        if (!arz && !alt)
            return -1;
        const uint32_t digit = field<uint8_t>(src, 3);
        if (((digit + 0xd0u) & 0xffu) < 10u)
            return static_cast<int32_t>(digit) - 0x30;
        if (((digit + 0x9fu) & 0xffu) < 6u)
            return static_cast<int32_t>(digit) - 0x57;
        return -1;
    }
}

// orig zettai 0x104870, mugen-1 0x1048d0, mugen-2 0x1048f8, eigou-1 0x1048d0, eigou-2 0x1048d0; cluster C00075
// Intersection of the segment p0 -> p1 with a plane (n.x, n.y, n.z, d): t = -(p0.plane) / ((p1 - p0).plane) over all four
// lanes; when the denominator is not 0 and 0 <= t <= 1 writes p0 + (p1 - p0) * t to out (w = 1.0) and returns 1, else 0.
uint32_t Common_SegmentPlaneIntersect_C00075(gptr<float> out, gptr<const float> plane, gptr<const float> p0, gptr<const float> p1)
{
    const vu::Vec start = vu::lqc2(p0.addr);
    const vu::Vec direction = vu::sub<vu::XYZW>(start, vu::lqc2(p1.addr), start);
    const vu::Vec normal = vu::lqc2(plane.addr);
    float numerator = dot4(start, normal);
    const float denominator = dot4(direction, normal);
    if (denominator == 0.0f)
        return 0u;
    numerator = -numerator;
    const float t = ::ga2::fdivS(numerator, denominator);
    if (!(0.0f <= t))
        return 0u;
    if (!(t <= 1.0f))
        return 0u;
    float d[4];
    _mm_storeu_ps(d, direction);
    const float x = d[0] * t + field<float>(p0, 0);
    field<float>(out, 0) = x;
    const float y = d[1] * t + field<float>(p0, 4);
    field<float>(out, 4) = y;
    field<float>(out, 0xc) = 1.0f;
    const float z = d[2] * t + field<float>(p0, 8);
    field<float>(out, 8) = z;
    return 1u;
}

// orig zettai 0x10c688, mugen-1 0x10c6f0, mugen-2 0x10c708, eigou-1 0x10c6f0, eigou-2 0x10c6f0; cluster C00202
// Opens an ARZ-framed buffer (the entry routine only; the cluster range holds four more small routines). The method of the
// header goes to state +0: method 1 is the LZSS stream (tail call of Arz_OpenStream_C00200, its result), method 0 is a
// stored block: +0x24 = size, +0x28 = the unpacked size of header bytes 4..7 (little endian; -1 when size < 8 or the header
// is invalid), +0x18 = 8, +0x20 = src, +0x1c = 0, returns 1. Any other method returns 0. size is a whole register.
uint32_t Arz_Open_C00202(gptr<void> state, gptr<const uint8_t> src, int64_t size)
{
    const int32_t method = arzMethod(src, size);
    field<int32_t>(state, 0) = method;
    if (method == 1)
        return Arz_OpenStream_C00200(state, src, size);
    if (method != 0)
        return 0u;
    uint32_t unpacked = 0xffffffffu;
    if (!(size < 8) && arzMethod(src, size) >= 0)
        unpacked = field<uint8_t>(src, 4) | (field<uint8_t>(src, 5) << 8) | (field<uint8_t>(src, 6) << 16) |
                   (static_cast<uint32_t>(field<uint8_t>(src, 7)) << 24);
    field<uint32_t>(state, 0x24) = static_cast<uint32_t>(size);
    field<uint32_t>(state, 0x28) = unpacked;
    field<uint32_t>(state, 0x18) = 8u;
    field<uint32_t>(state, 0x20) = src.addr;
    field<uint32_t>(state, 0x1c) = 0u;
    return 1u;
}
GA2_END_DISC_NS
