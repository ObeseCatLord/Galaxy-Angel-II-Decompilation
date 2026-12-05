// The image manager's per-frame update and setters of the common library (N4, group B), the siblings of
// common/cgman_obj.cpp: colour blending, the fade of kind 0 and 2 objects, the timed update of kind 4 objects (objects
// with parts and keyframes) and the walk over the manager's circular list. The object layout is as described in
// cgman_obj.cpp (kind +8, flags +0x10, description +0x28, parts +0x2c); the other members are named by offset.
//
// Division is the EE's: a zero divisor gives the largest float with the quotient's sign (no trap), as the recompiled
// code's helper does (the FCR31 flag bits it also sets are not modelled).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
    using ::ga2::floatFromBits;

    float divS(float a, float b)
    {
        if (b == 0.0f)
            return std::signbit(a) != std::signbit(b) ? -3.402823466e+38f : 3.402823466e+38f;
        return a / b;
    }
    // lwc1 + cvt.s.w
    float intToFloat(uint32_t addr) { return static_cast<float>(at<int32_t>(addr)); }
}

// orig zettai 0x0011c540, mugen-1 0x0011c758, mugen-2 0x0011c5c0, eigou-1 0x0011c758, eigou-2 0x0011c758; cluster 525
// Blends two colours byte by byte: per byte c0 * (1 - t) + c1 * t in float arithmetic, truncated back to a byte position
// by CVT.W.S (a value of 2^31 or more takes the original's two-step conversion). The four results are packed back with
// the bytes in their places (bits 16..23, 8..15, 0..7, 24..31 are computed in that order). (The original's branches on a
// negative byte value are dead: the bytes come from a mask of 0xff.)
uint32_t Common_LerpColor(float t, uint32_t c0, uint32_t c1)
{
    const float f3 = floatFromBits(0x3f800000u) - t;
    const float lim = floatFromBits(0x4f000000u);
    auto channel = [&](uint32_t shift) -> uint32_t {
        const float fa = static_cast<float>(static_cast<int32_t>((c0 >> shift) & 0xffu));
        const float f2 = fa * f3;
        const float fb = static_cast<float>(static_cast<int32_t>((c1 >> shift) & 0xffu));
        float f0 = fb * t;
        f0 = f2 + f0;
        int32_t r = ::ga2::cvtWS(f0);
        if (lim <= f0)
        {
            // UNVERIFIED: needs a byte result of 2^31 or more (t far outside 0 .. 1)
            f0 = f0 - lim;
            r = ::ga2::cvtWS(f0) | static_cast<int32_t>(0x80000000u);
        }
        return static_cast<uint32_t>(r);
    };
    const uint32_t t0 = channel(16);
    const uint32_t a3 = channel(8);
    const uint32_t a2 = channel(0);
    const uint32_t v1 = channel(24);
    const uint32_t lo = a2 | (a3 << 8);
    const uint32_t hi = (t0 << 16) | (v1 << 24);
    return hi | lo;
}

