#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t64.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
// orig zettai 0x185d78, mugen-1 0x192ae0, mugen-2 0x187818, eigou-1 0x198168, eigou-2 0x193640; cluster C02230
// Advance the timed effect and prepare its view-space probe request.
void C02230(float dt, ::ga2::gptr<void> self)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;

    const uint32_t s = self.addr;
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0x90u, 16u); w114::save(frame, 0x98u, 17u);
    w114::save(frame, 0xa0u, 18u); w114::save(frame, 0xa8u, 19u);
    w114::save(frame, 0xb0u, 20u); w114::save(frame, 0xb8u, 21u);
    w114::save(frame, 0xc0u, 31u);
    store<float>(frame.addr() + 0xc8u, ::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr() + 0xd0u, ::ga2::g_env.ctx->f[21]);
    struct RestoreFloats { uint32_t p; ~RestoreFloats() { ::ga2::g_env.ctx->f[20] = load<float>(p + 0xc8u); ::ga2::g_env.ctx->f[21] = load<float>(p + 0xd0u); } } restore{frame.addr()};
#else
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0xa0u, 16u); w114::save(frame, 0xa8u, 17u);
    w114::save(frame, 0xb0u, 18u); w114::save(frame, 0xb8u, 31u);
#endif
    const uint32_t sp = frame.addr();

    // The instruction sequence loads the old position before writing either coordinate.
    const float oldX = load<float>(s + 0x70);
    const float oldY = load<float>(s + 0x74);
    const float remaining = load<float>(s + 0x88);
    const float halfRemaining = remaining - remaining * 0.5f;
    const float dx = load<float>(s + 0x94);
    const float dy = load<float>(s + 0x98);
    store<float>(sp, dx);
    store<float>(sp + 4u, dy);
    store<float>(s + 0x64, oldX);
    store<float>(s + 0x68, oldY);
    store<float>(s + 0x70, oldX + dx);
    store<float>(s + 0x74, oldY + dy);
    store<float>(s + 0x9c, load<float>(s + 0x9c) + dt);
    store<float>(s + 0x88, halfRemaining);

    const bool probe = halfRemaining <= 3.0f;
    auto &condition = ::ga2::g_env.ctx->fcr31;
    condition = (condition & ~0x00800000u) | (probe ? 0x00800000u : 0u);
    if (!probe)
        return;

    // UNVERIFIED: successful hit and consume branches remain outside this no-hit fixture.
    const uint32_t object = load<uint32_t>(s + 0x8cu);
    const uint32_t pointLocal = sp + (GA2_FAMILY_IS(A) ? 0x80u : 0x90u);
    (void)Libc_memset(gptr<void>(sp + 0x10u), 0, 0x10u);

    const uint32_t game = load<uint32_t>(kData_Holder_t64);
    const uint32_t table = load<uint32_t>(kData_Ptr_Output_t64);
    uint32_t index;
#if GA2_FAMILY_IS(A)
    index = Game_GetWord448(gptr<void>(game));
#else
    constexpr uint32_t stateOffsets[5] = {0u, 0x450u, 0u, 0x4f0u, 0x450u};
    index = load<uint32_t>(game + stateOffsets[GA2_DISC]);
