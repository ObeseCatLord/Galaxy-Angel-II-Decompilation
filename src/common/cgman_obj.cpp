// Accessors and setters of the objects the common library keeps in its image manager (N1). The functions take the
// manager as the first argument (not used by any of them) and the object as the second; a null object is refused
// (0, or -1 where a status is returned). The object's kind is the word at +8 (0 .. 5; 4 is an object with parts:
// +0x28 points at a description whose word +0x14 is the part count and +0x2c at the array of parts), its flag word is at
// +0x10. Names carry the library prefix "Cg" only by link order (they sit next to common/cgman_pd.cpp); nothing more is
// known about the class.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    constexpr uint32_t kOffKind = 8;
    constexpr uint32_t kOffFlags = 0x10;
    constexpr uint32_t kOffDesc = 0x28;
    constexpr uint32_t kOffParts = 0x2c;

    uint32_t &flags(gptr<void> o) { return field<uint32_t>(o, kOffFlags); }
    int32_t kind(gptr<void> o) { return field<int32_t>(o, kOffKind); }
}

// orig zettai 0x00120298, mugen-1 0x001204b0, mugen-2 0x00120318, eigou-1 0x001204b0, eigou-2 0x001204b0; cluster 554
// Sets (flag != 0) or clears bit 29 of the object's flags; for a kind 4 object also sets bit 11 / clears bits 0..2 and
// does the same to bit 29 of every part. 1 when the object exists.
uint32_t Cg_SetVisible(gptr<void> mgr, gptr<void> obj, int32_t flag)
{
    if (!obj)
        return 0u;
    if (flag == 0)
        flags(obj) = flags(obj) & 0xdfffffffu;
    else
        flags(obj) = flags(obj) | 0x20000000u;
    if (kind(obj) == 4)
    {
        if (flag == 0)
            flags(obj) = flags(obj) & 0xfffffff8u;
        else
            flags(obj) = flags(obj) | 0x800u;
        const uint32_t n = field<uint32_t>(gptr<void>(field<uint32_t>(obj, kOffDesc)), 0x14);
        uint32_t i = 0;
        if (flag == 0)
        {
            if (n != 0)
            {
                uint32_t table = field<uint32_t>(obj, kOffParts);
                for (;;)
                {
                    const uint32_t idx = i * 4u;
                    i = i + 1;
                    const gptr<void> part(::ga2::load<uint32_t>(table + idx));
                    if (part)
                        flags(part) = flags(part) & 0xdfffffffu;
                    if (n <= i)
                        break;
                    table = field<uint32_t>(obj, kOffParts);
                }
            }
        }
        else
        {
            if (n != 0)
            {
                uint32_t table = field<uint32_t>(obj, kOffParts);
                for (;;)
                {
                    const uint32_t idx = i * 4u;
                    i = i + 1;
                    const gptr<void> part(::ga2::load<uint32_t>(table + idx));
                    if (part)
                        flags(part) = flags(part) | 0x20000000u;
                    if (n <= i)
                        break;
                    table = field<uint32_t>(obj, kOffParts);
                }
                return 1u;
            }
        }
    }
    return 1u;
}

