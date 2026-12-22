// t204: a gradient screen texture, the draw callback of a sprite record and a ripple effect over a model. No symbols: the
// names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
    uint64_t sx204d(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void saveF204(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

    // The callee's own jal / j leaves ctx->pc at its return address; keep the caller's.
    template <class Fn>
    void tail204(Fn &&fn)
    {
        const uint32_t pc = ::ga2::g_env.ctx->pc;
        fn();
        ::ga2::g_env.ctx->pc = pc;
    }

    // float to unsigned word: below 2^31 the signed conversion, else the conversion of the excess with bit 31 set
    uint32_t toUnsigned204(float value)
    {
        if (2147483648.0f <= value)
            return static_cast<uint32_t>(::ga2::cvtWS(value - 2147483648.0f)) | 0x80000000u;
        return static_cast<uint32_t>(::ga2::cvtWS(value));
    }

    struct Colour204
    {
        uint32_t r, g, b, a;
    };
    Colour204 colour204(uint32_t table, uint32_t index)
    {
        const uint32_t at = table + (index << 2u);
        return {load<uint8_t>(at), load<uint8_t>(at + 1u), load<uint8_t>(at + 2u), load<uint8_t>(at + 3u)};
    }

    // the fields the gradient reads (eigou-1's object is 0x18 bytes longer before them)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFields204 = 0x18u;
#else
    constexpr uint32_t kFields204 = 0u;
#endif
}

// orig zettai 0x0013f5f0, mugen-1 0x00141830, mugen-2 0x001401a0, eigou-1 0x00141440, eigou-2 0x00142660; cluster C01101
// descriptive name: draws the screen texture(s) of a fade object. The colour table is at +8 (four bytes per index). With
// +0x38 (elapsed) not negative the factor is elapsed / +0x3C clamped to 0..1: the texture +0x30 fades in (+0x28 negative:
// it fades out from colour +0x34), one texture cross-fades between the colours +0x34 and +0x2C, or a new one fades in over
// the old one. eigou-1: the fields are 0x18 bytes further. Frame 0x20.
void Common_DrawFadeTextures_C01101(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    saveF204(frame, 0x18u, 20u);
    const uint32_t object = self.addr;
    const uint32_t table = object + 8u;
    const uint32_t kTexture = object + kFields204 + 0x28u, kColour = object + kFields204 + 0x2cu,
                   kNext = object + kFields204 + 0x30u, kFrom = object + kFields204 + 0x34u,
                   kElapsed = object + kFields204 + 0x38u, kSpan = object + kFields204 + 0x3cu;
    const auto draw = [&](uint32_t texture, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
        Common_DrawScreenTexture_C01100(self, texture, r, g, b, a);
    };

    const float elapsed = load<float>(kElapsed);
    if (elapsed < 0.0f)
    {
        const uint32_t texture = load<uint32_t>(kTexture);
        if (static_cast<int32_t>(texture) < 0)
            return;
        const Colour204 c = colour204(table, load<uint32_t>(kColour));
        draw(texture, c.r, c.g, c.b, c.a);
        return;
    }

    const float ratio = ::ga2::fdivS(elapsed, load<float>(kSpan));
    float t = 1.0f;
    if (ratio < 1.0f)
        t = ratio < 0.0f ? 0.0f : ratio;

    const uint32_t next = load<uint32_t>(kNext);
    if (static_cast<int32_t>(next) < 0)
    {
        const Colour204 c = colour204(table, load<uint32_t>(kColour));
        const uint32_t texture = load<uint32_t>(kTexture);
        const uint32_t alpha = toUnsigned204(static_cast<float>(static_cast<int32_t>(c.a)) * t);
        draw(texture, c.r, c.g, c.b, alpha & 0xffu);
        return;
    }
    const uint32_t texture = load<uint32_t>(kTexture);
    if (static_cast<int32_t>(texture) < 0)
    {
        const Colour204 c = colour204(table, load<uint32_t>(kFrom));
        const uint32_t alpha = toUnsigned204(static_cast<float>(static_cast<int32_t>(c.a)) * (1.0f - t));
        draw(next, c.r, c.g, c.b, alpha & 0xffu);
        return;
    }
    if (next == texture)
    {
        const uint32_t from = load<uint32_t>(kFrom), to = load<uint32_t>(kColour);
        const Colour204 a = colour204(table, from), b = colour204(table, to);
        const auto mix = [&](uint32_t x, uint32_t y) {
            const float base = static_cast<float>(static_cast<int32_t>(x));
            const float step = static_cast<float>(static_cast<int32_t>(y - x)) * t;
            return toUnsigned204(base + step) & 0xffu;
        };
        draw(texture, mix(a.r, b.r), mix(a.g, b.g), mix(a.b, b.b), mix(a.a, b.a));
        return;
    }
    {
        const Colour204 c = colour204(table, load<uint32_t>(kFrom));
        draw(next, c.r, c.g, c.b, c.a);
    }
    const uint32_t over = load<uint32_t>(kTexture);
    const Colour204 c = colour204(table, load<uint32_t>(kColour));
    const uint32_t alpha = toUnsigned204(static_cast<float>(static_cast<int32_t>(c.a)) * t);
    draw(over, c.r, c.g, c.b, alpha & 0xffu);
}

// orig zettai 0x0011ce18, mugen-1 0x0011d030, mugen-2 0x0011ce98, eigou-1 0x0011d030, eigou-2 0x0011d030; cluster C00529
// descriptive name: the draw callback of a sprite record. The word +8 is the kind: 0 an animated texture (+0x28, with a
// second one chosen by the flags +0x10), 1 and 3 an untextured quad, 2 a model record at +0x28. A callback at +0x78 is
// called instead (kinds 0, 2 and 3) and receives `arg`. The quad is straight, rotated (+0x5C) or spun (+0x54, +0x58).
// Frame 0x60.
void Common_DrawSpriteRecord_C00529(gptr<void> self, uint64_t arg)
{
    const uint32_t object = self.addr;
    // the two tail calls leave after the frame is gone
    enum class Tail
    {
        None,
        Callback,
        Model
    };
    Tail tail = Tail::None;
    {
        ::ga2::GuestFrame frame(0x60u);
        w114::save(frame, 0x10u, w114::kS0);
        w114::save(frame, 0x18u, w114::kS1);
        w114::save(frame, 0x20u, w114::kS2);
        w114::save(frame, 0x28u, w114::kRa);
        for (unsigned n = 20u; n <= 25u; ++n)
            saveF204(frame, 0x30u + 8u * (n - 20u), n);
        tail = [&]() -> Tail {
            const int32_t kind = load<int32_t>(object + 8u);
            if (kind < 0 || kind > 3)
                return Tail::None;
            if (kind == 2)
            {
                if ((load<uint32_t>(object + 0x10u) & 0x10000u) != 0u)
                    return Tail::None;
                if (load<uint32_t>(object + 0x78u) != 0u)
                    return Tail::Callback;
                const uint32_t record = load<uint32_t>(object + 0x28u);
                store<uint8_t>(record + 0x19u, load<uint8_t>(record + 0x18u));
                const uint32_t mode = load<uint32_t>(object + 0x10u) & 0xf0u;
                if (mode != 0x30u)
                    (void)Gs_SetAlphaPreset(0u, mode == 0x20u ? 2u : mode == 0x10u ? 1u : 0u);
                return Tail::Model;
            }
            if ((kind == 0 || kind == 3) && load<uint32_t>(object + 0x78u) != 0u)
                return Tail::Callback;

            uint32_t texture = 0u, second = 0u;
            if (kind == 0)
            {
                texture = load<uint32_t>(object + 0x28u);
                if (texture == 0u)
                    return Tail::None;
                const uint32_t flags = load<uint32_t>(object + 0x10u);
                if ((flags & 0x01000000u) != 0u)
                    second = load<uint32_t>(object + 0x2cu);
                else if ((flags & 0x02000000u) != 0u)
                    second = load<uint32_t>(object + 0x30u);
            }

            const uint32_t flags = load<uint32_t>(object + 0x10u);
            const float scaleX = load<float>(object + 0x60u), scaleY = load<float>(object + 0x64u);
            const float width = load<float>(object + 0x4cu) * scaleX;
            const float height = load<float>(object + 0x50u) * scaleY;
            const uint32_t part = load<uint32_t>(object + 0x14u);
            float x, y, originX, originY;
            if (part != 0u)
            {
                x = load<float>(part + 0x3cu) + load<float>(part + 0x44u);
                y = load<float>(part + 0x40u) + load<float>(part + 0x48u);
                originX = (x - load<float>(object + 0x3cu)) * scaleX;
                originY = (y - load<float>(object + 0x40u)) * scaleY;
            }
            else
            {
                const float dx = load<float>(object + 0x44u), dy = load<float>(object + 0x48u);
                originX = dx * scaleX;
                originY = dy * scaleY;
                x = load<float>(object + 0x3cu) + dx;
                y = load<float>(object + 0x40u) + dy;
            }
            const uint32_t mode = flags & 0xf0u;
            if (mode != 0x30u)
                (void)Gs_SetAlphaPreset(0u, mode == 0x20u ? 2u : mode == 0x10u ? 1u : 0u);

            const float angleX = load<float>(object + 0x54u), angleY = load<float>(object + 0x58u);
            const auto colour = [&] { return load<uint32_t>(object + 0x38u); };
            const uint64_t first = sx204d(texture), other = sx204d(second);
            if (angleX == 0.0f && angleY == 0.0f)
            {
                const float angle = load<float>(object + 0x5cu);
                if (angle == 0.0f)
                {
                    const float left = x - originX, top = y - originY;
                    (void)Common_DrawQuad_C00519(first, colour(), 0u, left, top, width, height);
                    if (second != 0u)
                        (void)Common_DrawQuad_C00519(other, colour(), 0u, left, top, width, height);
                    return Tail::None;
                }
                (void)Common_DrawRotatedQuad_C00520(first, colour(), 0u, x, y, width, height, originX, originY, angle);
                if (second != 0u)
                {
                    const float again = load<float>(object + 0x5cu);
                    (void)Common_DrawRotatedQuad_C00520(other, colour(), 0u, x, y, width, height, originX, originY, again);
                }
                return Tail::None;
            }
            const float angleZ = load<float>(object + 0x5cu);
            (void)Common_DrawSpunQuad_C00521(first, colour(), 0u, x, y, width, height, originX, originY, angleX, angleY, angleZ);
            if (second != 0u)
            {
                const uint32_t tint = colour();
                const float ax = load<float>(object + 0x54u), ay = load<float>(object + 0x58u), az = load<float>(object + 0x5cu);
                (void)Common_DrawSpunQuad_C00521(other, tint, 0u, x, y, width, height, originX, originY, ax, ay, az);
            }
            return Tail::None;
        }();
    }
    if (tail == Tail::Callback)
        tail204([&] { (void)Common_CallRecordCallback_C00528(self, arg); });
    else if (tail == Tail::Model)
        tail204([&] { Common_DrawModelObject_C00524(gptr<void>(object + 0x28u)); });
}

// orig zettai 0x0014a3a0, mugen-1 0x0014d6c8, mugen-2 0x0014ac08, eigou-1 0x0014eb68, eigou-2 0x0014e2e0; cluster C01275
// descriptive name: draws the model of `self` (+0, moved to +0x10 and turned by +0x40) twice into a cleared 320x320
// target, opaque and then blended, and draws each result on screen with the ripple (+0x34 alpha, +0x3C phase, +0x38
// amplitude). Frame 0x150 (zettai, mugen-2) or 0x140.
void Common_DrawRippleModel_C01275(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x150u);
    w114::save(frame, 0x110u, w114::kS2);
    w114::save(frame, 0x100u, w114::kS0);
    w114::save(frame, 0x108u, w114::kS1);
    w114::save(frame, 0x118u, w114::kS3);
    w114::save(frame, 0x120u, w114::kS4);
    w114::save(frame, 0x128u, w114::kS5);
    w114::save(frame, 0x130u, w114::kRa);
    saveF204(frame, 0x140u, 21u);
    saveF204(frame, 0x138u, 20u);
#else
    ::ga2::GuestFrame frame(0x140u);
    w114::save(frame, 0x108u, w114::kS1);
    w114::save(frame, 0x100u, w114::kS0);
    w114::save(frame, 0x110u, w114::kS2);
    w114::save(frame, 0x118u, w114::kS3);
    w114::save(frame, 0x120u, w114::kRa);
    saveF204(frame, 0x130u, 21u);
    saveF204(frame, 0x128u, 20u);
#endif
    const uint32_t object = self.addr;
    const uint32_t model = load<uint32_t>(object);
    if (model == 0u)
        return;
    const uint32_t clump = load<uint32_t>(model + 4u);
    const uint32_t matrix = frame.addr();
    const uint32_t state = frame.addr() + 0x40u;

    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::sqc2(matrix + 0x30u, vf4);
    vu::sqc2(matrix + 0x20u, vf5);
    vu::sqc2(matrix + 0x10u, vf6);
    vu::sqc2(matrix, vf7);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);

    sceVu0TransMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(object + 0x10u));
    sceVu0RotMatrixY(gptr<float>(matrix), gptr<float>(matrix), load<float>(object + 0x40u));
    sceVu0RotMatrixX(gptr<float>(matrix), gptr<float>(matrix), ::ga2::floatFromBits(0x3f060a91u));
    (void)AxlClumpUpdateFrame(gptr<void>(clump), gptr<float>(matrix));

    const auto holder = [] { return load<uint32_t>(kData_Ptr_SceneHolder_t195); };
    Common_SelectViewObject_C00463(gptr<void>(load<uint32_t>(holder() + 0xcu)), 0);
    Common_SelectLightSet_C00457(gptr<void>(load<uint32_t>(holder() + 8u)), 0);
    (void)Gs_SetZState(5u, 1u);
    (void)Gs_SetZState(4u, 1u);
    const uint32_t registers = Axl_AddrOf_7f8e10().addr;
    for (uint32_t group = 0u; group < 0xc0u; group += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0u; i < 4u; ++i)
            words[i] = load<uint64_t>(registers + group + 8u * i);
        for (uint32_t i = 0u; i < 4u; ++i)
            store<uint64_t>(state + group + 8u * i, words[i]);
    }

    const auto opaque = [&] {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Common_DrawClumpOpaqueAtomics_C00433(sx204d(load<uint32_t>(holder() + 4u)), sx204d(clump), 1u);
#else
        Common_DrawClumpOpaqueAtomics_C00433(sx204d(clump), 1u, 0u);
#endif
    };
    const auto ripple = [&](uint32_t texture) {
        (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
        (void)Gs_SetAlphaPreset(0u, 0u);
        const float alpha = load<float>(object + 0x34u), phase = load<float>(object + 0x3cu),
                    amplitude = load<float>(object + 0x38u);
        Common_DrawRippleTexture_C01273(texture, 432.0f, 240.0f, alpha, phase, amplitude);
        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
    };
    const auto target = [] {
        const uint32_t texture = Game_CreateClearedTarget_C01272(0x140u, 0x140u).addr;
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        (void)Gs_SetAlphaPreset(0u, 0u);
        return texture;
    };

    uint32_t texture = target();
    opaque();
    Gs_LoadRegisterBlock(gptr<void>(state));
    (void)Gs_SetFrameMask(0u, 0xff000000u);
    ripple(texture);

    texture = target();
    (void)Gs_SetFrameMask(0u, 0xffffffffu);
    opaque();
    (void)Gs_SetFrameMask(0u, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Common_DrawClumpBlendedAtomics_C00434(sx204d(load<uint32_t>(holder() + 4u)), sx204d(clump));
#else
    Common_DrawClumpBlendedAtomics_C00434(sx204d(clump), 1u);
#endif
    Gs_LoadRegisterBlock(gptr<void>(state));
    (void)Gs_SetFrameMask(0u, 0u);
    ripple(texture);
    Gs_LoadRegisterBlock(gptr<void>(state));
}
GA2_END_DISC_NS
