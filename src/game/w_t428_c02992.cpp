// C02992: advance a unit model, test a slot probe, and queue its collision update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"



GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace {
struct SaveF20_2992 {
    float value;
    explicit SaveF20_2992(uint32_t slot) : value(::ga2::g_env.ctx->f[20])
    {
        store<float>(slot, value);
    }
    ~SaveF20_2992() { ::ga2::g_env.ctx->f[20] = value; }
};

uint32_t game2992() { return load<uint32_t>(kData_GamePtr_2cca6c); }

#if GA2_FAMILY_IS(A)
constexpr uint32_t kFrame2992 = 0x100u;
#else
constexpr uint32_t kFrame2992 = 0x110u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kObjectStateOffset2992 = 0x4f0u;
#else
constexpr uint32_t kObjectStateOffset2992 = 0x450u;
#endif
#endif

void moveModel2992(uint32_t self, uint32_t sp, float dt)
{
    const float dx = load<float>(self + 0x80u) * dt;
    const float dy = load<float>(self + 0x84u) * dt;
    const float dz = load<float>(self + 0x88u) * dt;
    const float x = load<float>(self + 0x74u);
    const float y = load<float>(self + 0x78u);
    const float z = load<float>(self + 0x7cu);
    const uint32_t record = load<uint32_t>(self + 0x64u) + 8u;
    const float nextX = x + dx, nextY = y + dy, nextZ = z + dz;
#if !GA2_FAMILY_IS(A)
    ::ga2::g_env.ctx->f[20] = 1.0f;
    store<uint32_t>(sp + 0x58u, 1u);
    store<uint32_t>(sp + 0x60u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x64u, 0u);
#endif
#else
    store<uint32_t>(sp + 0x58u, 0u);
#endif
    store<uint32_t>(sp + 0x40u, 0u);
    store<uint32_t>(sp + 0x44u, 0u);
    store<uint32_t>(sp + 0x48u, 0u);
    store<uint32_t>(sp + 0x5cu, 0u);
    store<uint32_t>(sp + 0x54u, 0u);
    const uint32_t amount = load<uint32_t>(record);
#if GA2_FAMILY_IS(A)
    store<float>(self + 0x78u, nextY);
    store<float>(self + 0x7cu, nextZ);
#endif
    store<float>(sp + 0x20u, x);
    store<float>(sp + 0x24u, y);
    store<float>(sp + 0x28u, z);
#if GA2_FAMILY_IS(A)
    // The listing stores f3 (new x) in all three endpoint lanes.
    store<float>(sp + 0x30u, nextX);
    store<float>(sp + 0x34u, nextX);
    store<float>(sp + 0x38u, nextX);
#else
    store<float>(sp + 0x30u, nextX);
    store<float>(sp + 0x34u, nextY);
    store<float>(sp + 0x38u, nextZ);
#endif
    store<float>(sp + 0x3cu, 1.0f);
    store<float>(self + 0x68u, x);
    store<float>(self + 0x6cu, y);
    store<float>(self + 0x70u, z);
    store<float>(sp + 0x10u, dx);
    store<float>(sp + 0x14u, dy);
    store<float>(sp + 0x18u, dz);
    store<float>(self + 0x74u, nextX);
#if !GA2_FAMILY_IS(A)
    store<float>(self + 0x78u, nextY);
    store<float>(self + 0x7cu, nextZ);
#endif
    store<uint32_t>(sp + 0x4cu, 0u);
    store<float>(sp + 0x2cu, 1.0f);
    store<uint32_t>(sp + 0x40u, amount);
    store<uint32_t>(sp + 0x50u, 0u);
    const uint32_t owner = load<uint32_t>(self + 0x90u);
    store<uint32_t>(sp + 0x44u, load<uint32_t>(owner + 0x168u));
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x48u, load<uint32_t>(record + 0x1cu));
#endif
}

void addProbeAge2992(uint32_t self, uint32_t sp)
{
    const float dx = load<float>(sp + 0x10u);
    const float dy = load<float>(sp + 0x14u);
    const float dz = load<float>(sp + 0x18u);
    const float distance = vu::sqrt(dx * dx + dy * dy + dz * dz);
    const float age = load<float>(self + 0x8cu) + distance;
    store<float>(self + 0x8cu, age);
    const uint32_t model = load<uint32_t>(self + 0x64u);
    if (load<float>(model + 0x18u) <= age)
        Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}

