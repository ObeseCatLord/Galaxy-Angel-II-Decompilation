// t200: places the marker sprite of an object near a point, fading it in with the distance (two identical copies).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
    // The Cg manager of the game object (loaded again before every use).
    inline gptr<void> cgManager200()
    {
        return gptr<void>(Game_GetWord458(gptr<void>(::ga2::load<uint32_t>(kData_Ptr_Game_t200))));
    }

    void placeMarker200(gptr<void> self, float x, float y, float centreX, float centreY, float bias)
    {
        ::ga2::GuestFrame frame(0x60u);
        R5900Context *const ctx = ::ga2::g_env.ctx;
        ::ga2::store<float>(frame.addr() + 0x50u, ctx->f[25]);
        ::ga2::store<float>(frame.addr() + 0x48u, ctx->f[24]);
        ::ga2::store<float>(frame.addr() + 0x30u, ctx->f[21]);
        ::ga2::store<float>(frame.addr() + 0x28u, ctx->f[20]);
        w114::save(frame, 0x18, w114::kS1);
        w114::save(frame, 0x10, w114::kS0);
        w114::save(frame, 0x20, w114::kRa);
        ::ga2::store<float>(frame.addr() + 0x40u, ctx->f[23]);
        ::ga2::store<float>(frame.addr() + 0x38u, ctx->f[22]);

        const float dx = x - centreX;
        const float dy = y - centreY;
        const float square = dx * dx + dy * dy;
        const float distance = std::sqrt(std::fabs(square)) + bias; // sqrt.s ("c1 0x4"), FPU_SQRT_S
        const uint32_t slot = self.addr + 0x60u;
        const auto object = [slot] { return gptr<void>(::ga2::load<uint32_t>(slot)); };

        if (::ga2::load<uint32_t>(slot + 4u) == 0u || !(24.0f <= distance))
        {
            const gptr<void> manager = cgManager200();
            Cg_SetVisible(manager, object(), 0);
            return;
        }
        {
            const gptr<void> manager = cgManager200();
            Cg_SetVisible(manager, object(), 1);
        }
        constexpr float kPi = std::bit_cast<float>(0x40490fdau);
        constexpr float kTwoPi = std::bit_cast<float>(0x40c90fdau);
        const float turns = -Libc_Atan2fWrapper_C05484(dx, dy) / kTwoPi;
        float angle = Libc_modff(turns, gptr<float>(frame.addr())) * kTwoPi;
        if (kPi < angle)
            angle -= kTwoPi;
        else if (angle <= -kPi)
            angle += kTwoPi;
        angle = Axl_WrapAngle(angle);

        float fade = 1.0f;
        if (distance <= 48.0f)
            fade = (distance - 24.0f) / 24.0f;
        {
            const gptr<void> manager = cgManager200();
            const uint32_t data =
                Cg_GetData(manager, object(), gptr<uint32_t>(frame.addr() + 4u)).addr;
            const float back = fade * 32.0f;
            const float grow = fade * 8.0f;
            ::ga2::store<float>(data + 0x4cu, distance);
            const float at = distance - back;
            const float width = grow + 8.0f;
            ::ga2::store<float>(data + 0x40u, at);
            ::ga2::store<float>(data + 0x3cu, width);
            ::ga2::store<float>(data + 0x1cu, at);
            ::ga2::store<float>(data + 0x28u, at);
            ::ga2::store<float>(data + 0x34u, at);
            ::ga2::store<float>(data + 0x30u, -width);
        }
        {
            const gptr<void> manager = cgManager200();
            const auto word = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
            Common_FlipAndDrawPoints_C00584(word(manager.addr), word(object().addr),
                                            static_cast<int64_t>(::ga2::load<int32_t>(frame.addr() + 4u)));
        }
        {
            const gptr<void> manager = cgManager200();
            (void)Cg_SetFloats54(0.0f, 0.0f, angle, manager, object());
        }
        {
            const gptr<void> manager = cgManager200();
            (void)Cg_SetPosition(centreX, centreY, manager, object());
        }
    }
}

// orig zettai 0x1a3868, mugen-2 0x1a5308; cluster C07014
// Points the marker (+0x60, kept while +0x64 is set) from (centreX, centreY) towards (x, y): hidden when the distance
// plus `bias` is under 24, otherwise laid out at that radius, faded in between 24 and 48, turned and moved to the centre.
void Game_PlaceMarker_C07014(gptr<void> self, float x, float y, float centreX, float centreY, float bias)
{
    placeMarker200(self, x, y, centreX, centreY, bias);
}

// orig zettai 0x1a4238, mugen-2 0x1a5cd8; cluster C07016
// A second copy of C07014 in the original, instruction for instruction.
void Game_PlaceMarker_C07016(gptr<void> self, float x, float y, float centreX, float centreY, float bias)
{
    placeMarker200(self, x, y, centreX, centreY, bias);
}
#endif

GA2_END_DISC_NS