// orig zettai 0x0011d2c0, mugen-1 0x0011d4d8, mugen-2 0x0011d340, eigou-1 0x0011d4d8, eigou-2 0x0011d4d8; cluster 530
// Applies the keyframes to the parts of a kind 4 object (description +0x28: part count at +0x14, one 0x40 byte
// description from +0x18 per part whose word +0x28 bit 3 selects the second time; parts at +0x2c). The two times of the
// object (+0x30, +0x34) are converted to 1/60 s frames. flag != 0 skips the parts whose bit 3 is clear. For each part (its
// word +0x68 names a keyframe list: count at +4, 0x2c byte keys from +8, the first word of a key is its frame) the key
// pair around the frame is found; beyond the last key the part takes the last key's values, otherwise the values are
// interpolated with four sampled curves (Cg_SampleCurve; the curve numbers are bytes of the later key) and the colour
// with Common_LerpColor. The part receives: colour +0x38, position +0x3c / +0x40 (plus the object's +0x38 / +0x3c),
// +0x54 / +0x58 / +0x5c (key words +0xc, +8, +0x10 scaled by a constant near pi / 180: angles), +0x60 / +0x64 (key words
// +0x14, +0x18 scaled by 0.01).
void Cg_ApplyKeyframes(gptr<void> obj, int32_t flag)
{
    const float k60 = floatFromBits(0x42700000u);
    const float f22 = floatFromBits(0x3c23d70au);
    const float f21 = floatFromBits(0x3c8efa34u);
    const float f23 = floatFromBits(0x3f800000u);
    float f1 = field<float>(obj, 0x30) * k60;
    float f0 = field<float>(obj, 0x34) * k60;
    const uint32_t desc = field<uint32_t>(obj, 0x28);
    const uint32_t count = at<uint32_t>(desc + 0x14u);
    const uint32_t partDescs = desc + 0x18u;
    const int32_t frameA = ::ga2::cvtWS(f1);
    const int32_t frameB = ::ga2::cvtWS(f0);
    if (count == 0u)
        return;
    for (uint32_t i = 0; i < count; ++i)
    {
        const uint32_t s4 = at<uint32_t>(field<uint32_t>(obj, 0x2c) + i * 4u);
        if (s4 == 0u)
            continue;
        const uint32_t partFlags = at<uint32_t>(i * 64u + partDescs + 0x28u);
        const uint32_t a3 = at<uint32_t>(s4 + 0x68u);
        float f3;
        int32_t a1;
        if ((partFlags & 8u) != 0u)
        {
            a1 = frameB;
            f3 = field<float>(obj, 0x34);
        }
        else
        {
            if (flag != 0)
                continue;
            f3 = field<float>(obj, 0x30);
            a1 = frameA;
        }
        const uint32_t cnt = at<uint32_t>(a3 + 4u);
        uint32_t s3 = a3 + 8u;
        uint32_t s5 = s3;
        uint32_t k = 0;
        if (cnt != 0u)
        {
            if (!(a1 < at<int32_t>(s3)))
            {
                for (;;)
                {
                    k = k + 1u;
                    s5 = s3;
                    const bool more = k < cnt;
                    s3 = s3 + 0x2cu;
                    if (!more)
                        break;
                    if (a1 < at<int32_t>(s3))
                        break;
                }
            }
        }
        if (k == cnt)
        {
            // past the last key (or no keys): the last key's values
            const uint32_t key = a3 + k * 0x2cu - 0x24u;
            const uint32_t w4 = at<uint32_t>(key + 4u);
            const uint32_t b6 = at<uint8_t>(key + 6u);
            at<uint32_t>(s4 + 0x38u) = (b6 << 16) | ((w4 >> 24) << 24) | (w4 & 0xffffu);
            f0 = intToFloat(key + 0x14u);
            f0 = f0 * f22;
            at<float>(s4 + 0x60u) = f0;
            f1 = intToFloat(key + 0x18u);
            f1 = f1 * f22;
            at<float>(s4 + 0x64u) = f1;
            f0 = intToFloat(key + 0xcu);
            f0 = f0 * f21;
            at<float>(s4 + 0x54u) = f0;
            f1 = intToFloat(key + 8u);
            f1 = f1 * f21;
            at<float>(s4 + 0x58u) = f1;
            f0 = intToFloat(key + 0x10u);
            f0 = f0 * f21;
            at<float>(s4 + 0x5cu) = f0;
            f1 = intToFloat(key + 0x20u);
            at<float>(s4 + 0x3cu) = f1;
            float f2 = intToFloat(key + 0x24u);
            at<float>(s4 + 0x40u) = f2;
            f0 = field<float>(obj, 0x38);
            f1 = f1 + f0;
            at<float>(s4 + 0x3cu) = f1;
            f0 = field<float>(obj, 0x3c);
            f2 = f2 + f0;
            at<float>(s4 + 0x40u) = f2;
            continue;
        }
        // between the keys s5 and s3
        const int32_t tp = at<int32_t>(s5);
        const int32_t tn = at<int32_t>(s3);
        float f20;
        if (tp < tn)
        {
            f1 = static_cast<float>(tp);
            const float f2 = floatFromBits(0x3c888888u);
            f0 = static_cast<float>(tn);
            f1 = f1 * f2;
            f0 = f0 * f2;
            f3 = f3 - f1;
            f0 = f0 - f1;
            f20 = divS(f3, f0);
        }
        else
        {
            f20 = floatFromBits(0x3f800000u);
        }
        const uint32_t s1 = s5 + 0x20u;
        const uint32_t s2 = s3 + 0x20u;
        float c = Cg_SampleCurve(f20, static_cast<int32_t>(at<uint8_t>(s3 + 0x29u)));
        const uint32_t s0 = s4 + 0x3cu;
        at<uint32_t>(s4 + 0x38u) = Common_LerpColor(c, at<uint32_t>(s5 + 4u), at<uint32_t>(s3 + 4u));
        c = Cg_SampleCurve(f20, static_cast<int32_t>(at<uint8_t>(s3 + 0x28u)));
        f1 = intToFloat(s1);
        const float f5 = f23 - c;
        float f4 = intToFloat(s1 + 4u);
        float f2 = intToFloat(s2 + 4u);
        f3 = intToFloat(s2);
        f1 = f1 * f5;
        f4 = f4 * f5;
        f2 = f2 * c;
        f3 = f3 * c;
        f4 = f4 + f2;
        f1 = f1 + f3;
        at<float>(s0 + 4u) = f4;
        at<float>(s0) = f1;
        f0 = field<float>(obj, 0x38);
        f1 = f1 + f0;
        at<float>(s0) = f1;
        f1 = field<float>(obj, 0x3c);
        f0 = at<float>(s4 + 0x40u);
        f0 = f0 + f1;
        at<float>(s4 + 0x40u) = f0;
        c = Cg_SampleCurve(f20, static_cast<int32_t>(at<uint8_t>(s3 + 0x2bu)));
        f1 = intToFloat(s5 + 0x14u);
        f3 = c;
        f0 = intToFloat(s3 + 0x14u);
        f2 = f23 - f3;
        f1 = f1 * f22;
        f0 = f0 * f22;
        f1 = f1 * f2;
        f0 = f0 * f3;
        f1 = f1 + f0;
        at<float>(s4 + 0x60u) = f1;
        f0 = intToFloat(s5 + 0x18u);
        f1 = intToFloat(s3 + 0x18u);
        f0 = f0 * f22;
        f1 = f1 * f22;
        f0 = f0 * f2;
        f1 = f1 * f3;
        f0 = f0 + f1;
        at<float>(s4 + 0x64u) = f0;
        c = Cg_SampleCurve(f20, static_cast<int32_t>(at<uint8_t>(s3 + 0x2au)));
        f1 = intToFloat(s5 + 0xcu);
        f3 = c;
        f0 = intToFloat(s3 + 0xcu);
        f2 = f23 - f3;
        f1 = f1 * f21;
        f0 = f0 * f21;
        f1 = f1 * f2;
        f0 = f0 * f3;
        f1 = f1 + f0;
        at<float>(s4 + 0x54u) = f1;
        f0 = intToFloat(s5 + 8u);
        f1 = intToFloat(s3 + 8u);
        f0 = f0 * f21;
        f1 = f1 * f21;
        f0 = f0 * f2;
        f1 = f1 * f3;
        f0 = f0 + f1;
        at<float>(s4 + 0x58u) = f0;
        f1 = intToFloat(s5 + 0x10u);
        f0 = intToFloat(s3 + 0x10u);
        f1 = f1 * f21;
        f0 = f0 * f21;
        f1 = f1 * f2;
        f0 = f0 * f3;
        f1 = f1 + f0;
        at<float>(s4 + 0x5cu) = f1;
    }
}

