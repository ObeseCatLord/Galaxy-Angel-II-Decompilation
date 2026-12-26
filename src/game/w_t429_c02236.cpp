#include "ga2gen.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t64.h"
#include "game/w_t35_vu.h"
#include "common/w_t114_frame.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1932a8, eigou-1 0x198938, eigou-2 0x193e08; cluster C02236
// Advance a moving parameter effect, probe for an intersection, and create its scaled voice effect on a hit.
void C02236(float dt, ::ga2::gptr<void> self)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;

    ::ga2::GuestFrame frame(0x100u);
    w114::save(frame, 0xc0u, 16u); w114::save(frame, 0xc8u, 17u);
    w114::save(frame, 0xd0u, 18u); w114::save(frame, 0xd8u, 19u);
    w114::save(frame, 0xe0u, 20u); w114::save(frame, 0xe8u, 31u);
    store<float>(frame.addr() + 0xf0u, ::ga2::g_env.ctx->f[20]);
    struct RestoreF20 {
        uint32_t slot;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = load<float>(slot); }
    } restoreF20{frame.addr() + 0xf0u};

    const uint32_t sp = frame.addr();
    const uint32_t s = self.addr;
    const uint32_t object = load<uint32_t>(s + 0x8cu);
    if (load<uint32_t>(object + 0x160u) == 0u)
        return;
    const uint32_t effect = load<uint32_t>(s + 0x90u);

    const float dx = load<float>(s + 0x7cu) * dt;
    const float dy = load<float>(s + 0x80u) * dt;
    const float dz = load<float>(s + 0x84u) * dt;
    const float oldX = load<float>(s + 0x70u);
    const float oldY = load<float>(s + 0x74u);
    const float oldZ = load<float>(s + 0x78u);
    const float newX = oldX + dx;
    const float newY = oldY + dy;
    const float newZ = oldZ + dz;
    store<float>(s + 0x64u, oldX);
    store<float>(s + 0x68u, oldY);
    store<float>(s + 0x6cu, oldZ);
    store<float>(sp, dx);
    store<float>(sp + 4u, dy);
    store<float>(sp + 8u, dz);
    store<float>(s + 0x70u, newX);
    store<float>(s + 0x74u, newY);
    store<float>(s + 0x78u, newZ);

    // Probe record at sp + 0x10, including the fields consumed by C01693.
    store<float>(sp + 0x10u, oldX); store<float>(sp + 0x14u, oldY); store<float>(sp + 0x18u, oldZ);
    store<float>(sp + 0x1cu, 1.0f);
    store<float>(sp + 0x20u, newX); store<float>(sp + 0x24u, newY); store<float>(sp + 0x28u, newZ);
    store<float>(sp + 0x2cu, 1.0f);
    store<uint32_t>(sp + 0x30u, load<uint32_t>(effect + 0x20u));
    store<uint32_t>(sp + 0x34u, load<uint32_t>(object + 0x168u));
    store<uint32_t>(sp + 0x38u, load<uint32_t>(effect + 0x30u));
    store<uint32_t>(sp + 0x3cu, 0u);
    store<uint32_t>(sp + 0x40u, 0u);
    store<uint32_t>(sp + 0x44u, 0u);
    store<uint32_t>(sp + 0x48u, 1u);
    store<uint32_t>(sp + 0x4cu, 0u);
    store<uint32_t>(sp + 0x50u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x54u, 0u);
