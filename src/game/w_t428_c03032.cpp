#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

#if GA2_FAMILY_IS(A)
constexpr uint32_t frameSize = 0xf0u, resultOffset = 0x90u, directionOffset = 0xa0u;
constexpr uint32_t centerOffset = 0x180u, scaleOffset = 0x7ecu;
constexpr int64_t modelIndex = 0xcu;
#else
constexpr uint32_t frameSize = 0x100u, resultOffset = 0xa0u, directionOffset = 0xb0u;
constexpr uint32_t centerOffset = 0x190u;
constexpr int64_t modelIndex = 0xbu;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t scaleOffset = 0x964u, excludedState = 0x14u;
#else
constexpr uint32_t scaleOffset = 0x85cu, excludedState = 0xau;
#endif
#endif

void buildProbe3032(uint32_t object, uint32_t sp)
{
    const uint32_t matrix = load<uint32_t>(object + 0x88u);
    const uint32_t record = load<uint32_t>(object + 0x64u) + 8u;
    const float x = load<float>(matrix + 0x30u);
    store<float>(object + 0x68u, x);
    const float y = load<float>(matrix + 0x34u);
    store<float>(object + 0x6cu, y);
    const float z = load<float>(matrix + 0x38u);
    store<uint32_t>(sp, 0u);
    store<float>(object + 0x70u, z);
    store<uint32_t>(sp + 4u, 0u);
    store<float>(sp + 8u, 1.0f);
    store<uint32_t>(sp + 0xcu, 0u);
    t35vu::multiplyRows(sp, matrix, sp, 1u);
    const float scale = load<float>(record + 4u);
    const auto factor = t35vu::mfc1Qmtc2(25u, scale);
    const auto axis = vu::mul<vu::XYZ>(vu::lqc2(sp), vu::lqc2(sp), vu::bc<0>(factor));
    vu::set(4, axis);
    vu::set(5, factor);
    vu::sqc2(sp, axis);

    const float startX = load<float>(object + 0x68u);
    const float startY = load<float>(object + 0x6cu);
    const float startZ = load<float>(object + 0x70u);
    const float endX = load<float>(sp) + startX;
    const float endY = load<float>(sp + 4u) + startY;
    const uint32_t enabled = load<uint32_t>(object + 0x8cu);
    const float endZ = load<float>(sp + 8u) + startZ;
    store<float>(sp + 0x10u, startX);
    store<float>(sp + 0x14u, startY);
    store<float>(sp + 0x18u, startZ);
    store<float>(sp + 0x20u, endX);
    store<float>(sp + 0x24u, endY);
    store<float>(sp + 0x28u, endZ);
    store<float>(sp + 0x2cu, 1.0f);
    store<uint32_t>(sp + 0x40u, 2u);
    store<float>(object + 0x74u, endX);
    store<float>(object + 0x78u, endY);
    store<float>(object + 0x7cu, endZ);
#if !GA2_FAMILY_IS(A)
    store<uint32_t>(sp + 0x48u, 1u);
#endif
    store<uint32_t>(sp + 0x30u, 0u);
    store<uint32_t>(sp + 0x34u, 0u);
    store<uint32_t>(sp + 0x38u, 0u);
    store<uint32_t>(sp + 0x3cu, 0u);
#if GA2_FAMILY_IS(A)
    store<uint32_t>(sp + 0x48u, 0u);
    store<uint32_t>(sp + 0x4cu, 0u);
#elif GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x50u, 0u);
    store<uint32_t>(sp + 0x54u, 0u);
#else
    store<uint32_t>(sp + 0x4cu, 0u);
    store<uint32_t>(sp + 0x50u, 0u);
#endif
    store<uint32_t>(sp + 0x44u, 0u);
    store<float>(sp + 0x1cu, 1.0f);
    if (enabled) {
        store<uint32_t>(sp + 0x30u, load<uint32_t>(record + 0xcu));
        store<uint32_t>(sp + 0x38u, load<uint32_t>(record + 0x18u));
    }
    const uint32_t owner = load<uint32_t>(object + 0x80u);
    const uint32_t index = load<uint32_t>(owner + 0x168u);
    store<uint32_t>(sp + 0x3cu, 0u);
    store<uint32_t>(sp + 0x34u, index);
}

uint32_t probe3032(uint32_t sp)
{
    const gptr<void> game(load<uint32_t>(kData_GamePtr_2cca6c));
    const gptr<void> request(sp + 0x10u);
#if GA2_FAMILY_IS(A)
    if (load<uint32_t>(game.addr + 0x54cu))
        return Game_FindSlotHitByProbe_C06806(game, request);
    return Game_ProbeSlotAndQueue_C06807(game, request);
#else
    Game_ProbeThenIntersect_C01693(game, request);
    return static_cast<uint32_t>(w114::reg(2u));
#endif
}