// orig zettai 0x001203a0, mugen-1 0x001205b8, mugen-2 0x00120420, eigou-1 0x001205b8, eigou-2 0x001205b8; cluster 555
// Starts (mode 1) or ends (mode 2) a timed change of the object with duration t seconds (negative: refused, -1).
// Other modes: 0. Mode 1 sets bit 0 and bit 29, clears bit 1; kind 0 and 2 objects get the duration at +0x74, 0 at +0x70
// and the high byte of the word at +0x38 cleared; kind 4 objects reset +0x30, +0x34 and mark every part (bit 29).
// Mode 2 needs bit 29 set and bit 1 clear; sets bit 1 (kind 4: bits 8 and 10 too, bit 9 clear) and for kinds 0 and 2
// the same fields with the high byte of +0x38 set to 0xff.
int32_t Cg_Start(float t, gptr<void> mgr, gptr<void> obj, int32_t mode)
{
    if (!obj)
        return -1;
    if (mode == 1)
    {
        if (t < 0.0f)
            return -1;
        const int32_t k = kind(obj);
        const uint32_t f = flags(obj) & 0xfffffffdu;
        flags(obj) = f | 0x20000001u;
        uint32_t v;
        if (k == 2)
        {
            v = field<uint32_t>(obj, 0x38);
        }
        else
        {
            if (2 < k)
            {
                if (k != 4)
                    return 0;
                field<uint32_t>(obj, 0x34) = 0;
                flags(obj) = f | 0x20000f01u;
                field<uint32_t>(obj, 0x30) = 0;
                const uint32_t n = field<uint32_t>(gptr<void>(field<uint32_t>(obj, kOffDesc)), 0x14);
                uint32_t i = 0;
                if (n == 0)
                    return 0;
                uint32_t table = field<uint32_t>(obj, kOffParts);
                for (;;)
                {
                    const uint32_t idx = i * 4u;
                    i = i + 1;
                    const gptr<void> part(::ga2::load<uint32_t>(table + idx));
                    if (part)
                        flags(part) = flags(part) | 0x20000000u;
                    if (n <= i)
                        break;
                    table = field<uint32_t>(obj, kOffParts);
                }
                return 0;
            }
            if (k != 0)
                return 0;
            v = field<uint32_t>(obj, 0x38);
        }
        field<float>(obj, 0x74) = t;
        field<uint32_t>(obj, 0x70) = 0;
        field<uint32_t>(obj, 0x38) = v & 0xffffffu;
        return 0;
    }
    if (mode != 2)
        return 0;
    const uint32_t f = flags(obj);
    if ((f & 0x20000000u) == 0)
        return 0;
    if ((f & 2u) != 0)
        return 0;
    if (t < 0.0f)
        return -1;
    const int32_t k = kind(obj);
    flags(obj) = (f & 0xfffffffau) | 2u;
    uint32_t v;
    if (k == 2)
    {
        v = field<uint32_t>(obj, 0x38);
    }
    else
    {
        if (2 < k)
        {
            if (k == 4)
                flags(obj) = (f & 0xfffffdfau) | 0x502u;
            return 0;
        }
        if (k != 0)
            return 0;
        v = field<uint32_t>(obj, 0x38);
    }
    field<float>(obj, 0x74) = t;
    field<uint32_t>(obj, 0x70) = 0;
    field<uint32_t>(obj, 0x38) = (v & 0xffffffu) | 0xff000000u;
    return 0;
}

// orig zettai 0x00121798, mugen-1 0x001219b0, mugen-2 0x00121818, eigou-1 0x001219b0, eigou-2 0x001219b0; cluster 583
// For a kind 2 object: sets bit 16, stores the description's word +0xc into *out (when out is not null) and returns the
// address of the description's data at +0x1c; 0 for anything else.
gptr<void> Cg_GetData(gptr<void> mgr, gptr<void> obj, gptr<uint32_t> out)
{
    if (!obj || kind(obj) != 2)
        return gptr<void>(0u);
    flags(obj) = flags(obj) | 0x10000u;
    if (out)
        *out = field<uint32_t>(gptr<void>(field<uint32_t>(obj, kOffDesc)), 0xc);
    return gptr<void>(field<uint32_t>(obj, kOffDesc) + 0x1cu);
}

// orig zettai 0x00121920, mugen-1 0x00121b38, mugen-2 0x001219a0, eigou-1 0x00121b38, eigou-2 0x00121b38; cluster 586
// For a kind 0, 2 or 3 object: stores two words at +0x78 and +0x7c.
void Cg_SetPair(gptr<void> mgr, gptr<void> obj, uint32_t a, uint32_t b)
{
    if (!obj)
        return;
    const int32_t k = kind(obj);
    bool refused = false;
    if (k != 0 && k != 3)
        refused = k != 2;
    if (!refused)
    {
        field<uint32_t>(obj, 0x7c) = b;
        field<uint32_t>(obj, 0x78) = a;
    }
}

// orig zettai 0x00121958, mugen-1 0x00121b70, mugen-2 0x001219d8, eigou-1 0x00121b70, eigou-2 0x00121b70; cluster 587
// For a kind 4 object: the part whose description word at +0x44 of its 0x40-byte record equals key; 0 when there is none.
gptr<void> Cg_FindPart(gptr<void> mgr, gptr<void> obj, int32_t key)
{
    if (!obj || kind(obj) != 4)
        return gptr<void>(0u);
    uint32_t i = 0;
    for (;;)
    {
        const uint32_t desc = field<uint32_t>(obj, kOffDesc);
        if (field<uint32_t>(gptr<void>(desc), 0x14) <= i)
            return gptr<void>(0u);
        if (::ga2::load<int32_t>(i * 0x40u + field<uint32_t>(obj, kOffDesc) + 0x44u) == key)
            break;
        i = i + 1;
    }
    return gptr<void>(::ga2::load<uint32_t>(i * 4u + field<uint32_t>(obj, kOffParts)));
}

// orig zettai 0x00121ce0, mugen-1 0x00121ef8, mugen-2 0x00121d60, eigou-1 0x00121ef8, eigou-2 0x00121ef8; cluster 589
// Bit 2 of a kind 4 object's flags; 0 for anything else.
uint32_t Cg_TestFlag4(gptr<void> mgr, gptr<void> obj)
{
    if (obj && kind(obj) == 4)
        return (flags(obj) & 4u) != 0u ? 1u : 0u;
    return 0u;
}