#endif
    const uint32_t camera = load<uint32_t>(table + 0x0cu) + index * 4u;
    const uint32_t view = load<uint32_t>(camera);

    // Request header and source point.
    constexpr uint32_t originOffsets[5] = {0x180u, 0x190u, 0x180u, 0x190u, 0x190u};
    const uint32_t origin = object + originOffsets[GA2_DISC];
    store<uint32_t>(sp + 0x10u, load<uint32_t>(origin));
    store<uint32_t>(sp + 0x14u, load<uint32_t>(origin + 4u));
    store<uint32_t>(sp + 0x18u, load<uint32_t>(origin + 8u));
    store<uint32_t>(sp + 0x20u, load<uint32_t>(origin));
    store<float>(sp + 0x24u, load<float>(origin + 4u) + 1.0f);
    store<uint32_t>(sp + 0x28u, load<uint32_t>(origin + 8u));
    store<float>(sp + 0x2cu, 1.0f);
    store<uint32_t>(sp + 0x50u, 2u);
    store<uint32_t>(sp + 0x4cu, 0u);
    if (GA2_DISC_IS(EIGOU_1)) store<uint32_t>(sp + 0x64u, 0u);
    store<uint32_t>(sp + 0x54u, 0u);
    store<uint32_t>(sp + 0x58u, GA2_FAMILY_IS(A) ? 0u : 1u);
    store<uint32_t>(sp + 0x5cu, 0u);
    if (!GA2_FAMILY_IS(A)) store<uint32_t>(sp + 0x60u, 0u);

    const float x = load<float>(s + 0x7cu) - 320.0f;
    const float y = load<float>(s + 0x80u) - 240.0f;
    const float z = load<float>(view + 0xbcu);
    store<float>(pointLocal, x);
    store<float>(pointLocal + 4u, y);
    store<float>(pointLocal + 8u, z);
    store<float>(pointLocal + 12u, 0.0f);

    const uint32_t matrix = view + 0x60u;
    const auto vf4 = vu0::lqc2(matrix + 0x00u);
    const auto vf5 = vu0::lqc2(matrix + 0x10u);
    const auto vf6 = vu0::lqc2(matrix + 0x20u);
    const auto vf7 = vu0::lqc2(matrix + 0x30u);
    const auto vf8 = vu0::lqc2(pointLocal);
    auto acc = vu0::mula<vu0::XYZW>(vu0::acc(), vf4, vu0::bc<vu0::x>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, vf5, vu0::bc<vu0::y>(vf8));
    acc = vu0::madda<vu0::XYZW>(acc, vf6, vu0::bc<vu0::z>(vf8));
    auto vf9 = vu0::madd<vu0::XYZW>(vu0::reg(9), acc, vf7, vu0::bc<vu0::w>(vf8));
    vu0::setAcc(acc);
    vu0::set(4, vf4); vu0::set(5, vf5); vu0::set(6, vf6); vu0::set(7, vf7); vu0::set(8, vf8); vu0::set(9, vf9);
    vu0::sqc2(pointLocal, vf9);

    auto vf4out = vu0::lqc2(pointLocal);
    auto vf5len = t35vu::squaredLength(vu0::reg(5), vf4out);
    auto vf6unit = vu0::reg(6);
    vu0::set(5, vf5len);
    vf6unit = t35vu::normalise(vf4out, vf5len, vf6unit);
    vu0::set(5, vf5len);
    vu0::set(6, vf6unit);
    vu0::sqc2(pointLocal, vf6unit);

    const uint32_t effect = load<uint32_t>(s + 0x90u);
    const float scale = load<float>(effect + 0x14u);
    const auto vf5scale = t35vu::mfc1Qmtc2(25u, scale);
    vu0::set(5, vf5scale);
    vf4out = vu0::lqc2(pointLocal);
    vf4out = vu0::mul<vu0::XYZW>(vf4out, vf4out, vu0::bc<vu0::x>(vf5scale));
    vu0::set(4, vf4out);
    vu0::sqc2(pointLocal, vf4out);
    const auto originVec = vu0::lqc2(sp + 0x10u);
    const auto scaled = vu0::lqc2(pointLocal);
    vu0::set(5, scaled);
    vf4out = vu0::add<vu0::XYZW>(originVec, originVec, scaled);
    vu0::set(4, vf4out);
    vu0::sqc2(pointLocal, vf4out);

    constexpr uint32_t effectWordA[5] = {0x84u, 0xb4u, 0x84u, 0xb4u, 0xb4u};
    constexpr uint32_t effectWordB[5] = {0x90u, 0xc0u, 0x90u, 0xc0u, 0xc0u};
    store<uint32_t>(sp + 0x40u, load<uint32_t>(effect + effectWordA[GA2_DISC]));
    store<uint32_t>(sp + 0x44u, load<uint32_t>(object + 0x168u));
    store<uint32_t>(sp + 0x48u, load<uint32_t>(effect + effectWordB[GA2_DISC]));
    store<uint32_t>(sp + 0x50u, 0u);
    store<float>(sp + 0x30u, vu0::lane<0>(vf4out));
    store<float>(sp + 0x34u, vu0::lane<1>(vf4out));
    store<float>(sp + 0x38u, vu0::lane<2>(vf4out));
    store<float>(sp + 0x3cu, 1.0f);
#if GA2_FAMILY_IS(A)
    (void)Game_ProbeSlotAndQueue_C06807(gptr<void>(game), gptr<void>(sp + 0x20u));
#else
    (void)Game_FindIntersectedSlot_C01653(gptr<void>(game), gptr<void>(sp + 0x20u));
#endif
    Common_QueueTreeOfWord30_C00090(self);
    constexpr uint32_t counterOffsets[5] = {0xac8u, 0xc98u, 0xac8u, 0xd98u, 0xc98u};
    const uint32_t counter = load<uint32_t>(s + 0x8cu) + counterOffsets[GA2_DISC];
    store<uint32_t>(counter, load<uint32_t>(counter) - 1u);
}
GA2_END_DISC_NS