void transfer3032(uint32_t object, uint32_t sp, uint32_t hit)
{
    if (load<uint32_t>(object + 0x8cu)) {
        const gptr<void> game(load<uint32_t>(kData_GamePtr_2cca6c));
#if GA2_FAMILY_IS(A)
        const uint32_t request = sp + 0x70u;
        if (load<uint32_t>(game.addr + 0x54cu)) {
#else
        const uint32_t request = sp + 0x80u;
        if (load<uint32_t>(hit + 0x16cu) != excludedState) {
#if GA2_DISC_IS(EIGOU_1)
            for (uint32_t offset = 0; offset <= 0x10u; offset += 4u)
                store<uint32_t>(request + offset, 0u);
#endif
#endif
            store<uint32_t>(request, load<uint32_t>(hit + 0x168u));
            store<uint32_t>(request + 4u, load<uint32_t>(sp + 0x30u));
            store<uint32_t>(request + 8u, load<uint32_t>(sp + 0x34u));
            store<uint32_t>(request + 0xcu, load<uint32_t>(sp + 0x38u));
            store<uint32_t>(request + 0x10u, 0u);
#if GA2_FAMILY_IS(A)
            Game_StepUnitEntry_C06808(game, gptr<int32_t>(request));
#else
            Game_TransferSlotAmount_C01654(game, gptr<void>(request));
#endif
        }
    }
    store<uint32_t>(object + 0x8cu, 0u);
}

void intersect3032(uint32_t object, uint32_t sp, uint32_t hit)
{
#if GA2_FAMILY_IS(A)
    const float radius = Game_GetFloatByRange168(gptr<void>(hit));
#else
    const float radius = Game_GetFloatByState16C(gptr<void>(hit));
#endif
    const float scaledRadius = radius * load<float>(hit + scaleOffset);
    const uint32_t direction = sp + directionOffset;
    const auto start = vu::lqc2(sp + 0x10u);
    const auto delta = vu::sub<vu::XYZW>(vu::reg(4), vu::lqc2(sp + 0x20u), start);
    vu::sqc2(direction, delta);
    auto length = t35vu::squaredLength(start, delta);
    auto normal = vu::reg(6);
    t35vu::normalise(delta, length, normal);
    vu::set(4, delta);
    vu::set(5, length);
    vu::set(6, normal);
    vu::sqc2(direction, normal);

    const gptr<void> result(sp + resultOffset);
    if (!Common_RaySphereNearIntersection_C00070(scaledRadius, result,
            gptr<const void>(hit + centerOffset), gptr<const void>(sp + 0x10u), gptr<void>(direction)))
        return;
    store<float>(object + 0x74u, load<float>(result.addr));
    store<float>(object + 0x78u, load<float>(result.addr + 4u));
    store<float>(object + 0x7cu, load<float>(result.addr + 8u));
    const uint32_t handle = load<uint32_t>(object + 0x90u);
    uint32_t existing = 0;
    if (handle != load<uint32_t>(kData_Word_SlgFrame_t198)) {
        uint32_t table = load<uint32_t>(kData_Word_C00090_HandleTable_t131);
        if (!table) {
            table = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(kData_Word_C00090_HandleTable_t131, table);
        }
        existing = HandleTable_GetValue(gptr<void>(table), load<uint32_t>(object + 0x90u));
    }
    if (existing) {
        Game_CopyQuadwordToMember70_C02448(gptr<void>(existing), result);
    } else {
        const auto created = Game_CreateIndexedModelTask_C02445(result, modelIndex);
        store<uint32_t>(object + 0x90u, load<uint32_t>(created.addr + 0x30u));
    }
}
}

// orig zettai 0x1c58f0, mugen-1 0x1c9fa8, mugen-2 0x1c7390, eigou-1 0x1d15f8, eigou-2 0x1cab40; cluster C03032
// Project the matrix axis, probe slots, update the intersection and count down the timer.
void C03032(float dt, gptr<void> object)
{
    ::ga2::GuestFrame frame(frameSize);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, frameSize - 0x40u + 8u * i, 16u + i);
    w114::save(frame, frameSize - 0x10u, 31u);
    auto &f20 = ::ga2::g_env.ctx->f[20];
    store<float>(sp + frameSize - 8u, f20);
    f20 = dt;

    buildProbe3032(object.addr, sp);
    const uint32_t hit = probe3032(sp);
    if (hit) {
        transfer3032(object.addr, sp, hit);
        intersect3032(object.addr, sp, hit);
    }
    float remaining = load<float>(object.addr + 0x84u);
    if (remaining <= 0.0f) {
        Common_QueueTreeOfWord30_C00090(object);
        remaining = load<float>(object.addr + 0x84u);
    }
    const float next = remaining - f20;
    f20 = load<float>(sp + frameSize - 8u);
    store<float>(object.addr + 0x84u, next);
}
GA2_END_DISC_NS