// orig zettai 0x00121e50, mugen-1 0x00122068, mugen-2 0x00121ed0, eigou-1 0x00122068, eigou-2 0x00122068; cluster 591
// For a kind 4 object: stores two floats at +0x38 and +0x3c and sets bit 11. 1 when done, else 0.
uint32_t Cg_SetFloatPair(float a, float b, gptr<void> mgr, gptr<void> obj)
{
    if (!obj || kind(obj) != 4)
        return 0u;
    const uint32_t f = flags(obj);
    field<float>(obj, 0x38) = a;
    field<float>(obj, 0x3c) = b;
    flags(obj) = f | 0x800u;
    return 1u;
}

// orig zettai 0x00121f38, mugen-1 0x00122150, mugen-2 0x00121fb8, eigou-1 0x00122150, eigou-2 0x00122150; cluster 594
// For a kind 4 object: bit 8 set; bit 9 set when bit 0 of `bits` is set, else cleared; bit 10 set when bit 1 is set,
// else cleared. 1 when done, else 0.
uint32_t Cg_SetBits(gptr<void> mgr, gptr<void> obj, uint32_t bits)
{
    if (!obj || kind(obj) != 4)
        return 0u;
    uint32_t f = flags(obj);
    flags(obj) = f | 0x100u;
    if ((bits & 1u) == 0)
        f = (f & 0xfffffdffu) | 0x100u;
    else
        f = f | 0x300u;
    flags(obj) = f;
    if ((bits & 2u) == 0)
        f = flags(obj) & 0xfffffbffu;
    else
        f = flags(obj) | 0x400u;
    flags(obj) = f;
    return 1u;
}

// orig zettai 0x00122010, mugen-1 0x00122228, mugen-2 0x00122090, eigou-1 0x00122228, eigou-2 0x00122228; cluster 597
// For a kind 4 object: stores t at +0x30, limited to the range 0 .. duration (the description's halfword at +0xe in 1/60
// seconds), and sets bit 11. 1 when done, else 0.
uint32_t Cg_SetTime(float t, gptr<void> mgr, gptr<void> obj)
{
    if (!obj || kind(obj) != 4)
        return 0u;
    const float dur = static_cast<float>(static_cast<int32_t>(field<uint16_t>(gptr<void>(field<uint32_t>(obj, kOffDesc)), 0xe))) *
                      ::ga2::floatFromBits(0x3c888888u);
    const float m = !(t < dur) ? dur : t;
    if (m < 0.0f)
        field<uint32_t>(obj, 0x30) = 0u;
    else if (t < dur)
        field<float>(obj, 0x30) = t;
    else
        field<float>(obj, 0x30) = dur;
    flags(obj) = flags(obj) | 0x800u;
    return 1u;
}

// orig zettai 0x001220a0, mugen-1 0x001222b8, mugen-2 0x00122120, eigou-1 0x001222b8, eigou-2 0x001222b8; cluster 598
// For a kind 4 object: the float at +0x30 (the time of Cg_SetTime); 0.0 for anything else.
float Cg_GetTime(gptr<void> mgr, gptr<void> obj)
{
    if (obj && kind(obj) == 4)
        return field<float>(obj, 0x30);
    return 0.0f;
}

// orig zettai 0x001220d0, mugen-1 0x001222e8, mugen-2 0x00122150, eigou-1 0x001222e8, eigou-2 0x001222e8; cluster 599
// For a kind 4 object: its duration (the description's halfword at +0xc in 1/60 seconds) as a float; else 0.
float Cg_GetDuration(gptr<void> mgr, gptr<void> obj)
{
    if (obj && kind(obj) == 4)
        return static_cast<float>(static_cast<int32_t>(field<uint16_t>(gptr<void>(field<uint32_t>(obj, kOffDesc)), 0xc))) *
               ::ga2::floatFromBits(0x3c888888u);
    return 0.0f;
}

// orig zettai 0x00122160, mugen-1 0x00122378, mugen-2 0x001221e0, eigou-1 0x00122378, eigou-2 0x00122378; cluster 601
// Bit 29 of the object's flags.
uint32_t Cg_TestVisible(gptr<void> mgr, gptr<void> obj)
{
    if (obj)
        return (flags(obj) & 0x20000000u) != 0u ? 1u : 0u;
    return 0u;
}