// orig zettai 0x0011d700, mugen-1 0x0011d918, mugen-2 0x0011d780, eigou-1 0x0011d918, eigou-2 0x0011d918; cluster 531
// Advances the times of a kind 4 object (flags bit 29 set, else nothing): +0x30 by dt, with the description's start and
// end frames (halfwords +0xc and +0xe, in 1/60 s) as limits. Flag bits: 0x100 "play to the end" (with 0x200 and the
// current time before the start: jumps to the start and sets bit 2; at the end: sets the time to the end, clears
// 0x100/0x200 and bits 0 and 1, and with 0x400 also clears bit 29 of the object and its parts), 0x800 cleared after use,
// 0x1000 "second time frozen" (else +0x34 advances by dt and wraps into 0 .. end). Finishes with Cg_ApplyKeyframes; the
// flag it passes is 1 only when bit 0x100 was clear and 0 otherwise.
void Cg_UpdateTimed(float dt, gptr<void> obj)
{
    uint32_t a2 = field<uint32_t>(obj, 0x10);
    if ((a2 & 0x20000000u) == 0)
        return;
    const uint32_t t1 = a2;
    const uint32_t desc = field<uint32_t>(obj, 0x28);
    int32_t a1 = 1;
    const float k = floatFromBits(0x3c888888u);
    const uint32_t v0c = at<uint16_t>(desc + 0xcu);
    const uint32_t v1e = at<uint16_t>(desc + 0xeu);
    float fs = static_cast<float>(static_cast<int32_t>(v0c));
    const float cur = field<float>(obj, 0x30);
    float fe = static_cast<float>(static_cast<int32_t>(v1e));
    const float newT = cur + dt;
    fs = fs * k;
    fe = fe * k;
    if ((a2 & 0x100u) != 0u)
    {
        bool matched = false;
        if ((a2 & 0x200u) != 0u && fs <= fe && cur <= fs && fs <= newT)
            matched = true;
        if (matched)
        {
            field<float>(obj, 0x30) = fs;
            const uint32_t flags = ((a2 & 0xfffffcffu) & 0xfffffffeu) | 4u;
            field<uint32_t>(obj, 0x10) = flags;
            a2 = flags;
            a1 = 0;
        }
        else if (!(fe <= newT))
        {
            field<float>(obj, 0x30) = newT;
            a1 = 0;
        }
        else
        {
            a1 = 0;
            bool reload = false;
            if ((t1 & 0x400u) != 0u)
            {
                const uint32_t cleared = t1 & 0xdfffffffu;
                field<uint32_t>(obj, 0x10) = cleared;
                const uint32_t parts = at<uint32_t>(desc + 0x14u);
                a2 = cleared;
                if (parts != 0u)
                {
                    a2 = 0xdfffffffu;
                    uint32_t i = 0;
                    for (;;)
                    {
                        const uint32_t part = at<uint32_t>(i * 4u + field<uint32_t>(obj, 0x2c));
                        i = i + 1u;
                        if (part != 0u)
                            at<uint32_t>(part + 0x10u) = at<uint32_t>(part + 0x10u) & a2;
                        if (!(i < parts))
                            break;
                    }
                    reload = true;
                }
            }
            if (reload)
                a2 = field<uint32_t>(obj, 0x10);
            uint32_t v0 = a2 & 0xfffff8ffu;
            field<float>(obj, 0x30) = fe;
            v0 = v0 & 0xfffffffcu;
            field<uint32_t>(obj, 0x10) = v0;
            a2 = v0;
            a1 = 0;
        }
    }
    if ((a2 & 0x800u) != 0u)
    {
        a1 = 0;
        a2 = a2 & 0xfffff7ffu;
        field<uint32_t>(obj, 0x10) = a2;
    }
    if ((a2 & 0x1000u) == 0u)
    {
        float f0 = field<float>(obj, 0x34);
        f0 = f0 + dt;
        field<float>(obj, 0x34) = f0;
        if (fe <= f0)
        {
            do
            {
                f0 = f0 - fe;
            } while (fe <= f0);
            field<float>(obj, 0x34) = f0;
        }
    }
    Cg_ApplyKeyframes(obj, a1);
}

