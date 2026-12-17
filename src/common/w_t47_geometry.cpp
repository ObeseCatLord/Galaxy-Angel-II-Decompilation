// t47: entry selection by rectangle anchor (cgman), a distance / projection in VU0 macro mode and a view-parameter copy.
#include "ga2gen.h"

#include <cstdint>
#include <cstring>

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t47.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    namespace vu = ::ga2::vu0;

    // The original's unsigned 32-bit word to float: a word with the top bit set is halved (low bit kept), converted as a
    // signed integer and doubled (add.s f, f, f); other words convert directly.
    float u32ToFloat(uint32_t v)
    {
        if (static_cast<int32_t>(v) < 0)
        {
            const uint32_t h = (v & 1u) | (v >> 1);
            const float f = static_cast<float>(static_cast<int32_t>(h));
            return f + f;
        }
        return static_cast<float>(static_cast<int32_t>(v));
    }

    // vmul.xyz; vaddy.x; vaddz.x: (x * x + y * y) + z * z in the x lane
    vu::Vec sumXyz(vu::Vec value)
    {
        value = vu::add<vu::X>(value, value, vu::bc<vu::y>(value));
        return vu::add<vu::X>(value, value, vu::bc<vu::z>(value));
    }

    // 16 byte copy by the listing's lq / sq (the low four address bits are ignored)
    void copyQuad(uint32_t to, uint32_t from)
    {
        vu::sqc2(to, vu::lqc2(from));
    }

    // 16 byte copy by ld / sd pairs (the exact addresses)
    void copyDoubles(uint32_t to, uint32_t from)
    {
        const uint64_t low = field<uint64_t>(gptr<void>(from), 0);
        field<uint64_t>(gptr<void>(to), 0) = low;
        const uint64_t high = field<uint64_t>(gptr<void>(from), 8);
        field<uint64_t>(gptr<void>(to), 8) = high;
    }

    // An 8-byte load or store at any alignment (ldl/ldr and sdl/sdr in the original: the same eight bytes)
    uint64_t load64(uint32_t address)
    {
        uint64_t v;
        std::memcpy(&v, gptr<void>(address).get(), 8);
        return v;
    }
    void store64(uint32_t address, uint64_t v)
    {
        std::memcpy(gptr<void>(address).get(), &v, 8);
    }

    // The word the listing reads through the pair of pointers at the global: first word, then the word at +4 of it.
    uint32_t holderWord(uint32_t global)
    {
        return field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(global), 0)), 4);
    }
}

