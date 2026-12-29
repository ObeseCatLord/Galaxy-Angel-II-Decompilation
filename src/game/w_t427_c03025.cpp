// C03025: advance the model collision record and create its contact model.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

uint32_t c03025FrameSize()
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    return 0x110u;
#else
    return 0x120u;
#endif
}
}

// orig zettai 0x1c4ae8, mugen-1 0x1c91c8, mugen-2 0x1c6588, eigou-1 0x1d0800, eigou-2 0x1c9d60; cluster C03025
// Advance the model collision record, probe its slot, and create the contact model.
// UNVERIFIED: model-present animation and probe-hit transfer/contact/effect branches need synthetic hit coverage.
void C03025(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(c03025FrameSize());
    const uint32_t sp = frame.addr();
    auto *ctx = ::ga2::g_env.ctx;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    w114::save(frame, 0xD0u, w114::kS0);
    w114::save(frame, 0xD8u, w114::kS1);
    w114::save(frame, 0xE0u, w114::kS2);
    w114::save(frame, 0xE8u, w114::kS3);
    w114::save(frame, 0xF0u, w114::kS4);
    w114::save(frame, 0xF8u, w114::kS5);
    w114::save(frame, 0x100u, w114::kRa);
    constexpr uint32_t f20Slot = 0x108u;
#else
    w114::save(frame, 0xE0u, w114::kS0);
    w114::save(frame, 0xE8u, w114::kS1);
    w114::save(frame, 0xF0u, w114::kS2);
    w114::save(frame, 0xF8u, w114::kS3);
    w114::save(frame, 0x100u, w114::kS4);
    w114::save(frame, 0x108u, w114::kS5);
    w114::save(frame, 0x110u, w114::kRa);
    constexpr uint32_t f20Slot = 0x118u;
#endif
    store<float>(sp + f20Slot, ctx->f[20]);
    struct RestoreF20 { float value; ~RestoreF20() { ::ga2::g_env.ctx->f[20] = value; } } restore{ctx->f[20]};
    ctx->f[20] = dt;

    const uint32_t s = self.addr;
    const uint32_t state = load<uint32_t>(kData_Ptr_Game_t200);
    const uint32_t record = s + 0x60u;
    auto timerStep = [&]() {
        const uint32_t slots = load<uint32_t>(s + 0x68u) + 8u;
        if (load<float>(slots + 0x24u) <= load<float>(s + 0x90u))
            Common_QueueTreeOfWord30_C00090(self);
        store<float>(s + 0x90u, load<float>(s + 0x90u) + dt);
    };

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (Game_GetWord448(gptr<void>(state)) != 0u)
    {
        store<float>(sp + 0x00u, load<float>(record + 0x18u));
        store<float>(sp + 0x04u, load<float>(record + 0x1Cu));
        store<float>(sp + 0x08u, load<float>(record + 0x20u));
        store<float>(sp + 0x0Cu, 1.0f);
        if (Common_TestSixPlanes(gptr<float>(state + 0x460u), gptr<float>(sp), ::ga2::floatFromBits(0x40E245A1u)) == 0)
        {
            Common_QueueTreeOfWord30_C00090(self);
            return;
        }
    }
#elif GA2_DISC_IS(EIGOU_1)
    if (load<uint32_t>(state + 0x4F0u) != 0u)
    {
        store<float>(sp + 0x00u, load<float>(record + 0x18u));
        store<float>(sp + 0x04u, load<float>(record + 0x1Cu));
        store<float>(sp + 0x08u, load<float>(record + 0x20u));
        store<float>(sp + 0x0Cu, 1.0f);
        if (Common_TestSixPlanes(gptr<float>(state + 0x510u), gptr<float>(sp), ::ga2::floatFromBits(0x40E245A1u)) == 0)
        {
            Common_QueueTreeOfWord30_C00090(self);
            return;
        }
    }
#else
    if (load<uint32_t>(state + 0x450u) != 0u)
    {
        store<float>(sp + 0x00u, load<float>(record + 0x18u));
        store<float>(sp + 0x04u, load<float>(record + 0x1Cu));
        store<float>(sp + 0x08u, load<float>(record + 0x20u));
        store<float>(sp + 0x0Cu, 1.0f);
        if (Common_TestSixPlanes(gptr<float>(state + 0x470u), gptr<float>(sp), ::ga2::floatFromBits(0x40E245A1u)) == 0)
        {
            Common_QueueTreeOfWord30_C00090(self);
            return;
        }
    }
#endif

    const float dx = load<float>(record + 0x24u) * dt;
    const float dy = load<float>(record + 0x28u) * dt;
    const float dz = load<float>(record + 0x2Cu) * dt;
    const float x0 = load<float>(record + 0x18u);
    const float y0 = load<float>(record + 0x1Cu);
    const float z0 = load<float>(record + 0x20u);
    const float x1 = x0 + dx;
    const float y1 = y0 + dy;
    const float z1 = z0 + dz;
    store<float>(record + 0x0Cu, x0);
    store<float>(record + 0x10u, y0);
    store<float>(record + 0x14u, z0);
    store<float>(record + 0x18u, x1);
    store<float>(record + 0x1Cu, y1);
    store<float>(record + 0x20u, z1);
    store<float>(sp + 0x10u, dx);
    store<float>(sp + 0x14u, dy);
    store<float>(sp + 0x18u, dz);
    store<float>(sp + 0x20u, x1);
    store<float>(sp + 0x24u, y1);
    store<float>(sp + 0x28u, z1);
    store<float>(sp + 0x2Cu, 1.0f);
    const uint32_t model = load<uint32_t>(record + 0x04u);
    if (model != 0u)
    {
        ::ga2::store128(model + 0x40u, ::ga2::load128(sp + 0x20u));
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(record + 0x04u)));
    }

    const uint32_t probeState = load<uint32_t>(kData_Ptr_Game_t200);
    const uint32_t source = sp + 0x30u;
    const uint32_t slots = load<uint32_t>(record + 0x08u) + 8u;
    store<uint32_t>(sp + 0x50u, load<uint32_t>(slots + 0x0Cu));
    store<uint32_t>(sp + 0x54u, load<uint32_t>(load<uint32_t>(record + 0x34u) + 0x168u));
    store<uint32_t>(sp + 0x58u, load<uint32_t>(slots + 0x1Cu));
    store<uint32_t>(sp + 0x5Cu, 0u);
    store<uint32_t>(sp + 0x60u, 0u);
    store<uint32_t>(sp + 0x64u, 0u);
    store<uint32_t>(sp + 0x68u, 0u);
    store<uint32_t>(sp + 0x6Cu, 0u);
    store<uint32_t>(sp + 0x70u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x74u, 0u);