// orig zettai 0x0011e9d8, mugen-1 0x0011ebf0, mugen-2 0x0011ea58, eigou-1 0x0011ebf0, eigou-2 0x0011ebf0; cluster 540
// The fade of a kind 0 or 2 object (flags bit 29 set, else nothing): bit 0 fades in, bit 1 fades out (bit 0 wins). The
// time at +0x70 advances by dt toward the length at +0x74. At the end a fade-in sets the alpha byte (bits 24..31 of the
// colour word at +0x38) to 0xff and clears bit 0; a fade-out clears the alpha byte and clears bits 29 and 1. Before the
// end the alpha is time / length (fade-in) or 1 - time / length (fade-out) times 255, converted by CVT.W.S (a value of
// 2^31 or more takes the original's two-step conversion).
void Cg_UpdateFade(float dt, gptr<void> mgr, gptr<void> obj)
{
    const uint32_t a3 = field<uint32_t>(obj, 0x10);
    if ((a3 & 0x20000000u) == 0)
        return;
    float f0;
    if ((a3 & 1u) != 0u)
    {
        f0 = field<float>(obj, 0x70);
        float f1 = field<float>(obj, 0x74);
        f0 = f0 + dt;
        field<float>(obj, 0x70) = f0;
        if (f1 <= f0)
        {
            const uint32_t v1 = (field<uint32_t>(obj, 0x38) & 0x00ffffffu) | 0xff000000u;
            field<uint32_t>(obj, 0x38) = v1;
            field<uint32_t>(obj, 0x10) = a3 & 0xfffffffeu;
            return;
        }
        f1 = divS(f0, f1);
        f0 = floatFromBits(0x437f0000u);
        f0 = f1 * f0;
    }
    else
    {
        if ((a3 & 2u) == 0u)
            return;
        f0 = field<float>(obj, 0x70);
        float f1 = field<float>(obj, 0x74);
        f0 = f0 + dt;
        field<float>(obj, 0x70) = f0;
        if (f1 <= f0)
        {
            const uint32_t v0 = field<uint32_t>(obj, 0x38) & 0x00ffffffu;
            field<uint32_t>(obj, 0x10) = a3 & 0xdffffffdu;
            field<uint32_t>(obj, 0x38) = v0;
            return;
        }
        f0 = divS(f0, f1);
        f1 = floatFromBits(0x3f800000u);
        const float f2 = floatFromBits(0x437f0000u);
        f1 = f1 - f0;
        f0 = f1 * f2;
    }
    const float lim = floatFromBits(0x4f000000u);
    int32_t a0 = ::ga2::cvtWS(f0);
    if (lim <= f0)
    {
        // UNVERIFIED: needs an alpha of 2^31 or more
        f0 = f0 - lim;
        a0 = ::ga2::cvtWS(f0) | static_cast<int32_t>(0x80000000u);
    }
    const uint32_t v0 = field<uint32_t>(obj, 0x38);
    field<uint32_t>(obj, 0x38) = (v0 & 0x00ffffffu) | (static_cast<uint32_t>(a0) << 24);
}