void transferOnHit2992(uint32_t game, uint32_t hit, uint32_t sp)
{
#if GA2_FAMILY_IS(A)
    if (load<uint32_t>(game + 0x54cu) != 0u) {
        const uint32_t out = sp + 0x80u;
        store<uint32_t>(out, load<uint32_t>(hit + 0x168u));
        store<uint32_t>(out + 4u, load<uint32_t>(sp + 0x40u));
        store<uint32_t>(out + 8u, load<uint32_t>(sp + 0x44u));
        store<uint32_t>(out + 0x10u, 0u);
        Game_StepUnitEntry_C06808(gptr<void>(game), gptr<int32_t>(out));
    }
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state = 0x14u;
#else
    constexpr uint32_t state = 0x0au;
#endif
    if (load<uint32_t>(hit + 0x16cu) != state) {
        const uint32_t out = sp + 0x90u;
        store<uint32_t>(out, load<uint32_t>(hit + 0x168u));
        store<uint32_t>(out + 4u, load<uint32_t>(sp + 0x40u));
        store<uint32_t>(out + 8u, load<uint32_t>(sp + 0x44u));
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(out + 0x0cu, load<uint32_t>(sp + 0x48u));
#endif
        store<uint32_t>(out + 0x10u, 0u);
        Game_TransferSlotAmount_C01654(gptr<void>(game), gptr<void>(out));
    }
#endif
}

}

