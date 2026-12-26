#include "ga2gen.h"
#include "ga2/vu0.h"
#include "ga2/data_addr_wave_t64.h"
#include "game/w_t35_vu.h"
#include <cmath>
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
// orig zettai 0x186568, mugen-2 0x188008; cluster C06928
// Advance a budget effect, probe for a slot hit, and spawn its impact model on a close hit.
void C06928(float dt, ::ga2::gptr<void> self)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;

    ::ga2::GuestFrame frame(0xf0u);
    w114::save(frame, 0xb0u, 16u);
    w114::save(frame, 0xb8u, 17u);
    w114::save(frame, 0xc0u, 18u);
    w114::save(frame, 0xc8u, 19u);
    w114::save(frame, 0xd0u, 20u);
    w114::save(frame, 0xd8u, 31u);
    store<float>(frame.addr() + 0xe0u, ::ga2::g_env.ctx->f[20]);
    struct RestoreF20 {
        uint32_t slot;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = load<float>(slot); }
    } restoreF20{frame.addr() + 0xe0u};

    const uint32_t sp = frame.addr();
    const uint32_t s = self.addr;
    const uint32_t effect = load<uint32_t>(s + 0x90u);
    const uint32_t object = load<uint32_t>(s + 0x8cu);
    if (load<uint32_t>(object + 0x160u) == 0u)
        return;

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
    store<float>(sp + 0x00u, dx);
    store<float>(sp + 0x04u, dy);
    store<float>(sp + 0x08u, dz);
    store<float>(s + 0x70u, newX);
    store<float>(s + 0x74u, newY);
    store<float>(s + 0x78u, newZ);

    // C06806/C06807 see the original 0x40-byte probe record at sp + 0x10.
    store<float>(sp + 0x10u, oldX);
    store<float>(sp + 0x14u, oldY);
    store<float>(sp + 0x18u, oldZ);
    store<float>(sp + 0x1cu, 1.0f);
    store<float>(sp + 0x20u, newX);
    store<float>(sp + 0x24u, newY);
    store<float>(sp + 0x28u, newZ);
    store<float>(sp + 0x2cu, 1.0f);
    store<uint32_t>(sp + 0x30u, load<uint32_t>(effect + 0x1cu));
    store<uint32_t>(sp + 0x34u, load<uint32_t>(object + 0x168u));
    store<uint32_t>(sp + 0x38u, load<uint32_t>(effect + 0x2cu));
    store<uint32_t>(sp + 0x3cu, 0u);
    store<uint32_t>(sp + 0x40u, 0u);
    store<uint32_t>(sp + 0x44u, 0u);
    store<uint32_t>(sp + 0x48u, 0u);
    store<uint32_t>(sp + 0x4cu, 0u);

    const uint32_t game = load<uint32_t>(kData_Holder_t64);
    const uint32_t hit = load<uint32_t>(game + 0x54cu)
        ? Game_FindSlotHitByProbe_C06806(gptr<void>(game), gptr<void>(sp + 0x10u))
        : Game_ProbeSlotAndQueue_C06807(gptr<void>(game), gptr<void>(sp + 0x10u));

    if (hit == 0u)
    {
        const float distanceSquared = dx * dx + dy * dy + dz * dz;
        const float distance = ::sqrtf(::fabsf(distanceSquared));
        ::ga2::g_env.ctx->f[0] = distance;
        const float timer = load<float>(s + 0x88u) + distance;
        store<float>(s + 0x88u, timer);
        const uint32_t effectAfterProbe = load<uint32_t>(s + 0x90u);
        if (load<float>(effectAfterProbe + 0x14u) <= timer)
            Common_QueueTreeOfWord30_C00090(self);
        return;
    }

    // UNVERIFIED: synthetic fixtures cover the no-hit route, not this hit/consume branch.
    const uint32_t currentGame = load<uint32_t>(kData_Holder_t64);
    if (load<uint32_t>(currentGame + 0x54cu) != 0u)
    {
        store<uint32_t>(sp + 0x70u, load<uint32_t>(hit + 0x168u));
        store<uint32_t>(sp + 0x74u, load<uint32_t>(sp + 0x30u));
        store<uint32_t>(sp + 0x78u, load<uint32_t>(sp + 0x34u));
        store<uint32_t>(sp + 0x7cu, load<uint32_t>(sp + 0x38u));
        store<uint32_t>(sp + 0x80u, 0u);
        Game_StepUnitEntry_C06808(gptr<void>(currentGame), gptr<int32_t>(sp + 0x70u));
    }

    (void)Libc_memset(gptr<void>(sp + 0x90u), 0, 0x10u);
    store<uint32_t>(sp + 0x90u, load<uint32_t>(s + 0x70u));
    store<uint32_t>(sp + 0x94u, load<uint32_t>(s + 0x74u));
    store<uint32_t>(sp + 0x98u, load<uint32_t>(s + 0x78u));
    constexpr uint32_t hitPositionOffset = 0x180u;
    const uint32_t hitPosition = hit + hitPositionOffset;

    const float radiusA = Game_GetFloatByRange168(gptr<void>(hit));
    ::ga2::g_env.ctx->f[20] = radiusA;
    const float radiusB = Game_GetFloatByRange168(gptr<void>(hit));
    const float radiusSquared = radiusA * radiusB;
    ::ga2::g_env.ctx->f[20] = radiusSquared;

    const auto current = vu0::lqc2(sp + 0x90u);
    const auto target = vu0::lqc2(hitPosition);
    vu0::set(4, current);
    vu0::set(5, target);
    auto vf5 = vu0::sub<vu0::XYZ>(target, current, target);
    vf5 = t35vu::squaredLength(vf5, vf5);
    vu0::set(5, vf5);
    const float separationSquared = vu0::lane<vu0::x>(vf5);
    t35vu::setGprLow(25u, vu0::bits(separationSquared));
    ::ga2::g_env.ctx->f[0] = separationSquared;
    ::ga2::g_env.ctx->fcr31 = (::ga2::g_env.ctx->fcr31 & ~0x00800000u) |
        (separationSquared < radiusSquared ? 0x00800000u : 0u);

    if (separationSquared < radiusSquared)
    {
        auto vf4 = vu0::sub<vu0::XYZW>(vu0::reg(4), target, current);
        vu0::sqc2(sp + 0xa0u, vf4);
        vf4 = vu0::lqc2(sp + 0xa0u);
        auto vf5length = t35vu::squaredLength(vu0::reg(5), vf4);
        auto vf6 = vu0::reg(6);
        vu0::set(4, vf4);
        vf6 = t35vu::normalise(vf4, vf5length, vf6);
        vu0::set(5, vf5length);
        vu0::set(6, vf6);
        vu0::sqc2(sp + 0xa0u, vf6);

        const float radius = Game_GetFloatByRange168(gptr<void>(hit));
        const float negativeRadius = -radius;
        ::ga2::g_env.ctx->f[0] = negativeRadius;
        const auto vf5scale = t35vu::mfc1Qmtc2(25u, negativeRadius);
        vu0::set(5, vf5scale);
        vf4 = vu0::lqc2(sp + 0xa0u);
        vf4 = vu0::mul<vu0::XYZW>(vf4, vf4, vu0::bc<vu0::x>(vf5scale));
        vu0::set(4, vf4);
        vu0::sqc2(sp + 0x90u, vf4);
        const auto scaled = vu0::lqc2(sp + 0x90u);
        vf4 = vu0::add<vu0::XYZW>(scaled, scaled, target);
        vu0::set(4, vf4);
        vu0::sqc2(sp + 0x90u, vf4);
    }

    (void)Game_CreateModelAtQuad_C07006(gptr<void>(sp + 0x90u));
    Common_QueueTreeOfWord30_C00090(self);
}
#endif
GA2_END_DISC_NS
