#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

}

// orig mugen-1 0x18d0f0, eigou-1 0x192700, eigou-2 0x18dc10; cluster C02187
// Test the directed shot's range and facing, then update its cooldown or emit the shot.
void C02187_W100(gptr<void> self, gptr<void> input, gptr<void> params, gptr<void> other,
                 float range, float dt)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, 16u);
    w114::save(frame, 0x18u, 17u);
    w114::save(frame, 0x20u, 18u);
    w114::save(frame, 0x28u, 19u);
    w114::save(frame, 0x30u, 20u);
    w114::save(frame, 0x38u, 31u);
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::store<float>(frame.addr() + 0x40u, ctx->f[20]);
    ::ga2::store<float>(frame.addr() + 0x48u, ctx->f[21]);
    struct Restore02187 {
        uint32_t sp;
        ~Restore02187() {
            ::ga2::g_env.ctx->f[20] = ::ga2::load<float>(sp + 0x40u);
            ::ga2::g_env.ctx->f[21] = ::ga2::load<float>(sp + 0x48u);
        }
    } restore{frame.addr()};
    ctx->f[21] = dt;

    const uint32_t s = self.addr;
    const uint32_t in = input.addr;
    const uint32_t p = params.addr;
    const uint32_t o = other.addr;
    const uint32_t transform = load<uint32_t>(p + 4u);
    auto vf4 = vu::lqc2(in + 0x190u);
    const auto vf5 = vu::lqc2(transform + 0x30u);
    vu::set(5u, vf5);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::set(4u, vf4);
    vu::sqc2(frame.addr(), vf4);
    vf4 = vu::lqc2(frame.addr());
    auto squares = vu::mul<vu::XYZ>(vu::reg(5u), vf4, vf4);
    squares = vu::add<vu::X>(squares, squares, vu::bc<vu::y>(squares));
    squares = vu::add<vu::X>(squares, squares, vu::bc<vu::z>(squares));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(squares)));
    squares = vu::addq<vu::X>(squares, vu::reg(0u), vu::q());
    const float inverse = vu::div(vu::lane<vu::w>(vu::reg(0u)), vu::lane<vu::x>(squares));
    vu::setQ(inverse);
    auto normalized = vu::sub<vu::XYZW>(vu::reg(6u), vu::reg(0u), vu::reg(0u));
    normalized = vu::mulq<vu::XYZ>(normalized, vf4, vu::q());
    vu::set(5u, squares);
    vu::set(6u, normalized);
    vu::sqc2(frame.addr(), normalized);

    if (!(range <= load<float>(o + 0x10u))) return;
    if (!(load<float>(o + 0x14u) <= range)) return;

    auto matrix = vu::lqc2(transform + 0x20u);
    const auto unit = vu::lqc2(frame.addr());
    matrix = vu::mul<vu::XYZ>(matrix, matrix, unit);
    matrix = vu::add<vu::X>(matrix, matrix, vu::bc<vu::y>(matrix));
    matrix = vu::add<vu::X>(matrix, matrix, vu::bc<vu::z>(matrix));
    vu::set(4u, matrix);
    vu::set(5u, unit);
    ctx->f[20] = vu::lane<vu::x>(matrix);

    const float cosine = Libc_cosf(load<float>(o + 8u));
    if (!(cosine <= ctx->f[20])) return;

    const float cooldown = load<float>(p + 0x10u);
    if (!(cooldown <= 0.0f)) {
        store<float>(p + 0x10u, cooldown - dt);
        return;
    }
    if (load<uint32_t>(p + 4u) == 0u) {
        store<float>(p + 0x10u, cooldown - dt);
        return;
    }
    // UNVERIFIED: tests cover range/facing rejection and cooldown decrement; this emission path requires the full shot-task fixture.
    Game_EmitDirectedShot_C02156(self, params, other, input);
    const float base = load<float>(o + 0x0cu);
    const float current = load<float>(p + 0x10u);
    store<float>(p + 0x10u, current + base);
}
#endif
GA2_END_DISC_NS
