// t200: the portrait that cross-fades from the previous picture (+0x14) to the current one (+0x10).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    // The listing's c.lt.s / branch ladder: 2 * value held in [0, 1]; anything not below 1 (NaN too) gives 1.
    inline float doubledClamp200(float value)
    {
        const float twice = value + value;
        if (!(twice < 1.0f))
            return 1.0f;
        return twice < 0.0f ? 0.0f : twice;
    }
}

// orig mugen-1 0x1ee3f8, eigou-1 0x1f84c8, eigou-2 0x1eefd8; cluster C03408
// Draws at (+0x1C + +0x24, +0x20 + +0x28). With no previous picture, the current one (if any) at alpha +0x34. With one,
// the previous picture and then the current one at alphas derived from the fade values: on mugen-1 and eigou-2 from the
// position +0x38 (base alpha +0x34); on eigou-1 from +0x3C (previous picture's base alpha +0x38), with a square-root /
// linear pair while both +0x34 and +0x38 are below 1.
void Game_DrawCrossfadePortrait_C03408(gptr<void> self, gptr<void> window)
{
    const uint32_t base = self.addr;
    float x, y, outgoingGain, incomingGain;
    uint32_t tail = 0u;
    float tailAlpha = 0.0f;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        ::ga2::store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[22]);
        ::ga2::store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[21]);
        ::ga2::store<float>(frame.addr() + 0x18u, ::ga2::g_env.ctx->f[20]);
        x = ::ga2::load<float>(base + 0x1cu) + ::ga2::load<float>(base + 0x24u);
        y = ::ga2::load<float>(base + 0x20u) + ::ga2::load<float>(base + 0x28u);
        const uint32_t previous = ::ga2::load<uint32_t>(base + 0x14u);
        if (previous == 0u)
        {
            const uint32_t current = ::ga2::load<uint32_t>(base + 0x10u);
            if (current != 0u)
                Game_DrawPortrait_C03308(gptr<void>(current), 0xffffffu, window, x, y,
                                         ::ga2::load<float>(base + 0x34u));
            return;
        }
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOutgoingBase = 0x38u;
        if (::ga2::load<float>(base + 0x34u) < 1.0f && ::ga2::load<float>(base + 0x38u) < 1.0f)
        {
            const float position = ::ga2::load<float>(base + 0x3cu);
            incomingGain = std::sqrt(std::fabs(position)); // sqrt.s f20, f0 ("c1 0x504"), FPU_SQRT_S
            outgoingGain = 1.0f - position;
        }
        else
        {
            const float position = ::ga2::load<float>(base + 0x3cu);
            incomingGain = doubledClamp200(position);
            outgoingGain = doubledClamp200(1.0f - position);
        }
#else
        constexpr uint32_t kOutgoingBase = 0x34u;
        const float position = ::ga2::load<float>(base + 0x38u);
        incomingGain = doubledClamp200(position);
        outgoingGain = doubledClamp200(1.0f - position);
#endif
        Game_DrawPortrait_C03308(gptr<void>(previous), 0xffffffu, window, x, y,
                                 ::ga2::load<float>(base + kOutgoingBase) * outgoingGain);
        tail = ::ga2::load<uint32_t>(base + 0x10u);
        if (tail != 0u)
            tailAlpha = ::ga2::load<float>(base + 0x34u) * incomingGain;
    }
    if (tail != 0u) // j: a tail call, the frame is gone
        Game_DrawPortrait_C03308(gptr<void>(tail), 0xffffffu, window, x, y, tailAlpha);
}
#endif

GA2_END_DISC_NS
