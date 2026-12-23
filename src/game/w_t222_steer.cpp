// t222: the step of a homing object (C02016).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <algorithm>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::load128;
using ::ga2::store;
using ::ga2::store128;
namespace vu = ::ga2::vu0;

// orig zettai 0x00177920, mugen-1 0x001825c8, mugen-2 0x001793c0, eigou-1 0x001864e8, eigou-2 0x001830e8; cluster C02016
// Descriptive name: adds dt to the age at +0xf8 (past the limit: new random row), places the aim point at +0xb0 (the
// offset +0xd0 in the model's matrix, moved ahead by twice the model's speed), then steers to it with C02036 and turns.
// Weight +0xf0 and factor +0xf4 shape the turn rate. Frame 0x70: the matrix at +0, the lead vector at +0x40.
void Game_HomeOnModel_C02016(gptr<void> self, float dt)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kMatrix = 0x710u, kPosition = 0x180u, kForward = 0x190u, kSpeed = 0x1a8u, kRate = 0x20cu,
                       kTurn = 0x214u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kMatrix = 0x780u, kPosition = 0x190u, kForward = 0x1a0u, kSpeed = 0x1b8u, kRate = 0x248u,
                       kTurn = 0x250u;
#else
    constexpr uint32_t kMatrix = 0x870u, kPosition = 0x190u, kForward = 0x1a0u, kSpeed = 0x1b8u, kRate = 0x254u,
                       kTurn = 0x25cu;
#endif
    ::ga2::GuestFrame frame(0x70u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    w114::save(frame, 0x50u, w114::kS0);
    store<float>(frame.addr() + 0x60u, ctx->f[20]);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t sp = frame.addr(), object = self.addr;

    const float age = load<float>(object + 0xf8u) + dt;
    store<float>(object + 0xf8u, age);
    if (load<float>(kData_F32_HomeAge_t222) < age)
        (void)Game_RandomizeFloatRow_C02035(self);

    uint32_t model = load<uint32_t>(object + 0x54u) + kMatrix;
    const __m128i row0 = load128(model), row1 = load128(model + 0x10u), row2 = load128(model + 0x20u),
                  row3 = load128(model + 0x30u);
    store128(sp, row0);
    store128(sp + 0x10u, row1);
    store128(sp + 0x20u, row2);
    store128(sp + 0x30u, row3);
    store128(sp + 0x30u, load128(load<uint32_t>(object + 0x54u) + kPosition));

    const uint32_t aim = object + 0xb0u;
    {
        const vu::Vec vf4 = vu::lqc2(sp), vf5 = vu::lqc2(sp + 0x10u), vf6 = vu::lqc2(sp + 0x20u),
                      vf7 = vu::lqc2(sp + 0x30u), vf8 = vu::lqc2(object + 0xd0u);
        vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), vf4, vu::bc<0>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf5, vu::bc<1>(vf8));
        acc = vu::madda<vu::XYZW>(acc, vf6, vu::bc<2>(vf8));
        const vu::Vec vf9 = vu::madd<vu::XYZW>(vu::reg(9), acc, vf7, vu::bc<3>(vf8));
        vu::setAcc(acc);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::sqc2(aim, vf9);
    }
    {
        model = load<uint32_t>(object + 0x54u);
        const float speed = load<float>(model + kSpeed);
        const float lead = (speed + speed) * dt;
        vu::Vec vf4 = vu::lqc2(model + kForward);
        const vu::Vec vf5 = vu::qmtc2AfterMfc1(lead, 25);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<0>(vf5));
        vu::set(5, vf5);
        vu::set(4, vf4);
        vu::sqc2(sp + 0x40u, vf4);
    }
    {
        vu::Vec vf4 = vu::lqc2(aim);
        const vu::Vec vf5 = vu::lqc2(sp + 0x40u);
        vf4 = vu::add<vu::XYZ>(vf4, vf4, vf5);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(aim, vf4);
    }

    model = load<uint32_t>(object + 0x54u);
    float rate = load<float>(model + kRate) * load<float>(kData_F32_HomeRateScale_t222);
    rate = std::max(rate, load<float>(kData_F32_HomeRateFloor_t222));
    float highest = load<float>(model + kTurn) * load<float>(kData_F32_HomeSpeedScale_t222);
    highest = std::max(highest, load<float>(kData_F32_HomeSpeedFloor_t222));
    const float lowest = load<float>(kData_F32_HomeLowest_t222);

    float distance;
    {
        const vu::Vec vf4 = vu::lqc2(aim);
        vu::Vec vf5 = vu::lqc2(object + 0xa0u);
        vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
        vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
        vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
        const float q = vu::sqrt(vu::lane<0>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setQ(q);
        distance = q;
    }
    if (distance < load<float>(kData_F32_HomeNear_t222))
    {
        const float scaled = ::ga2::fdivS(highest * distance, load<float>(kData_F32_HomeNear_t222));
        highest = std::max(scaled, load<float>(kData_F32_HomeNearFloor_t222));
    }
    const float weight = ::ga2::fdivS(load<float>(object + 0xf0u), highest);
    rate *= distance * load<float>(kData_F32_HomeDistanceScale_t222);
    rate *= load<float>(object + 0xf4u);
    const float fade = std::max(1.0f - weight, 0.0f);
    const float turnLow = load<float>(kData_F32_HomeTurnLow_t222);
    const float turnHigh = load<float>(kData_F32_HomeTurnHigh_t222);
    const float speedMark = load<float>(kData_F32_HomeMark_t222);
    const float turnRate = fade * (turnHigh - turnLow) + turnLow;
    Game_SteerToPoint_C02036(self, gptr<float>(aim), dt, lowest, highest, rate, speedMark, speedMark, turnRate);
    Game_TurnTowardTarget_C02025(self, dt);
}
GA2_END_DISC_NS
