// t216: the ring of pictures of the tension display. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/fpu.h"

#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCount = 0x15cu, kTurn = 0x160u, kFirst = 0xe0u, kSecond = 0xf8u, kKind = 0x110u,
                       kSelected = 0x174u, kTime = 0x17cu, kPictures = 0x190u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCount = 0x194u, kTurn = 0x198u, kFirst = 0x100u, kSecond = 0x118u, kKind = 0x130u,
                       kSelected = 0x1acu, kMode = 0x1b0u, kTime = 0x1b4u, kSwingB = 0x1c8u, kPictures = 0x1d4u;
#else
    constexpr uint32_t kCount = 0x184u, kTurn = 0x188u, kFirst = 0xf0u, kSecond = 0x108u, kKind = 0x120u,
                       kSelected = 0x19cu, kTime = 0x1a4u, kSwing = 0x1b8u, kPictures = 0x1c0u;
#endif

    float bits216(uint32_t bits)
    {
        float f;
        std::memcpy(&f, &bits, 4);
        return f;
    }
    uint64_t sign216(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    struct Place216
    {
        float x, y;
    };
    // The picture `texture` around the place, its half sizes `halfWidth` / `halfHeight` given by the caller's scales.
    void quadT216(const Place216 &at, float halfWidth, float halfHeight)
    {
        Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, at.x - halfWidth, at.y - halfHeight, at.x + halfWidth, at.y + halfHeight);
        (void)Axl_CopyRecordTail_C04798();
    }
    // Selects the texture, sets the colour and the source rectangle, and draws the quad: half the texture's size times
    // the scales.
    void pictureT216(const Place216 &at, uint32_t texture, uint32_t width, uint32_t height, uint32_t alpha, float scaleX,
                     float scaleY)
    {
        float halfWidth = static_cast<float>(static_cast<int32_t>(width));
        float halfHeight = static_cast<float>(static_cast<int32_t>(height));
        halfWidth = halfWidth * 0.5f;
        halfHeight = halfHeight * 0.5f;
        (void)Axl_SetRasterTextureState_C04711(sign216(texture), 0);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, alpha);
        halfWidth = halfWidth * scaleX;
        halfHeight = halfHeight * scaleY;
        Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
        quadT216(at, halfWidth, halfHeight);
    }

    // The three ripples of the selected entry: from each start time, for a quarter second, the picture grows and fades.
    void rippleT216(uint32_t object, const Place216 &at, uint32_t texture)
    {
        for (uint32_t j = 0; j < 3u; ++j)
        {
            const float time = load<float>(object + kTime);
            const float start = load<float>(kData_Table_RippleStart_t216 + 4u * j);
            if (!(start <= time))
                continue;
            if (!(time < start + 0.25f))
                continue;
            const float curve = Cg_SampleCurve((time - start) * 4.0f, 2);
            const uint64_t one = 0x3ff0000000000000ull, quarter = 0x3fd0000000000000ull;
            const uint64_t product = Libgcc_muldf3(Libgcc_subdf3(one, Libgcc_extendsfdf2(curve)), quarter);
#if GA2_DISC_IS(EIGOU_1)
            const float grow = Libgcc_truncdfsf2(Libgcc_adddf3(one, product));
#else
            const float grow = Libgcc_truncdfsf2(Libgcc_adddf3(product, one));
#endif
            const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
            const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
            const int32_t alpha = ::ga2::cvtWS((curve * 0.75f) * 128.0f);
            if (alpha <= 0)
                continue;
            pictureT216(at, texture, width, height, static_cast<uint32_t>(alpha), grow, grow);
        }
    }
}