// orig zettai 0x11fe58, mugen-1 0x120070, mugen-2 0x11fed8, eigou-1 0x120070, eigou-2 0x120070; cluster C00552
// cgman: picks, among the entries of an object (pointer array +0x2c, count = word +0x14 of the table at +0x28), the one
// whose anchor of the given mode is nearest to the anchor of the object's own flagged entry (Common_FindFlaggedEntry_C00588);
// without such an entry it is Common_SelectLowestKey_C00553. Entries other than the flagged one need bit 27 of +0x10 and a
// non-negative key (+0x34) and must pass Common_RectAnchorDistance_C00526 (squared distance below 1e8, the first of equal
// distances wins). Bit 24 of +0x10 is cleared on every other entry and set on the winner, whose key is returned; -1 when
// obj is 0 (a whole register) or nothing qualified. mode is a whole register: 0 .. 3 name the anchor of the flagged entry
// (centre of the bottom edge, top edge, right edge, left edge; the point goes to the frame at sp + 0), other modes leave the
// point unwritten (the original reads whatever its stack holds; C00526 returns 0 for them).
// UNVERIFIED: only the entry routine of the cluster range is translated (the range holds more routines after +0x24c).
int32_t Common_SelectNearestEntry_C00552(uint64_t a0, uint64_t obj, int64_t mode)
{
    if (obj == 0u)
        return -1;
    const gptr<void> flagged = Common_FindFlaggedEntry_C00588(a0, obj);
    if (flagged.addr == 0u)
        return Common_SelectLowestKey_C00553(gptr<void>(static_cast<uint32_t>(a0)), obj);
    ::ga2::GuestFrame frame(0x70u); // the original's frame size; the point is at sp + 0, the distance at sp + 0x10
    const gptr<float> point = frame.ptr<float>(0);
    const gptr<float> distance = frame.ptr<float>(0x10);
    const float half = ::ga2::floatFromBits(0x3f000000u);
    switch (mode)
    {
    case 0:
        field<float>(point, 0) = field<float>(flagged, 0x3c) + field<float>(flagged, 0x4c) * half;
        field<float>(point, 4) = field<float>(flagged, 0x40);
        break;
    case 1:
        field<float>(point, 0) = field<float>(flagged, 0x3c) + field<float>(flagged, 0x4c) * half;
        field<float>(point, 4) = field<float>(flagged, 0x40) + field<float>(flagged, 0x50);
        break;
    case 2:
        field<float>(point, 0) = field<float>(flagged, 0x3c);
        field<float>(point, 4) = field<float>(flagged, 0x40) + field<float>(flagged, 0x50) * half;
        break;
    case 3:
        field<float>(point, 0) = field<float>(flagged, 0x3c) + field<float>(flagged, 0x4c);
        field<float>(point, 4) = field<float>(flagged, 0x40) + field<float>(flagged, 0x50) * half;
        break;
    default:
        break;
    }
    const gptr<void> object(static_cast<uint32_t>(obj));
    const uint32_t count = field<uint32_t>(gptr<void>(field<uint32_t>(object, 0x28)), 0x14);
    float best = ::ga2::floatFromBits(0x4cbebc20u); // 1e8
    uint32_t winner = 0u;
    if (count != 0u)
    {
        uint32_t index = 0u;
        do
        {
            const uint32_t entry = field<uint32_t>(gptr<void>(field<uint32_t>(object, 0x2c) + (index << 2)), 0);
            ++index;
            if (entry != 0u && entry != flagged.addr && (field<uint32_t>(gptr<void>(entry), 0x10) & 0x08000000u) != 0u &&
                field<int32_t>(gptr<void>(entry), 0x34) >= 0)
            {
                if (Common_RectAnchorDistance_C00526(distance, gptr<const float>(point.addr), gptr<const void>(entry), mode) != 0u)
                {
                    const float candidate = field<float>(distance, 0);
                    if (candidate < best)
                    {
                        best = candidate;
                        winner = entry;
                    }
                }
            }
        } while (index < count);
    }
    if (winner == 0u)
        return -1;
    if (count != 0u)
    {
        uint32_t index = 0u;
        do
        {
            const uint32_t entry = field<uint32_t>(gptr<void>(field<uint32_t>(object, 0x2c) + (index << 2)), 0);
            ++index;
            if (entry != 0u && entry != winner)
                field<uint32_t>(gptr<void>(entry), 0x10) &= 0xfeffffffu;
        } while (index < count);
    }
    const int32_t key = field<int32_t>(gptr<void>(winner), 0x34);
    field<uint32_t>(gptr<void>(winner), 0x10) |= 0x1000000u;
    return key;
}