#endif
    store<float>(source + 0x00u, load<float>(record + 0x0Cu));
    store<float>(source + 0x04u, load<float>(record + 0x10u));
    store<float>(source + 0x08u, load<float>(record + 0x14u));
    store<float>(source + 0x0Cu, 1.0f);
#if GA2_FAMILY_IS(A)
    // The original reuses f2 (the new X position) for all three probe coordinates.
    const float endX = load<float>(record + 0x18u);
    store<float>(source + 0x10u, endX);
    store<float>(source + 0x14u, endX);
    store<float>(source + 0x18u, endX);
#else
    store<float>(source + 0x10u, load<float>(record + 0x18u));
    store<float>(source + 0x14u, load<float>(record + 0x1Cu));
    store<float>(source + 0x18u, load<float>(record + 0x20u));
#endif
    store<float>(source + 0x1Cu, 1.0f);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(sp + 0x68u, 1u);
#endif

    uint32_t hit = 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (load<uint32_t>(probeState + 0x54Cu) == 0u)
        hit = Game_ProbeSlotAndQueue_C06807(gptr<void>(probeState), gptr<void>(source));
    else
        hit = Game_FindSlotHitByProbe_C06806(gptr<void>(probeState), gptr<void>(source));
#else
    Game_ProbeThenIntersect_C01693(gptr<void>(probeState), gptr<void>(source));
    hit = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2]));