// orig zettai 0x00122180, mugen-1 0x00122398, mugen-2 0x00122200, eigou-1 0x00122398, eigou-2 0x00122398; cluster 602
// Sets (flag != 0) or clears bit 30 of the object's flags. 1 when the object exists, else 0.
uint32_t Cg_SetBit30(gptr<void> mgr, gptr<void> obj, int32_t flag)
{
    if (!obj)
        return 0u;
    if (flag == 0)
        flags(obj) = flags(obj) & 0xbfffffffu;
    else
        flags(obj) = flags(obj) | 0x40000000u;
    return 1u;
}

// orig zettai 0x00122260, mugen-1 0x00122478, mugen-2 0x001222e0, eigou-1 0x00122478, eigou-2 0x00122478; cluster 605
// For a kind 0 object: the rectangle (x, y, x + w, y + h) from the floats at +0x3c, +0x40, +0x4c, +0x50 into out[0..3].
// 1 when done, else 0.
uint32_t Cg_GetRect(gptr<void> mgr, gptr<void> obj, gptr<float> out)
{
    if (!obj || kind(obj) != 0)
        return 0u;
    out[0] = field<float>(obj, 0x3c);
    out[1] = field<float>(obj, 0x40);
    out[2] = field<float>(obj, 0x3c) + field<float>(obj, 0x4c);
    out[3] = field<float>(obj, 0x40) + field<float>(obj, 0x50);
    return 1u;
}

// orig zettai 0x00122560, mugen-1 0x00122778, mugen-2 0x001225e0, eigou-1 0x00122778, eigou-2 0x00122778; cluster 612
// For a kind 0, 1 or 2 object: stores the colour (a, b, c, d: bytes, packed d << 24 | a << 16 | b << 8 | c) at +0x38.
// 1 when done, else 0.
uint32_t Cg_SetColor(gptr<void> mgr, gptr<void> obj, uint32_t a, uint32_t b, uint32_t c, uint32_t d)
{
    if (!obj)
        return 0u;
    const int32_t k = kind(obj);
    bool refused = false;
    if (k != 0 && k != 1)
        refused = k != 2;
    if (refused)
        return 0u;
    field<uint32_t>(obj, 0x38) = ((d & 0xffu) << 24) | ((a & 0xffu) << 16) | ((b & 0xffu) << 8) | (c & 0xffu);
    return 1u;
}

// orig zettai 0x00122660, mugen-1 0x00122878, mugen-2 0x001226e0, eigou-1 0x00122878, eigou-2 0x00122878; cluster 614
// The word at +0xc; 0 when the object is null.
uint32_t Cg_GetWord0C(gptr<void> mgr, gptr<void> obj)
{
    if (obj)
        return field<uint32_t>(obj, 0xc);
    return 0u;
}

// orig zettai 0x00122738, mugen-1 0x00122950, mugen-2 0x001227b8, eigou-1 0x00122950, eigou-2 0x00122950; cluster 618
// Tests a flag by selector: 1 is bit 0, 2 is bit 1; anything else (and a null object) is 0.
uint32_t Cg_TestFlagBySelector(gptr<void> mgr, gptr<void> obj, int32_t which)
{
    if (!obj)
        return 0u;
    if (which == 1)
        return (flags(obj) & 1u) != 0u ? 1u : 0u;
    if (which == 2)
        return (flags(obj) & 2u) != 0u ? 1u : 0u;
    return 0u;
}

// orig zettai 0x00122798, mugen-1 0x001229b0, mugen-2 0x00122818, eigou-1 0x001229b0, eigou-2 0x001229b0; cluster 619
// A value from curve number `curve` (a table of 100 signed halfwords per curve) at position x in 0 .. 1, linearly
// interpolated between the two nearest samples and scaled by 1/4096. The position is clamped to the table.
float Cg_SampleCurve(float x, int32_t curve)
{
    const float scaled = x * 100.0f;
    int32_t i = ::ga2::cvtWS(scaled);
    if (i < 0)
        i = 0;
    else if (!(i < 100))
        i = 99;
    const uint32_t base = static_cast<uint32_t>(curve) * 100u;
    if (i == 99)
        return static_cast<float>(static_cast<int32_t>(::ga2::load<int16_t>(kData_CurveTable + (base + 99u) * 2u))) *
               ::ga2::floatFromBits(0x39800000u);
    const uint32_t at = (base + static_cast<uint32_t>(i)) * 2u;
    const float frac = x * 100.0f - static_cast<float>(i);
    const float s0 = static_cast<float>(static_cast<int32_t>(::ga2::load<int16_t>(kData_CurveTable + at)));
    const float s1 = static_cast<float>(static_cast<int32_t>(::ga2::load<int16_t>(kData_CurveTable + at + 2u)));
    return (s0 * (1.0f - frac) + s1 * frac) * ::ga2::floatFromBits(0x39800000u);
}
GA2_END_DISC_NS