// orig zettai 0x00120560, mugen-1 0x00120778, mugen-2 0x001205e0, eigou-1 0x00120778, eigou-2 0x00120778; cluster 556
// Walks the manager's circular list (word 0 of a node is the next node; the list head is the argument): the nodes that
// have kind 0 or 2 (word +8) get Cg_UpdateFade(dt, head, node), kind 4 get Cg_UpdateTimed(dt, node), others nothing.
void Cg_UpdateAll(float dt, gptr<void> list)
{
    const uint32_t head = list.addr;
    uint32_t cursor = at<uint32_t>(head);
    for (;;)
    {
        const uint32_t node = (cursor != head) ? cursor : 0u;
        if (node == 0u)
            return;
        const int32_t kind = at<int32_t>(node + 8u);
        if (kind == 2)
        {
            Cg_UpdateFade(dt, list, gptr<void>(node));
        }
        else if (!(kind < 3))
        {
            if (kind == 4)
                Cg_UpdateTimed(dt, gptr<void>(node));
        }
        else if (kind == 0)
        {
            Cg_UpdateFade(dt, list, gptr<void>(node));
        }
        if (cursor != head)
            cursor = at<uint32_t>(cursor);
    }
}

// orig zettai 0x00122118, mugen-1 0x00122330, mugen-2 0x00122198, eigou-1 0x00122330, eigou-2 0x00122330; cluster 600
// For a kind 4 object: the description's halfword at +0xe in seconds (frames of 1/60 s, as Cg_SetTime's upper limit);
// 0.0 for anything else (and a null object).
float Cg_GetEndTime(gptr<void> mgr, gptr<void> obj)
{
    if (!obj)
        return 0.0f;
    if (field<int32_t>(obj, 8) != 4)
        return 0.0f;
    const uint32_t desc = field<uint32_t>(obj, 0x28);
    const float f1 = floatFromBits(0x3c888888u);
    float f0 = static_cast<float>(static_cast<int32_t>(at<uint16_t>(desc + 0xeu)));
    return f0 * f1;
}

// orig zettai 0x00122228, mugen-1 0x00122440, mugen-2 0x001222a8, eigou-1 0x00122440, eigou-2 0x00122440; cluster 604
// For a kind 0 or 2 object: stores x at +0x3c and y at +0x40. 1 when done, else 0.
uint32_t Cg_SetPosition(float x, float y, gptr<void> mgr, gptr<void> obj)
{
    if (!obj)
        return 0u;
    const int32_t k = field<int32_t>(obj, 8);
    uint32_t refused = 0;
    if (k != 0)
        refused = ((k ^ 2) != 0) ? 1u : 0u;
    if (refused != 0u)
        return 0u;
    field<float>(obj, 0x40) = y;
    field<float>(obj, 0x3c) = x;
    return 1u;
}

// orig zettai 0x001223c0, mugen-1 0x001225d8, mugen-2 0x00122440, eigou-1 0x001225d8, eigou-2 0x001225d8; cluster 608
// For a kind 0, 1 or 2 object: stores three floats at +0x5c, +0x54 and +0x58 (a at +0x54, b at +0x58, c at +0x5c;
// Cg_ApplyKeyframes writes the same members from angles). 1 when done, else 0.
uint32_t Cg_SetFloats54(float a, float b, float c, gptr<void> mgr, gptr<void> obj)
{
    if (!obj)
        return 0u;
    const int32_t k = field<int32_t>(obj, 8);
    uint32_t refused = 0;
    if (k != 0 && (k ^ 1) != 0)
        refused = ((k ^ 2) != 0) ? 1u : 0u;
    if (refused != 0u)
        return 0u;
    field<float>(obj, 0x5c) = c;
    field<float>(obj, 0x54) = a;
    field<float>(obj, 0x58) = b;
    return 1u;
}

// orig zettai 0x00122490, mugen-1 0x001226a8, mugen-2 0x00122510, eigou-1 0x001226a8, eigou-2 0x001226a8; cluster 610
// For a kind 0, 1 or 2 object: the colour word at +0x38 as bytes out[3] = bits 24..31, out[0] = bits 16..23,
// out[1] = bits 8..15, out[2] = bits 0..7 (Cg_SetColor's a, b, c, d are out[0 .. 3]). 1 when done, else 0.
uint32_t Cg_GetColor(gptr<void> mgr, gptr<void> obj, gptr<uint8_t> out)
{
    if (!obj)
        return 0u;
    const int32_t k = field<int32_t>(obj, 8);
    uint32_t refused = 0;
    if (k != 0 && (k ^ 1) != 0)
        refused = ((k ^ 2) != 0) ? 1u : 0u;
    if (refused != 0u)
        return 0u;
    const uint32_t v1 = field<uint32_t>(obj, 0x38);
    out[3] = static_cast<uint8_t>(v1 >> 24);
    out[0] = static_cast<uint8_t>(v1 >> 16);
    out[1] = static_cast<uint8_t>(v1 >> 8);
    out[2] = static_cast<uint8_t>(v1);
    return 1u;
}

// orig zettai 0x001224f0, mugen-1 0x00122708, mugen-2 0x00122570, eigou-1 0x00122708, eigou-2 0x00122708; cluster 611
// For a kind 0, 1 or 2 object: stores a colour given as four bytes in one word (the original spills the word to its
// stack and reads the bytes back): byte 0 -> bits 16..23, byte 1 -> 8..15, byte 2 -> 0..7, byte 3 -> 24..31 of the word
// at +0x38 (Cg_SetColor with its bytes a, b, c, d). 1 when done, else 0.
uint32_t Cg_SetColorBytes(gptr<void> mgr, gptr<void> obj, uint32_t rgba)
{
    if (!obj)
        return 0u;
    const int32_t k = field<int32_t>(obj, 8);
    uint32_t refused = 0;
    if (k != 0 && (k ^ 1) != 0)
        refused = ((k ^ 2) != 0) ? 1u : 0u;
    if (refused != 0u)
        return 0u;
    const uint32_t b0 = rgba & 0xffu;
    const uint32_t b3 = (rgba >> 24) & 0xffu;
    const uint32_t b1 = (rgba >> 8) & 0xffu;
    const uint32_t b2 = (rgba >> 16) & 0xffu;
    field<uint32_t>(obj, 0x38) = ((b0 << 16) | (b3 << 24)) | (b2 | (b1 << 8));
    return 1u;
}

// orig zettai 0x00128cb8, mugen-1 0x00129530, mugen-2 0x00129378, eigou-1 0x00129690, eigou-2 0x00129530; cluster 715
// Ticks the object Common_InitFade initialises. State (+4): 1 adds dt to the time at +0x10 and, at the length at +0xc or
// more, sets the time to the length and the state to 2; 2 sets the state to 0 and, when the word at +0 is 1, initialises
// the object again (Common_InitFade); any other state does nothing.
void Common_UpdateFade(float dt, gptr<void> self)
{
    const int32_t state = field<int32_t>(self, 4);
    if (state == 1)
    {
        float f0 = field<float>(self, 0x10);
        const float f1 = field<float>(self, 0xc);
        f0 = f0 + dt;
        field<float>(self, 0x10) = f0;
        if (f1 <= f0)
        {
            field<float>(self, 0x10) = f1;
            field<uint32_t>(self, 4) = 2u;
        }
        return;
    }
    if (state != 2)
        return;
    const uint32_t mode = field<uint32_t>(self, 0);
    field<uint32_t>(self, 4) = 0u;
    if (mode == 1u)
        Common_InitFade(self);
}
GA2_END_DISC_NS
