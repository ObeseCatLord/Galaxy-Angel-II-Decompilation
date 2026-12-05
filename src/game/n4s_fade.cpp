// A staged fade of up to N layers (N4): the object (0x1c24+ bytes) holds, per layer i, a word at +8*i+4 whose top byte is the
// layer's alpha, a float progress value at +0x1000+4*i, a table of 16-bit step lengths at +0x1800, a count (+0x1c08), the
// number of steps already passed (+0x1c0c), a mode (+0x1c04: 0 fade in step by step, 1 jump to the end, 2 fade out), the
// per-layer duration (+0x1c10), the current step's remaining time (+0x1c14), a step scale (+0x1c18) and the fade-out timer
// and total (+0x1c1c, +0x1c20). Only the offsets the code uses are named; their roles are read off the code.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_n4_s.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x001ce890, mugen-1 0x001e6398, mugen-2 0x001d0330, eigou-1 0x001f02e8, eigou-2 0x001e6f78; cluster 3280
// Advances every layer's progress by dt (a layer with no duration is set to alpha 0x80 at once; a layer whose progress has
// reached the duration gets alpha 0x80; the others get (progress / duration) * 128 truncated). Only the top byte of the
// layer's word changes (the zero-duration case writes 0x80 into the low byte, as the original does).
void Game_StepFadeAlphas(float dt, gptr<void> self)
{
    int32_t count = field<int32_t>(self, 0x1c0c);
    if (count <= 0)
        return;
    int32_t i = 0;
    uint32_t progressAddr = self.addr + 0x1000;
    uint32_t entryAddr = self.addr;
    do
    {
        float limit = field<float>(self, 0x1c10);
        if (limit == 0.0f)
        {
            at<float>(progressAddr) = 0.0f;
            field<uint32_t>(gptr<void>(entryAddr), 4) = (field<uint32_t>(gptr<void>(entryAddr), 4) & 0x00ffffffu) | 0x80u;
            count = field<int32_t>(self, 0x1c0c);
        }
        else
        {
            float p = at<float>(progressAddr);
            if (p < limit)
            {
                p = p + dt;
                at<float>(progressAddr) = p;
                limit = field<float>(self, 0x1c10);
                int32_t alpha = 0x80;
                if (!(limit <= p))
                    alpha = ::ga2::cvtWS(::ga2::fdivS(p, limit) * 128.0f);
                field<uint32_t>(gptr<void>(entryAddr), 4) =
                    (field<uint32_t>(gptr<void>(entryAddr), 4) & 0x00ffffffu) | (static_cast<uint32_t>(alpha) << 24);
                count = field<int32_t>(self, 0x1c0c);
            }
            // else: this layer is done; `count` keeps the value read last (the original does not reload it here)
        }
        ++i;
        progressAddr += 4;
        entryAddr += 8;
    } while (i < count);
}

// orig zettai 0x001ce950, mugen-1 0x001e6458, mugen-2 0x001d03f0, eigou-1 0x001f03a8, eigou-2 0x001e7038; cluster 3281
// The fade-out: counts the timer (+0x1c1c) down by dt; at or below zero the layer count and the step count are cleared;
// otherwise every layer's alpha becomes ((progress / duration, or 1 when the layer is complete or has no duration) * 128)
// * (timer / total), truncated.
void Game_StepFadeOut(float dt, gptr<void> self)
{
    const float t = field<float>(self, 0x1c1c) - dt;
    field<float>(self, 0x1c1c) = t;
    if (t <= 0.0f)
    {
        field<int32_t>(self, 0x1c0c) = 0;
        field<int32_t>(self, 0x1c08) = 0;
        return;
    }
    for (int32_t i = 0; i < field<int32_t>(self, 0x1c0c); ++i)
    {
        const float limit = field<float>(self, 0x1c10);
        float stage;
        if (limit == 0.0f)
        {
            stage = ::ga2::floatFromBits(0x43000000u);
        }
        else
        {
            const float p = at<float>(self.addr + 0x1000 + 4u * static_cast<uint32_t>(i));
            if (limit <= p)
                stage = ::ga2::floatFromBits(0x43000000u);
            else
                stage = ::ga2::fdivS(p, limit) * ::ga2::floatFromBits(0x43000000u);
        }
        const float scale = ::ga2::fdivS(field<float>(self, 0x1c1c), field<float>(self, 0x1c20));
        const int32_t alpha = ::ga2::cvtWS(stage * scale);
        const uint32_t entry = self.addr + 8u * static_cast<uint32_t>(i);
        field<uint32_t>(gptr<void>(entry), 4) = (field<uint32_t>(gptr<void>(entry), 4) & 0x00ffffffu) | (static_cast<uint32_t>(alpha) << 24);
    }
}

// orig zettai 0x001ce408, mugen-1 0x001e5f10, mugen-2 0x001cfea8, eigou-1 0x001efe50, eigou-2 0x001e6af0; cluster 3265
// Per-frame update of the staged fade. Mode 0: spends dt on the current step (the step's remaining time at +0x1c14); when a
// step runs out the next one starts with remaining = float(scale) / (double(step table entry) * constant) computed in
// the double library and narrowed to float; any time left carries over; then Game_StepFadeAlphas. Mode 1: all steps done at
// once, then Game_StepFadeAlphas. Mode 2: Game_StepFadeOut. Nothing when the layer count is zero.
void Game_StepStagedFade(float dt, gptr<void> self)
{
    const int32_t count = field<int32_t>(self, 0x1c08);
    if (count == 0)
        return;
    const int32_t mode = field<int32_t>(self, 0x1c04);
    if (mode == 0)
    {
        if (field<int32_t>(self, 0x1c0c) < count && 0.0f < dt)
        {
            float left = dt;
            for (;;)
            {
                const float remaining = field<float>(self, 0x1c14);
                if (remaining <= left)
                {
                    field<float>(self, 0x1c14) = 0.0f;
                    left = left - remaining;
                }
                else
                {
                    field<float>(self, 0x1c14) = remaining - left;
                    left = 0.0f;
                }
                if (field<float>(self, 0x1c14) == 0.0f)
                {
                    const int32_t step = field<int32_t>(self, 0x1c0c) + 1;
                    field<int32_t>(self, 0x1c0c) = step;
                    if (!(step < count))
                        break;
                    const uint64_t scale = Libgcc_extendsfdf2(field<float>(self, 0x1c18));
                    const uint64_t len = Libgcc_floatsidf(field<uint16_t>(self, 0x1800 + 2u * static_cast<uint32_t>(step)));
                    const uint64_t prod = Libgcc_muldf3(len, at<uint64_t>(kData_DoubleConst_2e4648));
                    const uint64_t quot = Libgcc_divdf3(scale, prod);
                    field<float>(self, 0x1c14) = Libgcc_truncdfsf2(quot);
                }
                if (!(0.0f < left))
                    break;
            }
        }
        Game_StepFadeAlphas(dt, self);
    }
    else if (mode == 1)
    {
        field<int32_t>(self, 0x1c0c) = count;
        Game_StepFadeAlphas(dt, self);
    }
    else if (mode == 2)
    {
        Game_StepFadeOut(dt, self);
    }
}
GA2_END_DISC_NS