// orig zettai 0x0014be38, mugen-1 0x0014f370, mugen-2 0x0014c6a0, eigou-1 0x00150bf8, eigou-2 0x0014ff88; cluster C01283
// Draws the entries (count at +0x15c) on a ring of radius 156 around (432, 240), turned by +0x160. Each entry has a
// picture per state and column (the column by the entry's kind): with the angle within 60 degrees of the top it is
// enlarged and cross-faded from the first picture of its pair to the second. The selected entry also ripples while its
// time +0x17c is not negative. eigou-1 has one picture per state, its height from the angle, a pulse for mode 1 and
// draws the ripple and the model under conditions of its mode. Last, the selected entry's tension is written to the
// debug text when that is on. Frame 0xa0 (0xb0): the loop's words at +0, saves from +0x10.
void Game_DrawTensionRing_C01283(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFrame = 0xa0u, kFloats = 8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrame = 0xa0u, kFloats = 7u;
#else
    constexpr uint32_t kFrame = 0xb0u, kFloats = 9u;
#endif
    ::ga2::GuestFrame frame(kFrame);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, w114::kRa);
    for (uint32_t i = 0; i < kFloats; ++i)
        store<float>(sp + 0x60u + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
    const uint32_t object = self.addr;
#if !GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp, 0u);
#endif
    int32_t count = load<int32_t>(object + kCount);
    const float turn = load<float>(object + kTurn);
    if (count > 0)
    {
#if !GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp + 0xcu, object + 8u);
#endif
        int32_t k = 0;
        do
        {
#if GA2_DISC_IS(EIGOU_1)
            // an entry that is not selected is hidden in modes 2..4, and in mode 1 while the time is negative
            if (static_cast<uint32_t>(k) != load<uint32_t>(object + kSelected))
            {
                const uint32_t mode = load<uint32_t>(object + kMode);
                const bool hidden = mode == 1u ? load<float>(object + kTime) < 0.0f : mode - 2u < 3u;
                if (hidden)
                {
                    ++k;
                    continue;
                }
            }
#endif
            const uint32_t slot = 4u * static_cast<uint32_t>(k) + object;
            const float full = bits216(0x40c90fdau);
            float angle = (full / static_cast<float>(count)) * static_cast<float>(k);
            const uint32_t first = load<uint32_t>(slot + kFirst);
            const uint32_t second = load<uint32_t>(slot + kSecond);
            const uint32_t row = first - 1u;
#if !GA2_DISC_IS(EIGOU_1)
            store<uint32_t>(sp + 4u, second);
#endif
            angle = angle + turn;
            const float cosine = Axl_Cos(angle);
            const float sine = Axl_Sin(angle);
            const Place216 at = {sine * 156.0f + 432.0f, (-cosine) * 156.0f + 240.0f};
            const uint32_t kind = load<uint32_t>(slot + kKind);
            uint32_t column = 0u;
            if (kind == 0u)
                column = 2u;
            else if (kind == 4u || kind == 5u)
                column = 1u;
#if GA2_DISC_IS(EIGOU_1)
            store<uint32_t>(sp, column);
#else
            store<uint32_t>(sp + 8u, column);
#endif
            const float half = bits216(0x40490fdau);
            if (half <= angle)
            {
                angle = angle - full;
                while (half <= angle)
                    angle = angle - full;
            }
            if (angle < -half)
            {
                angle = angle + full;
                while (angle < -half)
                    angle = angle + full;
            }
            const float away = std::fabs(angle);
            const float third = bits216(0x3f860a91u);
#if GA2_DISC_IS(EIGOU_1)
            const float oneThird = bits216(0x3eaaaaaau);
            float scale = oneThird;
            const uint32_t mode = load<uint32_t>(object + kMode);
            if (away < third)
                scale = (1.0f - ::ga2::fdivS(away, third)) * oneThird + oneThird;
            bool fullSize;
            uint32_t selected;
            if (mode == 1u)
            {
                const float time = load<float>(object + kTime);
                if (0.0f <= time)
                {
                    selected = load<uint32_t>(object + kSelected);
                    const float fifth = bits216(0x3e999999u);
                    if (static_cast<uint32_t>(k) == selected)
                        scale = scale + ::ga2::fdivS(time * bits216(0x3eaaaaacu), fifth);
                    else
                        scale = scale * (1.0f - ::ga2::fdivS(time, fifth));
                }
                else
                    selected = load<uint32_t>(object + kSelected);
                // a negative time shows the picture at full size
                fullSize = time < 0.0f;
            }
            else
            {
                selected = load<uint32_t>(object + kSelected);
                fullSize = mode - 2u < 3u;
            }
            if (fullSize)
                scale = 1.0f;
            float upright = scale;
            if (static_cast<uint32_t>(k) == selected)
                upright = scale * Libc_cosf(load<float>(object + kSwingB));

            const uint32_t pairs = second + second + second;
            store<uint32_t>(sp + 4u, second << 1);
            store<uint32_t>(sp + 8u, row << 1);
            store<uint32_t>(sp + 0xcu, object + 4u);
            const uint32_t pictures =
                object + 4u * (pairs + 6u * row + column) + kPictures;
            const uint32_t texture = load<uint32_t>(pictures);
            const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
            const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
            pictureT216(at, texture, width, height, 0x80u, scale, upright);
            if (load<uint32_t>(object + kMode) == 3u && static_cast<uint32_t>(k) == load<uint32_t>(object + kSelected) &&
                0.0f <= load<float>(object + kTime))
                rippleT216(object, at, texture);
#else
            float scale = 1.0f;
            if (away < third)
                scale = 2.0f - ::ga2::fdivS(away, third);
            float fade = 1.0f;
            if (scale < 1.5f)
            {
                const float over = scale - 1.0f;
                fade = over + over;
            }
            // the pictures of state `row` and kind column: a pair of words, six of them per state
            const uint32_t pictures = object + 8u * (3u * second + 6u * row + column) + kPictures;
            if (fade < 1.0f)
            {
                const uint32_t texture = load<uint32_t>(pictures);
                const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
                const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
                pictureT216(at, texture, width, height, 0x80u, scale, scale);
            }
            scale = scale * 0.5f;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            const float swing = load<float>(object + kSwing);
#endif
            const uint32_t texture = load<uint32_t>(pictures + 4u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            const float upright = scale * Libc_cosf(swing);
#else
            const float upright = scale;
#endif
            const uint32_t width = Axl_GetU16_54(gptr<void>(texture));
            const uint32_t height = Axl_GetU16_56(gptr<void>(texture));
            const int32_t alpha = ::ga2::cvtWS(fade * 128.0f);
            if (alpha > 0)
                pictureT216(at, texture, width, height, static_cast<uint32_t>(alpha), scale, upright);
            if (static_cast<uint32_t>(k) == load<uint32_t>(object + kSelected) && 0.0f <= load<float>(object + kTime))
                rippleT216(object, at, texture);
#endif
            ++k;
#if !GA2_DISC_IS(EIGOU_1)
            store<uint32_t>(sp, static_cast<uint32_t>(k));
#endif
        } while (k < (count = load<int32_t>(object + kCount)));
    }
#if GA2_DISC_IS(EIGOU_1)
    if (load<uint32_t>(object + kMode) == 0u)
        Common_DrawOwnRippleModel_C01299(self);
#else
    Common_DrawOwnRippleModel_C01299(self);
#endif
    if (load<uint32_t>(kData_Word_TensionShown_t216) == load<uint32_t>(kData_Word_TensionShown_t216 + 4u))
    {
        const uint32_t selected = load<uint32_t>(object + kSelected);
        const uint64_t tension = sign216(load<uint32_t>(object + 4u * selected + kKind));
        const float *f = ::ga2::g_env.ctx->f;
        Common_AppendFormattedText_C00291(gptr<void>(kData_Obj_TensionText_t216), gptr<const char>(kData_Str_Tension_t216),
                                          tension, w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u),
                                          w114::reg(11u), f[12], f[13], f[14], f[15], f[16], f[17], f[18], f[19]);
    }
}
GA2_END_DISC_NS
