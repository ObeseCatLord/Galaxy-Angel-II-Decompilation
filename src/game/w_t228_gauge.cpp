// orig zettai 0x00206cc8, mugen-1 0x00220470, mugen-2 0x00208778, eigou-1 0x0022d150, eigou-2 0x002214e0; cluster C04206
// The draw of a ripple gauge object: the two centred textures faded by the object's counter, then the ripple disc
// around the centre of the screen copy.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kFirstTexture = 0x88u, kNum = 0x9cu, kDen = 0xa0u, kMode = 0xa4u, kRatio = 0xd4u, kShare = 0xd0u,
                       kRadiusNum = 0xccu, kRadiusDen = 0xc8u, kScale = 0xbcu, kFreq = 0xc0u, kPower = 0xc4u,
                       kCentreX = 0x8cu, kCentreY = 0x90u;
#else
    constexpr uint32_t kFirstTexture = 0x90u, kNum = 0xacu, kDen = 0xb0u, kMode = 0xb4u, kRatio = 0xe4u, kShare = 0xe0u,
                       kRadiusNum = 0xdcu, kRadiusDen = 0xd8u, kScale = 0xccu, kFreq = 0xd0u, kPower = 0xd4u,
                       kCentreX = 0x94u, kCentreY = 0x98u;
#endif
    constexpr uint32_t kSecondTexture = 0x74u;

    // the program's clamp of an alpha to 0..1 (an unordered value gives 1)
    float clamp228(float value)
    {
        if (value < 1.0f)
            return value < 0.0f ? 0.0f : value;
        return 1.0f;
    }

    // how much of the way of the second-stage counter is done (0 unless the mode is 1)
    float ratio228(uint32_t object)
    {
        return load<uint32_t>(object + kMode) == 1u ? load<float>(object + kRatio) : 0.0f;
    }

    void drawCentred228(gptr<void> self, uint32_t record, float alpha)
    {
        Game_DrawCenteredTexture_C04207(self.addr, gptr<void>(record), alpha);
    }
}

void Game_DrawRippleGauge_C04206(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr(), object = self.addr;
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    store<uint32_t>(sp + 0x60u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[23]));
    store<uint32_t>(sp + 0x58u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[22]));
    store<uint32_t>(sp + 0x50u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(sp + 0x48u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if ((load<uint32_t>(object + 0x48u) & 2u) == 0u)
        return;
    (void)Gs_SetAlphaPreset(0u, 0u);

    float done = 0.0f, reach = 0.0f; // f20, f21
    bool drawn = false;
    if (load<uint32_t>(object + kFirstTexture) != 0u)
    {
        drawn = true;
        if (load<uint32_t>(object + kSecondTexture) != 0u)
        {
            const float left = 1.0f - ::ga2::fdivS(load<float>(object + kNum), load<float>(object + kDen));
            float first = left + left;
#if GA2_DISC_IS(EIGOU_1)
            if (load<uint32_t>(object + kMode) == 2u)
                first = 1.0f;
#endif
            drawCentred228(self, object + kFirstTexture, clamp228(first));
            const float share = ::ga2::fdivS(load<float>(object + kNum), load<float>(object + kDen));
            float second = share + share;
#if GA2_DISC_IS(EIGOU_1)
            if (load<uint32_t>(object + kMode) == 2u)
                second = 1.0f;
#endif
            drawCentred228(self, object + kSecondTexture, clamp228(second));
        }
        else
        {
            const float rest = 1.0f - ratio228(object);
            const float quotient =
                ::ga2::fdivS(load<float>(object + kNum), load<float>(object + kDen) * rest);
            const float value = 1.0f - (quotient + quotient);
            drawCentred228(self, object + kFirstTexture, clamp228(value));
        }
    }
    else if (load<uint32_t>(object + kSecondTexture) != 0u)
    {
        drawn = true;
        const float ratio = ratio228(object);
        const float rest = 1.0f - ratio;
        const float quotient = ::ga2::fdivS(load<float>(object + kNum), load<float>(object + kDen) * rest);
        const float value = (quotient + quotient) - ratio;
        drawCentred228(self, object + kSecondTexture, clamp228(value));
    }
    if (drawn)
    {
        done = load<float>(object + kNum);
        const float half = load<float>(object + kDen) * 0.5f;
        reach = half * load<float>(object + kShare);
    }

    if (load<uint32_t>(object + kMode) == 1u && !(reach == 0.0f) &&
        done < reach + ::ga2::fdivS(load<float>(object + kRadiusNum), load<float>(object + kRadiusDen)))
    {
        float centreX = 0.0f, centreY = 0.0f;
        bool centred = true;
        if (load<uint32_t>(object + kSecondTexture) != 0u)
        {
            centreX = load<float>(object + 0x78u);
            centreY = load<float>(object + 0x7cu);
        }
        else if (load<uint32_t>(object + kFirstTexture) != 0u)
        {
            centreX = load<float>(object + kCentreX);
            centreY = load<float>(object + kCentreY);
        }
        else
            centred = false;

        if (centred)
        {
            const uint32_t state = Axl_GetStateMember().addr;
            const uint32_t screen = Axl_AllocTextureEntry(gptr<const char>(0u), 1).addr;
            const uint64_t width = static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(state + 8u)));
            const uint32_t p5 = load<uint32_t>(state + 0x28u) << 5;
            const uint64_t height = static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(state + 0xcu)));
            const uint32_t p6 = (load<uint32_t>(state + 8u) + 0x3fu) >> 6;
            const uint32_t copy =
                Axl_CreateTextureEntry(gptr<const char>(0u), 1u, width, height, p5, p6, 0u).addr;
            const float fw = static_cast<float>(load<uint32_t>(state + 8u));
            const float fh = static_cast<float>(load<uint32_t>(state + 0xcu));
            Common_DrawFrameRect_C00193(gptr<void>(copy),
                                        static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(screen))), 0.0f,
                                        0.0f, fw, fh, 0.5f, 0.5f, fw, fh);
            (void)Axl_ReleaseTexture_C04692(gptr<void>(screen));
            const float radius = load<float>(object + kRadiusNum);
            const float scale = load<float>(object + kScale);
            const float freq = load<float>(object + kFreq);
            const float power = load<float>(object + kPower);
            const float period = load<float>(object + kRadiusDen);
            store<float>(sp, power);
            store<float>(sp + 8u, reach);
            store<float>(sp + 0x10u, period);
            store<float>(sp + 0x18u, done);
            Common_DrawRippleDisc_C04201(copy, radius, centreX, centreY, centreX, centreY, 1.0f, scale, freq, power, reach,
                                         period, done);
            (void)Axl_ReleaseTexture_C04692(gptr<void>(copy));
        }
    }
    if (load<uint32_t>(object + 0x54u) != 0u)
        Game_DrawGlyphRows_C04195(self);
}
GA2_END_DISC_NS
