#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

// orig mugen-1 0x18d248, eigou-1 0x192858, eigou-2 0x18dd68; cluster C02188
// Check the directed-object distance and angle gates, then update its timer or emit it when the timer expires.
// UNVERIFIED: the emission path reaches C02157, which creates game resources and needs an integrated resource fixture.
void C02188(float distance, float dt, gptr<void> self, gptr<void> other, gptr<void> input, gptr<void> params)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS4);
    w114::save(frame, 0x38u, w114::kRa);
    store<float>(frame.addr() + 0x40u, ::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr() + 0x48u, ::ga2::g_env.ctx->f[21]);
    struct RestoreFloatRegs
    {
        uint32_t sp;
        ~RestoreFloatRegs()
        {
            ::ga2::g_env.ctx->f[20] = load<float>(sp + 0x40u);
            ::ga2::g_env.ctx->f[21] = load<float>(sp + 0x48u);
        }
    } restore{frame.addr()};
    ::ga2::g_env.ctx->f[21] = dt;

    const uint32_t matrix = load<uint32_t>(input.addr + 4u);
    auto vf4 = vu::lqc2(other.addr + 0x190u);
    vu::set(4u, vf4);
    auto vf5 = vu::lqc2(matrix + 0x30u);
    vu::set(5u, vf5);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::set(4u, vf4);
    vu::sqc2(frame.addr(), vf4);

    vf4 = vu::lqc2(frame.addr());
    vu::set(4u, vf4);
    vf5 = vu::mul<vu::XYZ>(vf5, vf4, vf4);
    vu::set(5u, vf5);
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::y>(vf5));
    vu::set(5u, vf5);
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<vu::z>(vf5));
    vu::set(5u, vf5);
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
    vf5 = vu::addq<vu::X>(vf5, vu::reg(0u), vu::q());
    vu::set(5u, vf5);
    vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0u)), vu::lane<vu::x>(vf5)));
    auto vf6 = vu::sub<vu::XYZW>(vu::reg(6u), vu::reg(0u), vu::reg(0u));
    vu::set(6u, vf6);
    vf6 = vu::mulq<vu::XYZ>(vf6, vf4, vu::q());
    vu::set(6u, vf6);
    vu::sqc2(frame.addr(), vf6);

    if (!(distance <= load<float>(params.addr + 0x10u)))
        return;
    if (!(load<float>(params.addr + 0x14u) <= distance))
        return;

    vf4 = vu::lqc2(load<uint32_t>(input.addr + 4u) + 0x20u);
    vu::set(4u, vf4);
    vf5 = vu::lqc2(frame.addr());
    vu::set(5u, vf5);
    vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf5);
    vu::set(4u, vf4);
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::y>(vf4));
    vu::set(4u, vf4);
    vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::z>(vf4));
    vu::set(4u, vf4);
    const float dot = vu::lane<vu::x>(vf4);
    ::ga2::g_env.ctx->f[20] = dot;
    if (!(Libc_cosf(load<float>(params.addr + 8u)) <= dot))
        return;

    const float timer = load<float>(input.addr + 0x10u);
    if (timer <= 0.0f)
    {
        if (load<uint32_t>(input.addr + 4u) != 0u)
        {
            // The guest call ABI is C02157(self, input, params, other).
            Game_EmitDirectedObject_C02157(self, input, params, other);
            store<float>(input.addr + 0x10u,
                         load<float>(input.addr + 0x10u) + load<float>(params.addr + 0x0cu));
            return;
        }
    }
    store<float>(input.addr + 0x10u, timer - dt);
}
#endif
GA2_END_DISC_NS
