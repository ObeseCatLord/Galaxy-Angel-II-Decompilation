#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
}

// orig zettai 0x176a18, mugen-2 0x1784b8; cluster C06871
// Update an old crest target, route invalid targets, and advance its aim state.
void CUnitOldCrest_vfn_8_C06871(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 31u);
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::store<float>(frame.addr() + 0x10u, ctx->f[20]);
    ::ga2::store<float>(frame.addr() + 0x18u, ctx->f[21]);
    struct Restore06871 {
        uint32_t sp;
        ~Restore06871() {
            ::ga2::g_env.ctx->f[20] = ::ga2::load<float>(sp + 0x10u);
            ::ga2::g_env.ctx->f[21] = ::ga2::load<float>(sp + 0x18u);
        }
    } restore{frame.addr()};
    ctx->f[21] = dt;

    const uint32_t s = self.addr;
    const uint32_t initialTarget = load<uint32_t>(s + 0x2fcu);
    if (initialTarget != 0u && load<uint32_t>(initialTarget + 0x364u) != 0u &&
        load<int32_t>(initialTarget + 0x1d0u) > 0 && load<int32_t>(s + 0x1dcu) > 0) {
        const float radius = Game_GetFloatByRange168(gptr<void>(initialTarget));
        const uint32_t target = load<uint32_t>(s + 0x2fcu);
        const auto selfPosition = vu::lqc2(s + 0x180u);
        const auto targetPosition = vu::lqc2(target + 0x180u);
        vu::set(4u, selfPosition);
        vu::set(5u, targetPosition);
        vu::set(5u, vu::sub<vu::XYZ>(vu::reg(5u), vu::reg(4u), vu::reg(5u)));
        vu::set(5u, vu::mul<vu::XYZ>(vu::reg(5u), vu::reg(5u), vu::reg(5u)));
        vu::set(5u, vu::add<vu::X>(vu::reg(5u), vu::reg(5u), vu::bc<vu::y>(vu::reg(5u))));
        vu::set(5u, vu::add<vu::X>(vu::reg(5u), vu::reg(5u), vu::bc<vu::z>(vu::reg(5u))));
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5u))));
        const float difference = vu::q() - radius * load<float>(target + 0x7f0u);
        ctx->f[20] = difference;

        const uint32_t keepTarget = load<uint32_t>(s + 0x1ecu);
        if (keepTarget != 0u) {
            const uint32_t active = load<uint32_t>(s + 0x1f0u);
            if (active != 0u && load<uint32_t>(s + 0x1e8u) == load<uint32_t>(s + 0x1e4u)) {
                if (load<uint32_t>(s + 0x99cu) == 0u) {
                    store<uint32_t>(s + 0x2f4u, 3u);
                    return;
                }
            }
        }
        Game_UpdateRangeEmitters_C06897(dt, self);
        Game_UnitAimUpdate_C06855(self, dt, difference);
        return;
    }

    if (load<uint32_t>(s + 0x99cu) != 0u) {
        const uint32_t fallback = load<uint32_t>(s + 0x300u);
        store<uint32_t>(s + 0x2f4u, 4u);
        store<uint32_t>(s + 0x2fcu, fallback);
        store<uint32_t>(s + 0x1fcu, 0u);
        store<uint32_t>(s + 0x5ecu, 0u);
        return;
    }

    const uint32_t randomize = load<uint32_t>(s + 0x1f4u);
    store<uint32_t>(s + 0x2f4u, 0u);
    store<uint32_t>(s + 0x2f8u, 0u);
    store<uint32_t>(s + 0x5ecu, 0u);
    store<uint32_t>(s + 0x2fcu, s);
    if (randomize == 0u)
        store<uint32_t>(s + 0x1fcu, 0u);
    else {
        // UNVERIFIED: the random pair update needs the global RNG fixture.
        Game_RandomizeFloatPair(self);
    }
}
#endif
GA2_END_DISC_NS