#endif
    if (hit == 0u)
    {
        timerStep();
        return;
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t transferState = load<uint32_t>(kData_Ptr_Game_t200);
    if (load<uint32_t>(transferState + 0x54Cu) != 0u)
    {
        const uint32_t request = sp + 0x90u;
        store<uint32_t>(request + 0x00u, load<uint32_t>(hit + 0x168u));
        store<uint32_t>(request + 0x04u, load<uint32_t>(sp + 0x50u));
        store<uint32_t>(request + 0x08u, load<uint32_t>(sp + 0x54u));
        store<uint32_t>(request + 0x0Cu, load<uint32_t>(sp + 0x58u));
        store<uint32_t>(request + 0x10u, 0u);
        Game_StepUnitEntry_C06808(gptr<void>(transferState), gptr<int32_t>(request));
    }
#else
    {
        const uint32_t transferState = load<uint32_t>(kData_Ptr_Game_t200);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t guardedKind = 0xAu;
#else
        constexpr uint32_t guardedKind = 0x14u;
#endif
        if (load<uint32_t>(hit + 0x16Cu) != guardedKind)
        {
            const uint32_t request = sp + 0xA0u;
            store<uint32_t>(request + 0x00u, load<uint32_t>(hit + 0x168u));
            store<uint32_t>(request + 0x04u, load<uint32_t>(sp + 0x50u));
            store<uint32_t>(request + 0x08u, load<uint32_t>(sp + 0x54u));
            store<uint32_t>(request + 0x0Cu, load<uint32_t>(sp + 0x58u));
            store<uint32_t>(request + 0x10u, 0u);
            Game_TransferSlotAmount_C01654(gptr<void>(transferState), gptr<void>(request));
        }
    }
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t centerOffset = 0x180u;
    constexpr uint32_t centerScratch = 0xB0u;
    constexpr int64_t modelIndex = 12;
#else
    constexpr uint32_t centerOffset = 0x190u;
    constexpr uint32_t centerScratch = 0xC0u;
    constexpr int64_t modelIndex = 11;
#endif
    const uint32_t point = sp + centerScratch;
    (void)Libc_memset(gptr<void>(point), 0, 0x10u);
    store<float>(point + 0x00u, load<float>(record + 0x18u));
    store<float>(point + 0x04u, load<float>(record + 0x1Cu));
    store<float>(point + 0x08u, load<float>(record + 0x20u));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const float radius0 = Game_GetFloatByRange168(gptr<void>(hit));
    const float radius1 = Game_GetFloatByRange168(gptr<void>(hit));
#else
    const float radius0 = Game_GetFloatByState16C(gptr<void>(hit));
    const float radius1 = Game_GetFloatByState16C(gptr<void>(hit));
#endif
    const float radius = radius0 * radius1;
    const uint32_t center = hit + centerOffset;
    auto delta = vu::sub<vu::XYZ>(vu::reg(4u), vu::lqc2(point), vu::lqc2(center));
    auto square = vu::mul<vu::XYZ>(vu::reg(5u), delta, delta);
    square = vu::add<vu::X>(square, square, vu::bc<1>(square));
    square = vu::add<vu::X>(square, square, vu::bc<2>(square));
    vu::set(4u, delta);
    vu::set(5u, square);
    if (vu::lane<vu::x>(square) < radius)
    {
        auto ray = vu::sub<vu::XYZW>(vu::reg(4u), vu::lqc2(center), vu::lqc2(point));
        auto raySquare = vu::mul<vu::XYZ>(vu::reg(5u), ray, ray);
        raySquare = vu::add<vu::X>(raySquare, raySquare, vu::bc<1>(raySquare));
        raySquare = vu::add<vu::X>(raySquare, raySquare, vu::bc<2>(raySquare));
        vu::set(4u, ray);
        vu::set(5u, raySquare);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(raySquare)));
        auto length = vu::addq<vu::X>(vu::reg(5u), vu::reg(0u), vu::q());
        const float reciprocal = vu::div(vu::lane<vu::w>(vu::reg(0u)), vu::lane<vu::x>(length));
        vu::setQ(reciprocal);
        const auto zero6 = vu::sub<vu::XYZW>(vu::reg(6u), vu::reg(0u), vu::reg(0u));
        auto normalized = vu::mulq<vu::XYZ>(zero6, ray, reciprocal);
        vu::set(5u, length);
        vu::set(6u, normalized);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const float contactRadius = Game_GetFloatByRange168(gptr<void>(hit));
#else
        const float contactRadius = Game_GetFloatByState16C(gptr<void>(hit));
#endif
        auto offset = vu::mul<vu::XYZW>(vu::reg(4u), normalized, _mm_set1_ps(-contactRadius));
        vu::set(4u, offset);
        const auto centerVector = vu::lqc2(center);
        vu::set(5u, centerVector);
        auto contact = vu::add<vu::XYZW>(vu::reg(4u), offset, vu::reg(5u));
        vu::set(4u, contact);
        vu::sqc2(point, contact);
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (load<uint32_t>(record + 0x04u) != 0u)
        (void)Game_CreateIndexedModelTask_C02445(gptr<void>(point), modelIndex);
    else
        (void)Game_CreateModelAtQuad_C07006(gptr<void>(point));
#else
    if (load<uint32_t>(record + 0x04u) != 0u)
        (void)Game_CreateIndexedModelTask_C02445(gptr<void>(point), modelIndex);
    else
        (void)Game_CreateScaledVoiceEffect_C02441(gptr<float>(point));
#endif
    Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS
