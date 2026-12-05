// AdvMode::CBalloonWin::vfn_2 (wave t3): the per-frame update of the balloon window's blend. The object holds a time (+0x1a4) and
// a duration (+0x1a0), a record of nine words at +0xe0 (an index and eight floats: the current blend) between a start record at
// +0x104 and an end record at +0x128 (the same layout), a second blend of seven floats (+0x14c from +0x168 to +0x184) and the
// Cg objects at +0x50 + 4 * index with the Cg manager at +0x48. On eigou-1 every state offset is 0x18 higher (the +0x48 manager
// and the +0x50 object table stay).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

#if GA2_FAMILY_IS(C)
    constexpr uint32_t S = 0x18;
#else
    constexpr uint32_t S = 0;
#endif
}

// orig zettai 0x001cfa18, mugen-1 0x001e7520, mugen-2 0x001d14b8, eigou-1 0x001f1470, eigou-2 0x001e8100; cluster 3289
// Vtable slot 2 of AdvMode::CBalloonWin (RTTI, db/vtables.tsv). While the time t (+0x1a4) is not negative: t += dt (stored);
// when the duration (+0x1a0) is reached, t = -1.0 and the blend records are copied from their end records; otherwise
// f = Cg_SampleCurve(t / duration, 6) and each blended float is start + (end - start) * f (8 floats of the record at +0xe4, 7
// floats at +0x14c). Then, with the index word at +0xe0 (nothing when negative) naming the Cg object at +0x50 + 4 * index: when
// the float at +0x100 is 0 the object is hidden if it is visible (the last step is a tail call of Cg_SetVisible, so its result
// is the original's v0); otherwise it is shown if it is hidden and its time is set to duration * (+0x100).
void AdvMode_CBalloonWin_vfn_2(gptr<void> self, float dt)
{
    const float zero = 0.0f; // mtc1 $zero
    const float t = field<float>(self, 0x1A4 + S);
    if (zero <= t)
    {
        const float f12 = t + dt;
        const float duration = field<float>(self, 0x1A0 + S);
        field<float>(self, 0x1A4 + S) = f12;
        if (duration <= f12)
        {
            field<uint32_t>(self, 0x1A4 + S) = 0xBF800000u; // -1.0f
            const uint64_t v0 = field<uint64_t>(self, 0x128 + S);
            const uint64_t v1 = field<uint64_t>(self, 0x130 + S);
            const uint64_t a0 = field<uint64_t>(self, 0x138 + S);
            const uint64_t a1 = field<uint64_t>(self, 0x140 + S);
            field<uint64_t>(self, 0xE0 + S) = v0;
            field<uint64_t>(self, 0xE8 + S) = v1;
            field<uint64_t>(self, 0xF0 + S) = a0;
            field<uint64_t>(self, 0xF8 + S) = a1;
            field<uint32_t>(self, 0x100 + S) = field<uint32_t>(self, 0x148 + S);
            const uint64_t w0 = field<uint64_t>(self, 0x184 + S);
            const uint64_t w1 = field<uint64_t>(self, 0x18C + S);
            const uint64_t w2 = field<uint64_t>(self, 0x194 + S);
            const uint32_t w3 = field<uint32_t>(self, 0x19C + S);
            field<uint64_t>(self, 0x14C + S) = w0;
            field<uint64_t>(self, 0x154 + S) = w1;
            field<uint64_t>(self, 0x15C + S) = w2;
            field<uint32_t>(self, 0x164 + S) = w3;
        }
        else
        {
            const float x = ::ga2::fdivS(f12, duration);
            const float f16 = Cg_SampleCurve(x, 6);
            float f7 = field<float>(self, 0x12C + S);
            float f0 = field<float>(self, 0x13C + S);
            float f8 = field<float>(self, 0x108 + S);
            float f9 = field<float>(self, 0x10C + S);
            float f11 = field<float>(self, 0x110 + S);
            f7 = f7 - f8;
            float f12b = field<float>(self, 0x114 + S);
            float f13 = field<float>(self, 0x118 + S);
            float f14 = field<float>(self, 0x11C + S);
            float f15 = field<float>(self, 0x120 + S);
            f0 = f0 - f13;
            float f10 = field<float>(self, 0x124 + S);
            f7 = f7 * f16;
            float f4 = field<float>(self, 0x130 + S);
            float f5 = field<float>(self, 0x134 + S);
            float f6 = field<float>(self, 0x138 + S);
            f4 = f4 - f9;
            float f1 = field<float>(self, 0x140 + S);
            f5 = f5 - f11;
            float f2 = field<float>(self, 0x144 + S);
            f6 = f6 - f12b;
            float f3 = field<float>(self, 0x148 + S);
            f1 = f1 - f14;
            f2 = f2 - f15;
            f3 = f3 - f10;
            f4 = f4 * f16;
            f5 = f5 * f16;
            f6 = f6 * f16;
            f0 = f0 * f16;
            f1 = f1 * f16;
            f2 = f2 * f16;
            f3 = f3 * f16;
            f8 = f8 + f7;
            f9 = f9 + f4;
            f11 = f11 + f5;
            f12b = f12b + f6;
            f13 = f13 + f0;
            field<float>(self, 0xE4 + S) = f8;
            f14 = f14 + f1;
            field<float>(self, 0xE8 + S) = f9;
            f15 = f15 + f2;
            field<float>(self, 0xEC + S) = f11;
            f10 = f10 + f3;
            field<float>(self, 0xF0 + S) = f12b;
            field<float>(self, 0xF4 + S) = f13;
            field<float>(self, 0xF8 + S) = f14;
            field<float>(self, 0xFC + S) = f15;
            field<float>(self, 0x100 + S) = f10;
            for (uint32_t i = 0; i < 3; ++i)
            {
                float g2 = field<float>(self, 0x168 + S + i * 8u);
                float g0 = field<float>(self, 0x184 + S + i * 8u);
                g0 = g0 - g2;
                g0 = g0 * f16;
                g2 = g2 + g0;
                field<float>(self, 0x14C + S + i * 8u) = g2;
                float g1 = field<float>(self, 0x16C + S + i * 8u);
                g0 = field<float>(self, 0x188 + S + i * 8u);
                g0 = g0 - g1;
                g0 = g0 * f16;
                g1 = g1 + g0;
                field<float>(self, 0x150 + S + i * 8u) = g1;
            }
            float h1 = field<float>(self, 0x180 + S);
            float h0 = field<float>(self, 0x19C + S);
            h0 = h0 - h1;
            h0 = h0 * f16;
            h1 = h1 + h0;
            field<float>(self, 0x164 + S) = h1;
        }
    }
    const int32_t index = field<int32_t>(self, 0xE0 + S);
    if (index < 0)
        return;
    const float f0 = field<float>(self, 0x100 + S);
    const gptr<void> obj(field<uint32_t>(self, 0x50 + static_cast<uint32_t>(index) * 4u));
    if (f0 == zero)
    {
        if (Cg_TestVisible(gptr<void>(field<uint32_t>(self, 0x48)), obj) == 0u)
            return;
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), obj, 0); // tail call (j)
        return;
    }
    if (Cg_TestVisible(gptr<void>(field<uint32_t>(self, 0x48)), obj) == 0u)
        Cg_SetVisible(gptr<void>(field<uint32_t>(self, 0x48)), obj, 1);
    const float d = Cg_GetDuration(gptr<void>(field<uint32_t>(self, 0x48)), obj);
    const float f12c = field<float>(self, 0x100 + S);
    Cg_SetTime(d * f12c, gptr<void>(field<uint32_t>(self, 0x48)), obj);
}
GA2_END_DISC_NS
