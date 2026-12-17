// t63: small routines of the common library (a word pair chooser, a six plane classifier, a heap allocation wrapper, a path
// existence test and a word/float setter chained to the angle acquire).
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t63.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    namespace vu = ::ga2::vu0;

    // vmul.xyzw; vaddy.x; vaddz.x; vaddw.x: ((x*x' + y*y') + z*z') + w*w' in the x lane (the whole vector is vf4 afterwards)
    vu::Vec dot4Vector(vu::Vec a, vu::Vec b)
    {
        vu::Vec p = vu::mul<vu::XYZW>(a, a, b);
        p = vu::add<vu::X>(p, p, vu::bc<vu::y>(p));
        p = vu::add<vu::X>(p, p, vu::bc<vu::z>(p));
        return vu::add<vu::X>(p, p, vu::bc<vu::w>(p));
    }
}

#if GA2_DISC_IS(ZETTAI)
// orig zettai 0x128678; cluster C06706
// descriptive name: chooses a word pair of the object. When bit 0 of the word at +0x7878 is set and the signed word at +0x7864 is
// not negative the pair at +0x7868 / +0x786c is stored to out1 / out2 and 1 is returned; when the bit is clear and
// Common_GetNotSignBit7840_C06707 (C06707, on the object) returns non-zero the pair at +0x7858 / +0x785c is stored and 1 is
// returned; every other case stores 0 / 0 and returns 0. The stores are in the listing's order (a store through out1 may alias
// the words read next).
uint32_t Common_GetEntryWordPair_C06706(gptr<void> self, gptr<uint32_t> out1, gptr<uint32_t> out2)
{
    if ((field<uint32_t>(self, 0x7878) & 1u) == 0u)
    {
        if (Common_GetNotSignBit7840_C06707(self) != 0u)
        {
            const uint32_t first = field<uint32_t>(self, 0x7858);
            field<uint32_t>(out1, 0) = first;
            const uint32_t second = field<uint32_t>(self, 0x785c);
            field<uint32_t>(out2, 0) = second;
            return 1u;
        }
    }
    else if (field<int32_t>(self, 0x7864) >= 0)
    {
        const uint32_t first = field<uint32_t>(self, 0x7868);
        field<uint32_t>(out1, 0) = first;
        const uint32_t second = field<uint32_t>(self, 0x786c);
        field<uint32_t>(out2, 0) = second;
        return 1u;
    }
    field<uint32_t>(out1, 0) = 0u;
    field<uint32_t>(out2, 0) = 0u;
    return 0u;
}
#endif

// orig zettai 0x1047d8, mugen-1 0x104838, mugen-2 0x104860, eigou-1 0x104838, eigou-2 0x104838; cluster C00074
// descriptive name: classifies the vector at point against six planes (16 byte vectors at planes + 0x10 * i) with the radius
// f12 (the four lane dot product of VU0). Planes 0..4: when radius < dot the result is 0 (outside) at once. Plane 5 (+0x50):
// radius < dot gives 1; else -radius <= dot gives 2 and otherwise 3. The VU0 registers vf4 (the last dot product vector) and
// vf5 (the last plane) are left as the original leaves them.
uint32_t Common_ClassifyAgainstSixPlanes_C00074(gptr<const void> planes, gptr<const void> point, float radius)
{
    vu::Vec vf4 = vu::reg(4);
    vu::Vec vf5 = vu::reg(5);
    uint32_t result = 0u;
    int32_t i = 0;
    do
    {
        vf4 = vu::lqc2(point.addr);
        vf5 = vu::lqc2(planes.addr + 0x10u * static_cast<uint32_t>(i));
        vf4 = dot4Vector(vf4, vf5);
        const float d = vu::lane<vu::x>(vf4);
        ++i;
        if (radius < d)
        {
            vu::set(4, vf4);
            vu::set(5, vf5);
            return 0u;
        }
    } while (i < 5);
    vf4 = vu::lqc2(point.addr);
    vf5 = vu::lqc2(planes.addr + 0x50u);
    vf4 = dot4Vector(vf4, vf5);
    vu::set(4, vf4);
    vu::set(5, vf5);
    const float d = vu::lane<vu::x>(vf4);
    if (radius < d)
        result = 1u;
    else
    {
        const float negated = -radius;
        result = (negated <= d) ? 2u : 3u;
    }
    return result;
}

// orig zettai 0x103888, mugen-1 0x1038e8, mugen-2 0x103910, eigou-1 0x1038e8, eigou-2 0x1038e8; cluster C00058
// (entry routine only: the dossier size is 160 bytes, the listing ends after 52)
// descriptive name (source string common/repnew.cpp in the cluster's anchor): allocates size bytes, 16 byte aligned, from the
// default heap object through C00022 with the given name, file and line (a tail call: its block is the result). size is a
// whole register.
gptr<void> Common_HeapAlloc16Named_C00058(uint64_t size, gptr<const char> name, gptr<const char> file, uint32_t line)
{
    return C00022(gptr<void>(kData_Heap_C00058), size, 0x10u, name, file, line);
}

// orig zettai 0x1099a0, mugen-1 0x109a00, mugen-2 0x109a20, eigou-1 0x109a00, eigou-2 0x109a00; cluster C00160
// (entry routine only: the dossier size is 164 bytes, the listing ends after 92)
// descriptive name: normalises the path (Sjis_NormalizePath into a 0x400 byte frame buffer at sp + 0x10) and returns 1 when
// Common_GetPathEntryInfo (output record at sp + 0) finds it; otherwise 1 when Common_GetNamedEntrySize is above zero, else 0.
// The comparison of the size is the whole 64 bit register's (slt $v0, $zero, $v0).
uint32_t Common_HasPathEntry_C00160(gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x420u);
    const gptr<char> buffer = frame.ptr<char>(0x10);
    Sjis_NormalizePath(buffer, path, 0x400);
    if (Common_GetPathEntryInfo(gptr<const char>(buffer.addr), frame.ptr<uint32_t>(0)) != 0u)
        return 1u;
    const int32_t size = Common_GetNamedEntrySize(gptr<const char>(buffer.addr));
    return size > 0 ? 1u : 0u;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1325b8, mugen-2 0x132c78; cluster C06713
// (entry routine only: the dossier size is 160 bytes, the listing ends after 72)
// descriptive name: Common_SetWordAndFloats4 (C06715) with the arguments and floats it was called with, then
// Common_AcquireEntryAngle on self + 0x20 with the same word as its second argument, 0x400 and zeros (a tail call: its result
// is returned).
int32_t Common_SetWordAndFloats4ThenAcquireAngle(gptr<void> self, uint32_t word, float f12, float f13, float f14, float f15)
{
    Common_SetWordAndFloats4(self, word, f12, f13, f14, f15);
    return Common_AcquireEntryAngle(gptr<void>(self.addr + 0x20u), static_cast<int32_t>(word), 0x400u, 0, 0u, 0u);
}
#endif
GA2_END_DISC_NS