#endif

    const uint32_t game = load<uint32_t>(kData_Holder_t64);
    Game_ProbeThenIntersect_C01693(gptr<void>(game), gptr<void>(sp + 0x10u));
    const uint32_t hit = static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[2]));
    if (hit == 0u)
    {
        const float distanceSquared = dx * dx + dy * dy + dz * dz;
        const float distance = ::sqrtf(::fabsf(distanceSquared));
        const float timer = load<float>(s + 0x88u) + distance;
        store<float>(s + 0x88u, timer);
        const uint32_t effectAfterProbe = load<uint32_t>(s + 0x90u);
        const float threshold = load<float>(effectAfterProbe + 0x14u);
        auto &ctx = *::ga2::g_env.ctx;
        ctx.f[0] = threshold;
        ctx.f[1] = timer;
        const bool expired = threshold <= timer;
        ctx.fcr31 = (ctx.fcr31 & ~0x00800000u) | (expired ? 0x00800000u : 0u);
        if (expired)
            Common_QueueTreeOfWord30_C00090(self);
        return;
    }

    if (load<uint32_t>(hit + 0x16cu) != (GA2_DISC_IS(EIGOU_1) ? 0x14u : 0x0au))
    {
        store<uint32_t>(sp + 0x80u, load<uint32_t>(hit + 0x168u));
        store<uint32_t>(sp + 0x84u, load<uint32_t>(sp + 0x30u));
        store<uint32_t>(sp + 0x88u, load<uint32_t>(sp + 0x34u));
        store<uint32_t>(sp + 0x8cu, load<uint32_t>(sp + 0x38u));
        store<uint32_t>(sp + 0x90u, 0u);
        const uint32_t transferGame = load<uint32_t>(kData_Holder_t64);
        Game_TransferSlotAmount_C01654(gptr<void>(transferGame), gptr<void>(sp + 0x80u));
    }

    (void)Libc_memset(gptr<void>(sp + 0xa0u), 0, 0x10u);
    store<uint32_t>(sp + 0xa0u, load<uint32_t>(s + 0x70u));
    store<uint32_t>(sp + 0xa4u, load<uint32_t>(s + 0x74u));
    store<uint32_t>(sp + 0xa8u, load<uint32_t>(s + 0x78u));
    constexpr uint32_t hitPositionOffset = 0x190u;
    const uint32_t hitPosition = hit + hitPositionOffset;

    const float radiusA = Game_GetFloatByState16C(gptr<void>(hit));
    ::ga2::g_env.ctx->f[20] = radiusA;
    const float radiusB = Game_GetFloatByState16C(gptr<void>(hit));
    const float radiusSquared = radiusA * radiusB;
    ::ga2::g_env.ctx->f[20] = radiusSquared;

    const auto current = vu0::lqc2(sp + 0xa0u);
    const auto target = vu0::lqc2(hitPosition);
    vu0::set(4, current);
    vu0::set(5, target);
    auto vf5 = vu0::sub<vu0::XYZ>(vu0::reg(5), current, target);
    vf5 = t35vu::squaredLength(vf5, vf5);
    vu0::set(5, vf5);
    const float separationSquared = vu0::lane<vu0::x>(vf5);
    ::ga2::setGpr128(25u, vu0::qmfc2(vf5));
    ::ga2::g_env.ctx->f[0] = separationSquared;
    ::ga2::g_env.ctx->fcr31 = (::ga2::g_env.ctx->fcr31 & ~0x00800000u) |
        (separationSquared < radiusSquared ? 0x00800000u : 0u);

    if (separationSquared < radiusSquared)
    {
        vu0::set(5, current);
        auto vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), target, current);
        vu0::sqc2(sp + 0xb0u, vf4);
        vf4 = vu0::lqc2(sp + 0xb0u);
        auto vf5length = t35vu::squaredLength(vu0::reg(5), vf4);
        auto vf6 = vu0::reg(6);
        vu0::set(4, vf4);
        vf6 = t35vu::normalise(vf4, vf5length, vf6);
        vu0::set(5, vf5length);
        vu0::set(6, vf6);
        vu0::sqc2(sp + 0xb0u, vf6);

        const float radius = Game_GetFloatByState16C(gptr<void>(hit));
        const float negativeRadius = -radius;
        ::ga2::g_env.ctx->f[0] = negativeRadius;
        const auto vf5scale = t35vu::mfc1Qmtc2(25u, negativeRadius);
        vu0::set(5, vf5scale);
        vf4 = vu0::lqc2(sp + 0xb0u);
        vf4 = vu0::mul<vu0::XYZW>(vf4, vf4, vu0::bc<vu0::x>(vf5scale));
        vu0::set(4, vf4);
        vu0::sqc2(sp + 0xa0u, vf4);
        const auto scaled = vu0::lqc2(sp + 0xa0u);
        const auto center = vu0::lqc2(hitPosition);
        vu0::set(5, center);
        vf4 = vu0::add<vu0::XYZW>(scaled, scaled, center);
        vu0::set(4, vf4);
        vu0::sqc2(sp + 0xa0u, vf4);
    }

    (void)Game_CreateScaledVoiceEffect_C02441(gptr<float>(sp + 0xa0u));
    Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
