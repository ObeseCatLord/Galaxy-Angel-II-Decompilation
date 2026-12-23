// t220: the draw callback of the range marker shown over a ship's target (C02643). Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t220.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

    // Offsets of the game manager, the ship (object +0x120) and the target's gauge.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTarget220 = 0x2fcu, kPosition220 = 0x180u, kFacing220 = 0x190u, kBlink220 = 0x5f8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTarget220 = 0x360u, kPosition220 = 0x190u, kFacing220 = 0x1a0u, kBlink220 = 0xb90u;
    constexpr uint32_t kManager220 = 0x500u, kGaugeOn220 = 0x214u, kGaugePart220 = 0x208u;
#else
    constexpr uint32_t kTarget220 = 0x340u, kPosition220 = 0x190u, kFacing220 = 0x1a0u, kBlink220 = 0xa84u;
    constexpr uint32_t kManager220 = 0x460u, kGaugeOn220 = 0x208u, kGaugePart220 = 0x204u;
#endif

    uint64_t sx220(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // the word of the object's array (+0x84 + 4) selected by its index (+0x84 + 0x10), and the same for +0xa8
    uint32_t arrayEntry220(uint32_t array)
    {
        const uint32_t index = load<uint32_t>(array + 0x10u);
        return load<uint32_t>(load<uint32_t>(array + 4u) + (index << 2));
    }

    void setSpriteTime220(uint32_t object)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t manager = Game_GetWord458(gptr<void>(load<uint32_t>(kData_Ptr_Game_t220)));
#else
        const uint32_t manager = load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t220) + kManager220);
#endif
        const uint32_t entry = arrayEntry220(object + 0x84u);
        const float time = load<float>(object + 0x11cu);
        (void)Cg_SetTime(time, gptr<void>(manager), gptr<void>(entry));
    }

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    // Kind 0x15 and a target with a gauge: the right edge of the sprite (+0x1c) moves towards the left one by the missing part.
    void shrinkToGauge220(uint32_t object, int64_t kind, uint32_t sprite)
    {
        const uint32_t target = load<uint32_t>(load<uint32_t>(object + 0x120u) + kTarget220);
        if (target == 0u || kind != 0x15 || load<uint32_t>(target + kGaugeOn220) == 0u)
            return;
        const float left = load<float>(sprite + 0x14u);
        const float full = static_cast<float>(load<int32_t>(target + 0x200u));
        float right = load<float>(sprite + 0x1cu);
        const float part = static_cast<float>(load<int32_t>(target + kGaugePart220));
        float width = right - left;
        const float missing = 1.0f - ::ga2::fdivS(part, full);
        width = width * missing;
        right = right - width;
        store<float>(sprite + 0x1cu, right);
    }