// orig zettai 0x1c0da0, mugen-1 0x1c53c8, mugen-2 0x1c2840, eigou-1 0x1cc968, eigou-2 0x1c5f60; cluster C02992
// Advance the model, make the per-disc probe request, and apply the hit or range-expiry path.
void C02992(float dt, gptr<void> object)
{
    ::ga2::GuestFrame frame(kFrame2992);
    const uint32_t sp = frame.addr(), self = object.addr;
#if GA2_FAMILY_IS(A)
    w114::save(frame, 0xc0u, 16u); w114::save(frame, 0xc8u, 17u);
    w114::save(frame, 0xd0u, 18u); w114::save(frame, 0xd8u, 19u);
    w114::save(frame, 0xe0u, 20u); w114::save(frame, 0xe8u, 31u);
#else
    w114::save(frame, 0xd0u, 16u); w114::save(frame, 0xd8u, 17u);
    w114::save(frame, 0xe0u, 18u); w114::save(frame, 0xe8u, 19u);
    w114::save(frame, 0xf0u, 20u); w114::save(frame, 0xf8u, 31u);
#endif
    SaveF20_2992 savedF20(sp + kFrame2992 - 0x10u);
    const uint32_t game = game2992();
    ::ga2::g_env.ctx->f[20] = dt;

#if GA2_FAMILY_IS(A)
    if (Game_GetWord448(gptr<void>(game)) != 0u) {
        const uint32_t check = sp + 0x00u;
        store<float>(check, load<float>(self + 0x74u));
        store<float>(check + 4u, load<float>(self + 0x78u));
        store<float>(check + 8u, load<float>(self + 0x7cu));
        store<float>(check + 0x0cu, 1.0f);
        if (!Common_TestSixPlanes(gptr<float>(game + 0x460u), gptr<float>(check), ::ga2::floatFromBits(0x40e245a1u))) {
            Common_QueueTreeOfWord30_C00090(object);
            return;
        }
    }
#else
    if (load<uint32_t>(game + kObjectStateOffset2992) != 0u) {
        const uint32_t check = sp + 0x00u;
        store<float>(check, load<float>(self + 0x74u));
        store<float>(check + 4u, load<float>(self + 0x78u));
        store<float>(check + 8u, load<float>(self + 0x7cu));
        store<float>(check + 0x0cu, 1.0f);
        constexpr uint32_t planes = GA2_DISC_IS(EIGOU_1) ? 0x510u : 0x470u;
        if (!Common_TestSixPlanes(gptr<float>(game + planes), gptr<float>(check), ::ga2::floatFromBits(0x40e245a1u))) {
            Common_QueueTreeOfWord30_C00090(object);
            return;
        }
    }
#endif

    moveModel2992(self, sp, dt);
    const uint32_t probe = sp + 0x20u;
#if GA2_FAMILY_IS(A)
    uint32_t hit;
    if (load<uint32_t>(game + 0x54cu) != 0u)
        hit = Game_FindSlotHitByProbe_C06806(gptr<void>(game), gptr<void>(probe));
    else
        hit = Game_ProbeSlotAndQueue_C06807(gptr<void>(game), gptr<void>(probe));
#else
    Game_ProbeThenIntersect_C01693(gptr<void>(game), gptr<void>(probe));
    uint32_t hit = static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
#endif
    if (hit == 0u) {
        addProbeAge2992(self, sp);
        return;
    }

    transferOnHit2992(game2992(), hit, sp);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t point = 0xa0u, output = 0xa0u, scratch = 0xb0u;
#else
    constexpr uint32_t point = 0xb0u, output = 0xb0u, scratch = 0xc0u;
#endif
    (void)Libc_memset(gptr<void>(sp + point), 0, 0x10u);
    store<float>(sp + point, load<float>(self + 0x74u));
    store<float>(sp + point + 4u, load<float>(self + 0x78u));
    store<float>(sp + point + 8u, load<float>(self + 0x7cu));
#if GA2_FAMILY_IS(A)
    const uint32_t center = hit + 0x180u;
#else
    const uint32_t center = hit + 0x190u;
    store<float>(sp + point + 0xcu, 1.0f);
#endif
    const float radiusA =
#if GA2_FAMILY_IS(A)
        Game_GetFloatByRange168(gptr<void>(hit));
#else
        Game_GetFloatByState16C(gptr<void>(hit));
#endif
    ::ga2::g_env.ctx->f[20] = radiusA;
    const float radiusB =
#if GA2_FAMILY_IS(A)
        Game_GetFloatByRange168(gptr<void>(hit));
#else
        Game_GetFloatByState16C(gptr<void>(hit));
#endif
    ::ga2::g_env.ctx->f[20] = radiusA * radiusB;
    auto pointV = vu::lqc2(sp + point);
    auto hitV = vu::lqc2(center);
    auto diff = vu::sub<vu::XYZ>(hitV, pointV, hitV);
    auto length = t35vu::squaredLength(diff, diff);
    vu::set(4, pointV);
    vu::set(5, length);
    ::ga2::g_env.ctx->r[25] = vu::qmfc2(length);
    if (vu::lane<vu::x>(length) < ::ga2::g_env.ctx->f[20]) {
        diff = vu::sub<vu::XYZW>(vu::reg(4), hitV, pointV);
        vu::sqc2(sp + scratch, diff);
        length = t35vu::squaredLength(pointV, diff);
        vu::set(4, diff); vu::set(5, length);
        auto normal = vu::reg(6);
        normal = t35vu::normalise(diff, length, normal);
        vu::set(4, diff); vu::set(5, length); vu::set(6, normal);
        vu::sqc2(sp + scratch, normal);
        const float radius =
#if GA2_FAMILY_IS(A)
            Game_GetFloatByRange168(gptr<void>(hit));
#else
            Game_GetFloatByState16C(gptr<void>(hit));
#endif
        const auto factor = t35vu::mfc1Qmtc2(25u, -radius);
        vu::set(5, factor);
        auto scaled = vu::mul<vu::XYZW>(vu::reg(4), vu::lqc2(sp + scratch), vu::bc<0>(factor));
        vu::set(4, scaled); vu::sqc2(sp + point, scaled);
        hitV = vu::lqc2(center);
        vu::set(5, hitV);
        pointV = vu::add<vu::XYZW>(vu::reg(4), vu::lqc2(sp + point), hitV);
        vu::set(4, pointV); vu::sqc2(sp + point, pointV);
    }
#if GA2_FAMILY_IS(A)
    (void)Game_CreateModelAtQuad_C07006(gptr<void>(sp + output));
#else
    (void)Game_CreateScaledVoiceEffect_C02441(gptr<float>(sp + output));
#endif
    Common_QueueTreeOfWord30_C00090(object);
}

GA2_END_DISC_NS
