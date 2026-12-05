// Cg animation steppers of the game proper (wave t3). Offsets of the families (A = zettai + mugen-2, B = mugen-1 + eigou-2,
// C = eigou-1) are from the instruction listings.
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
    using ::ga2::at;
}

// orig zettai 0x001d4740, mugen-1 0x001ec970, mugen-2 0x001d61e0, eigou-1 0x001f6988, eigou-2 0x001ed550; cluster 3373
// Advances the time (float at +0x84) by delta while it is below the duration (+0x80) and delta is positive, clamping it to the
// duration, and blends the pair of floats (+0x70, +0x74) towards (+0x78, +0x7c) by time / duration into the slot the index
// word at +0x9c picks (slot i is at +0x58 + i * 8 (x) and +0x5c + i * 8 (y)). Then, for the two slots (the entries at +0x50 and
// +0x54, a zero entry is skipped), Cg_SetPosition(x + float at +0x88, y + float at +0x8c, manager at +0x4c, entry). On eigou-1
// the slot other than the +0x9c one is first recomputed from the +0x9c slot minus the (+0x78, +0x7c) offset plus (+0x70, +0x74)
// when the word at +0xa4 is 6.
void Game_StepCgPairAnim(gptr<void> self, float delta)
{
    const float f2 = field<float>(self, 0x84);
    const float f1 = field<float>(self, 0x80);
    if (f2 < f1)
    {
        if (0.0f < delta)
        {
            const float f12 = f2 + delta;
            field<float>(self, 0x84) = f12; // swc1 in the delay slot of the branch
            float f4 = f1;
            if (!(f1 < f12))
                f4 = f12;
            const float f3 = ::ga2::fdivS(f4, f1);
            const float f1b = field<float>(self, 0x78);
            const float f0a = field<float>(self, 0x70);
            const uint32_t idx = field<uint32_t>(self, 0x9C);
            field<float>(self, 0x84) = f4;
            const uint32_t a0 = (idx << 3) + self.addr + 8u;
            const float f2b = 1.0f - f3;
            const float x = f0a * f3 + f1b * f2b;
            field<float>(gptr<void>(a0), 0x50) = x;
            const float f1c = field<float>(self, 0x74);
            const float f0c = field<float>(self, 0x7C);
            const float y = f1c * f3 + f0c * f2b;
            field<float>(gptr<void>(a0), 0x54) = y;
        }
    }
#if GA2_FAMILY_IS(C)
    uint32_t s1 = self.addr + 0x58u;
    uint32_t s2 = self.addr + 0x50u;
    for (int32_t s3 = 0;;)
    {
        const uint32_t a1 = field<uint32_t>(gptr<void>(s2), 0);
        if (a1 != 0u)
        {
            float f13;
            float f0;
            float f1;
            if (field<uint32_t>(self, 0xA4) == 6u && field<uint32_t>(self, 0x9C) != static_cast<uint32_t>(s3))
            {
                const uint32_t v0 = (field<uint32_t>(self, 0x9C) << 3) + self.addr + 8u;
                float f2c = field<float>(gptr<void>(v0), 0x50);
                f2c = f2c + field<float>(self, 0x70);
                f2c = f2c - field<float>(self, 0x78);
                field<float>(gptr<void>(s1), 0) = f2c;
                f13 = field<float>(gptr<void>(v0), 0x54);
                f13 = f13 + field<float>(self, 0x74);
                f13 = f13 - field<float>(self, 0x7C);
                field<float>(gptr<void>(s1), 4) = f13;
                f0 = f2c;
                f1 = f13;
            }
            else
            {
                f0 = field<float>(gptr<void>(s1), 0);
                f1 = field<float>(gptr<void>(s1), 4);
            }
            const float f12 = field<float>(self, 0x88) + f0;
            const float f13b = field<float>(self, 0x8C) + f1;
            Cg_SetPosition(f12, f13b, gptr<void>(field<uint32_t>(self, 0x4C)), gptr<void>(a1));
        }
        s3 += 1;
        s2 += 4u;
        if (!(s3 < 2))
            break;
        s1 += 8u;
    }
#else
    uint32_t s1 = self.addr + 0x5Cu;
    uint32_t s2 = self.addr + 0x50u;
    for (int32_t s3 = 1;;)
    {
        const uint32_t v0 = field<uint32_t>(gptr<void>(s2), 0);
        s2 += 4u;
        if (v0 != 0u)
        {
            const float f0 = field<float>(gptr<void>(s1), static_cast<uint32_t>(-4));
            const float f1 = field<float>(gptr<void>(s1), 0);
            const float f12 = field<float>(self, 0x88) + f0;
            const float f13 = field<float>(self, 0x8C) + f1;
            Cg_SetPosition(f12, f13, gptr<void>(field<uint32_t>(self, 0x4C)), gptr<void>(v0));
        }
        s3 -= 1;
        s1 += 8u;
        if (!(s3 >= 0))
            break;
    }
#endif
}
GA2_END_DISC_NS