#endif

    // The quad as the sprite record gives it, before it is moved to the target.
    struct Quad220
    {
        float x, y, width, height, pivotX, pivotY;
        uint32_t colour; // the record's bytes +0x10 .. +0x13 as 0xAARRGGBB
    };

    Quad220 readQuad220(uint32_t sprite)
    {
        Quad220 quad;
        const float x0 = load<float>(sprite + 0x14u);
        const float y0 = load<float>(sprite + 0x18u);
        const float width = load<float>(sprite + 0x1cu) - x0;
        const float height = load<float>(sprite + 0x20u) - y0;
        const uint32_t red = load<uint8_t>(sprite + 0x10u);
        const uint32_t alpha = load<uint8_t>(sprite + 0x13u);
        const uint32_t green = load<uint8_t>(sprite + 0x11u);
        const uint32_t blue = load<uint8_t>(sprite + 0x12u);
        const float pivotX = load<float>(sprite + 0x24u);
        const float pivotY = load<float>(sprite + 0x28u);
        const float scaleX = load<float>(sprite + 0x38u);
        const float scaleY = load<float>(sprite + 0x3cu);
        quad.colour = (red << 16) | (alpha << 24) | (blue | (green << 8));
        quad.x = x0 + pivotX;
        quad.y = y0 + pivotY;
        quad.width = width * scaleX;
        quad.height = height * scaleY;
        quad.pivotX = pivotX * scaleX;
        quad.pivotY = pivotY * scaleY;
        return quad;
    }

    // Kinds of the callback's animation entry (+0xa8): hidden and shown in turn while the game's word is set.
    void blink220(gptr<void> manager, uint32_t object)
    {
        const uint32_t array = object + 0xa8u;
        if (load<uint32_t>(load<uint32_t>(kData_Ptr_Game_t220) + kBlink220) == 0u)
        {
            (void)Unknown_C00592(sx220(manager.addr), sx220(arrayEntry220(array)), 1u);
            return;
        }
        if (Unknown_C00593(sx220(manager.addr), sx220(arrayEntry220(array))) != 0u)
            (void)Unknown_C00592(sx220(manager.addr), sx220(arrayEntry220(array)), 0u);
    }

    // Projects the target's position (frame +0x10) and adds the quad's offset from the screen centre.
    void projectTarget220(uint32_t sp, uint32_t target, Quad220 &quad)
    {
        const uint32_t from = target + kPosition220;
        const float x = load<float>(from);
        const uint32_t game = load<uint32_t>(kData_Ptr_Game_t220);
        store<float>(sp + 0x10u, x);
        store<float>(sp + 0x14u, load<float>(from + 4u));
        const float z = load<float>(from + 8u);
        store<float>(sp + 0x1cu, 1.0f);
        store<float>(sp + 0x18u, z);
        const uint32_t matrix = Game_FieldAddr4C0(gptr<void>(game)).addr;
        sceVu0ApplyMatrix(gptr<float>(sp + 0x10u), gptr<float>(matrix), gptr<float>(sp + 0x10u));

        const float depth = load<float>(sp + 0x1cu);
        float screenX = load<float>(sp + 0x10u);
        float screenY = load<float>(sp + 0x14u);
        screenX = ::ga2::fdivS(screenX, depth);
        const float offsetX = quad.x - 320.0f;
        const float offsetY = quad.y - 240.0f;
        screenY = ::ga2::fdivS(screenY, depth);
        screenX = screenX - 2048.0f;
        screenX = screenX + 320.0f;
        screenY = screenY - 2048.0f;
        quad.x = screenX + offsetX;
        screenY = screenY + 240.0f;
        quad.y = screenY + offsetY;
    }

    // The dot product of the ship's facing with the unit vector from the camera to the target (frame +0x20).
    float facingDot220(uint32_t sp, uint32_t object)
    {
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t220);
        const uint32_t ship = load<uint32_t>(object + 0x120u);
        const uint32_t table = load<uint32_t>(system + 0xcu);
        const uint32_t target = load<uint32_t>(ship + kTarget220);
        const uint32_t camera = load<uint32_t>(table + 4u);
        const uint32_t ray = sp + 0x20u;

        vu::Vec vf4 = vu::lqc2(target + kPosition220);
        vu::Vec vf5 = vu::lqc2(camera);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
        vu::sqc2(ray, vf4);
        vf4 = vu::lqc2(ray);
        vf5 = t35vu::squaredLength(vf5, vf4);
        vu::Vec vf6 = vu::reg(6);
        t35vu::normalise(vf4, vf5, vf6);
        vu::sqc2(ray, vf6);

        const uint32_t facing = load<uint32_t>(object + 0x120u) + kFacing220;
        vf4 = vu::lqc2(ray);
        vf5 = vu::lqc2(facing);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        ::ga2::setGpr128(25, vu::qmfc2(vf4));
        return vu::lane<vu::x>(vf4);
    }

    // On screen with a margin of 60 (-60 .. 700 by -60 .. 500) and in front of the ship.
    bool onScreen220(const Quad220 &quad, float dot)
    {
        return -60.0f <= quad.x && quad.x <= 700.0f && -60.0f <= quad.y && quad.y <= 500.0f && 0.0f <= dot;
    }

    void drawQuad220(uint32_t sp, uint32_t sprite, const Quad220 &quad)
    {
        const uint32_t texture = load<uint32_t>(sprite + 0xcu);
        const float angleX = load<float>(sprite + 0x2cu);
        const float angleY = load<float>(sprite + 0x30u);
        const float angleZ = load<float>(sprite + 0x34u);
        store<float>(sp, angleZ); // the ninth float argument
        (void)Common_DrawRotatedQuad_C02640(sx220(texture), quad.colour, 0u, quad.x, quad.y, quad.width, quad.height,
                                            quad.pivotX, quad.pivotY, angleX, angleY, angleZ);
    }

    // The distance between the ship (+0x120) and its target, as text at the quad's corner.
    void drawRange220(uint32_t sp, uint32_t object, const Quad220 &quad)
    {
        const uint32_t ship = load<uint32_t>(object + 0x120u);
        const uint32_t target = load<uint32_t>(ship + kTarget220);
        const vu::Vec vf4 = vu::lqc2(ship + kPosition220);
        vu::Vec vf5 = vu::lqc2(target + kPosition220);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
        const int32_t range = ::ga2::cvtWS(vu::q());

        const uint32_t text = sp + 0x30u;
        (void)Libc_snprintf(gptr<void>(text), 0x10u, gptr<const char>(kData_Str_RangeFormat_t220),
                            sx220(static_cast<uint32_t>(range)), 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                            0.0f, 0.0f);
        const float x = quad.x - quad.pivotX;
        const float y = (quad.y - 5.0f) - quad.pivotY;
        (void)Common_DrawSjisTextNoOutline_C00288(0u, 0x10, 0xc8f0f000u, gptr<const uint8_t>(text),
                                                  static_cast<float>(::ga2::cvtWS(x)),
                                                  static_cast<float>(::ga2::cvtWS(y)));
    }

    void saveCaller220(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x40u, w114::kS0);
        w114::save(frame, 0x48u, w114::kS1);
        w114::save(frame, 0x50u, w114::kS2);
        w114::save(frame, 0x58u, w114::kS3);
        w114::save(frame, 0x60u, w114::kS4);
        w114::save(frame, 0x68u, w114::kS5);
        w114::save(frame, 0x70u, 22u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        w114::save(frame, 0x78u, 23u);
        constexpr uint32_t kRaAt = 0x80u, kFloatsAt = 0x88u;
#else
        constexpr uint32_t kRaAt = 0x78u, kFloatsAt = 0x80u;
#endif
        w114::save(frame, kRaAt, w114::kRa);
        for (uint32_t i = 0; i < 7u; ++i) // swc1 f20 .. f26
            store<float>(frame.addr() + kFloatsAt + 8u * i, ::ga2::g_env.ctx->f[20u + i]);
    }
}

