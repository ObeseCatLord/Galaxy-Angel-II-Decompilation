// t224: the per-frame approach of a unit to its followed object (C02018). The name is descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x00177da8, mugen-1 0x00182a70, mugen-2 0x00179848, eigou-1 0x00186990, eigou-2 0x00183590; cluster C02018
// Without a followed object (C02026) rerolls the unit (C02024). Within the object's radius the unit stops: its four
// floats +0xf8..+0x104 are cleared, C02022 runs and the state +0x48 becomes 6. Else it moves towards the object by at
// most half the speed times dt (or onto it), steers by its own position (C02036) and turns towards +0xc0 (C02038).
// Frame 0x40: the difference vector at +0, s0..s2 +0x10 .. +0x20, ra +0x28, f20 +0x30, f21 +0x38.
void Game_ApproachFollowed_C02018(gptr<void> self, float dt)
{
    namespace vu = ::ga2::vu0;
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kPosition = 0x180u;
#else
    constexpr uint32_t kPosition = 0x190u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    store<uint32_t>(frame.addr() + 0x38u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[21]));
    w114::save(frame, 0x28u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x30u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    const uint32_t position = object + 0xb0u;
    const uint32_t target = C02026(self).addr;
    if (target == 0u)
    {
        Game_RerollOffsetsFromRow_C02024(self);
        return;
    }
    const uint32_t place = target + kPosition;
    const vu::Vec diff = vu::sub<vu::X | vu::Y | vu::Z>(vu::lqc2(place), vu::lqc2(place), vu::lqc2(position));
    vu::set(5, vu::lqc2(position));
    vu::sqc2(sp, diff);
    vu::Vec square = vu::lqc2(sp);
    square = vu::mul<vu::X | vu::Y | vu::Z>(square, square, square);
    square = vu::add<vu::X>(square, square, vu::bc<1>(square));
    square = vu::add<vu::X>(square, square, vu::bc<2>(square));
    vu::set(4, square);
    vu::setQ(vu::sqrt(vu::lane<0>(square)));
    const float distance = vu::q();
#if GA2_FAMILY_IS(A)
    const float radius = Game_GetFloatByRange168(gptr<void>(target));
#else
    const float radius = Game_GetFloatByState16C(gptr<void>(target));
#endif
    if (distance < radius)
    {
        store<uint32_t>(object + 0xfcu, 0u);
        store<uint32_t>(object + 0xf8u, 0u);
        store<uint32_t>(object + 0x100u, 0u);
        store<uint32_t>(object + 0x104u, 0u);
        // C02022 takes its argument and return address from the registers (a0 = self at the original's jal)
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t pc = ctx->pc;
        const __m128i ra = ctx->r[31];
        ::ga2::abi::setScalarReg(ctx->r[4], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object))));
        ::ga2::abi::setScalarReg(ctx->r[31], static_cast<uint64_t>(kAddr_Game_ApproachFollowed_C02018 + 0xa0u));
        C02022(self);
        ctx = ::ga2::g_env.ctx;
        ctx->r[31] = ra;
        ctx->pc = pc;
        store<uint32_t>(object + 0x48u, 6u);
        return;
    }
    const float step = load<float>(kData_Float_ApproachSpeed_t224) * 0.5f * dt;
    if (distance < step)
    {
        uint8_t quad[16];
        std::memcpy(quad, &::ga2::at<uint8_t>(place & ~15u), 16);
        std::memcpy(&::ga2::at<uint8_t>(position & ~15u), quad, 16);
    }
    else
    {
        const float scale = ::ga2::fdivS(step, distance);
        vu::Vec moved = vu::lqc2(sp);
        const vu::Vec factor = vu::qmtc2(_mm_cvtsi32_si128(static_cast<int32_t>(vu::bits(scale))));
        vu::set(5, factor);
        moved = vu::mul<vu::X | vu::Y | vu::Z>(moved, moved, vu::bc<0>(factor));
        vu::sqc2(sp, moved);
        const vu::Vec old = vu::lqc2(position);
        const vu::Vec offset = vu::lqc2(sp);
        vu::set(5, offset);
        const vu::Vec result = vu::add<vu::X | vu::Y | vu::Z>(old, old, offset);
        vu::set(4, result);
        vu::sqc2(position, result);
    }
    Game_SteerToPoint_C02036(self, gptr<float>(position), dt, load<float>(kData_Float_SteerLowest_t224),
                             load<float>(kData_Float_SteerHighest_t224), load<float>(kData_Float_SteerRate_t224),
                             load<float>(kData_Float_SteerSpeedUp_t224), load<float>(kData_Float_SteerBrake_t224),
                             load<float>(kData_Float_SteerTurn_t224));
    Game_TurnBasisTowards_C02038(self, gptr<float>(object + 0xc0u), dt,
                                 load<float>(kData_Float_SteerTurn_t224) * std::bit_cast<float>(0x3f999999u));
}
GA2_END_DISC_NS