// orig zettai 0x1313a8, mugen-1 0x131d28, mugen-2 0x131a68, eigou-1 0x131e88, eigou-2 0x131d28; cluster C00859
// With A = the 16 byte vector at self + 0x10 (a pointer), Q = the vector the global at kData_Ptr_C00859_Holder leads to
// (the word +4 of the object it points to, through C00915) and B = the word at +0x24 of self when non-zero, else
// self + 0x40: when the x, y and z floats of A and Q are all equal the result is the length of B - R (R = what C00916 gives
// for the same word; sqrt.s of the sum of the four squares, w included); otherwise it is the inner product (C00760) of
// B - R with the normalised A - Q (VU0 vsqrt / vdiv, w = 0).
float Common_VectorLengthOrProjection_C00859(gptr<void> self)
{
    const uint32_t global = kData_Ptr_C00859_Holder;
    const vu::Vec vf0 = vu::reg(0);
    ::ga2::GuestFrame frame(0x50u); // the original's frame size; the vectors are at sp + 0 and sp + 0x10
    const uint32_t first = frame.addr();
    const uint32_t second = first + 0x10u;
    auto pointerQ = [&]() -> uint32_t {
        const uint32_t word = holderWord(global);
        return static_cast<uint32_t>(Common_ReturnArg0(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)))));
    };
    auto pointerR = [&]() -> uint32_t {
        return static_cast<uint32_t>(Common_C00916(gptr<void>(holderWord(global))));
    };
    bool equal = false;
    {
        // the three compares, each re-reading the globals and calling C00915 again
        uint32_t a = field<uint32_t>(self, 0x10);
        uint32_t q = pointerQ();
        if (field<float>(gptr<void>(a), 0) == field<float>(gptr<void>(q), 0))
        {
            a = field<uint32_t>(self, 0x10);
            q = pointerQ();
            if (field<float>(gptr<void>(a), 4) == field<float>(gptr<void>(q), 4))
            {
                a = field<uint32_t>(self, 0x10);
                q = pointerQ();
                equal = field<float>(gptr<void>(a), 8) == field<float>(gptr<void>(q), 8);
            }
        }
    }
    if (equal)
    {
        const uint32_t b = field<uint32_t>(self, 0x24) != 0u ? field<uint32_t>(self, 0x24) : self.addr + 0x40u;
        copyQuad(first, b);
        const uint32_t r = pointerR();
        vu::Vec vf4 = vu::lqc2(first);
        const vu::Vec vf5 = vu::lqc2(r);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
        vu::sqc2(first, vf4);
        float f0 = field<float>(gptr<void>(first), 0);
        float f3 = field<float>(gptr<void>(first), 4);
        f0 = f0 * f0;
        float f2 = field<float>(gptr<void>(first), 8);
        f3 = f3 * f3;
        float f1 = field<float>(gptr<void>(first), 0xc);
        f2 = f2 * f2;
        f1 = f1 * f1;
        f0 = f0 + f3;
        f0 = f0 + f2;
        f0 = f0 + f1;
        return vu::sqrt(f0); // sqrt.s f0, f0
    }
    copyQuad(first, field<uint32_t>(self, 0x10));
    const uint32_t q = pointerQ();
    vu::Vec vf4 = vu::lqc2(first);
    vu::Vec vf5 = vu::lqc2(q);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(first, vf4);
    vf4 = vu::lqc2(first);
    vf5 = vu::mul<vu::XYZ>(vf5, vf4, vf4);
    vf5 = sumXyz(vf5);
    float magnitude = vu::sqrt(vu::lane<vu::x>(vf5)); // vsqrt Q, vf5x
    vf5 = vu::addq<vu::X>(vf5, vf0, magnitude);        // vaddq.x vf5, vf0, Q
    const float inverse = vu::div(vu::lane<vu::w>(vf0), vu::lane<vu::x>(vf5)); // vdiv Q, vf0w, vf5x
    vu::Vec vf6 = vu::sub<vu::XYZW>(vf0, vf0, vf0);
    vf6 = vu::mulq<vu::XYZ>(vf6, vf4, inverse);
    vu::sqc2(first, vf6);
    const uint32_t b = field<uint32_t>(self, 0x24) != 0u ? field<uint32_t>(self, 0x24) : self.addr + 0x40u;
    copyDoubles(second, b);
    const uint32_t r = pointerR();
    vf4 = vu::lqc2(second);
    vf5 = vu::lqc2(r);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::sqc2(second, vf4);
    return Common_InnerProduct_C00760(gptr<float>(second), gptr<float>(first));
}

// orig zettai 0x118ee0, mugen-1 0x119038, mugen-2 0x118f60, eigou-1 0x119038, eigou-2 0x119038; cluster C00451
// Copies the 0x1c bytes of view parameters at src (three unaligned doublewords and a word, all loaded before any is stored)
// to self + 0xa0, then sets +0xbc to (float(unsigned state word +0x1c) * 0.5) / tanf(float[+0xa0] * 0.5) as
// Common_UpdateFocalScale does (the state block is the Axl state member; the unsigned word is converted by the original's
// open-coded rule; the division is DIV.S).
void Common_SetViewParams_C00451(gptr<void> self, gptr<const void> src)
{
    const uint64_t w0 = load64(src.addr);
    const uint64_t w1 = load64(src.addr + 8u);
    const uint64_t w2 = load64(src.addr + 0x10u);
    const uint32_t w3 = field<uint32_t>(src, 0x18);
    store64(self.addr + 0xa0u, w0);
    store64(self.addr + 0xa8u, w1);
    store64(self.addr + 0xb0u, w2);
    field<uint32_t>(self, 0xb8) = w3;
    const gptr<void> state = Axl_GetStateMember();
    const float half = ::ga2::floatFromBits(0x3f000000u);
    const float f0 = field<float>(self, 0xa0);
    const float f2 = Libc_tanf(f0 * half);
    const float f1 = u32ToFloat(field<uint32_t>(state, 0x1c));
    field<float>(self, 0xbc) = ::ga2::fdivS(f1 * half, f2);
}

GA2_END_DISC_NS