// orig zettai 0x001a5bb8, mugen-1 0x001b3538, mugen-2 0x001a7658, eigou-1 0x001b8ff0, eigou-2 0x001b40d0; cluster C02643
// descriptive name: the draw callback (manager, unused, kind, sprite, object) of the marker over the target of the ship
// at object +0x120. Sets the sprite's animation time (and blinks the entry at +0xa8), then, with a target other than the
// ship itself, projects it: every kind but 0x13 draws the rotated quad there, kind 0x13 writes the distance to the
// target. mugen-1 and eigou also shorten the sprite to the target's gauge for kind 0x15. Frame 0xc0: the ninth float argument +0,
// the projected position +0x10, the direction +0x20, the text +0x30.
void Game_DrawTargetRangeMarker_C02643(gptr<void> manager, uint32_t unused_a1, int64_t kind, gptr<void> sprite,
                                       gptr<void> object)
{
    (void)unused_a1;
    ::ga2::GuestFrame frame(0xc0u);
    saveCaller220(frame);
    const uint32_t sp = frame.addr();

    setSpriteTime220(object.addr);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    shrinkToGauge220(object.addr, kind, sprite.addr);
#endif
    Quad220 quad = readQuad220(sprite.addr);
    blink220(manager, object.addr);

    const uint32_t ship = load<uint32_t>(object.addr + 0x120u);
    const uint32_t target = load<uint32_t>(ship + kTarget220);
    if (target == 0u || target == ship)
        return;
    projectTarget220(sp, target, quad);
    const float dot = facingDot220(sp, object.addr);

    if (kind != 0x13 && onScreen220(quad, dot))
        drawQuad220(sp, sprite.addr, quad);
    if (Cg_TestVisible(manager, gptr<void>(arrayEntry220(object.addr + 0xa8u))) == 0u)
        return;
    if (kind == 0x13 && onScreen220(quad, dot))
        drawRange220(sp, object.addr, quad);
}
GA2_END_DISC_NS
