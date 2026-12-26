// C02999: probe the translated model position and update its effect when the probe hits.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t427.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

}

// orig zettai 0x1c1780, mugen-1 0x1c5d88, mugen-2 0x1c3220, eigou-1 0x1cd350, eigou-2 0x1c6920; cluster C02999
// Transform the probe direction by the model matrix, test it, and update its effect.
// UNVERIFIED: transfer and new-model allocation still lack synthetic coverage.
void C02999(gptr<void> self, float dt)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    ::ga2::GuestFrame frame(0x100u);
    w114::save(frame, 0xC0u, w114::kS0);
    w114::save(frame, 0xC8u, w114::kS1);
    w114::save(frame, 0xD0u, w114::kS2);
    w114::save(frame, 0xD8u, w114::kS3);
    w114::save(frame, 0xE0u, w114::kS4);
    w114::save(frame, 0xE8u, w114::kS5);
    w114::save(frame, 0xF0u, w114::kRa);
    constexpr uint32_t f20Slot = 0xF8u;
#else
    ::ga2::GuestFrame frame(0xF0u);
    w114::save(frame, 0xB0u, w114::kS0);
    w114::save(frame, 0xB8u, w114::kS1);
    w114::save(frame, 0xC0u, w114::kS2);
    w114::save(frame, 0xC8u, w114::kS3);
    w114::save(frame, 0xD0u, w114::kS4);
    w114::save(frame, 0xD8u, w114::kS5);
    w114::save(frame, 0xE0u, w114::kRa);
    constexpr uint32_t f20Slot = 0xE8u;
#endif
    const uint32_t sp = frame.addr();
    auto *ctx = ::ga2::g_env.ctx;
    store<float>(sp + f20Slot, ctx->f[20]);
    struct RestoreF20
    {
        float value;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = value; }
    } restore{ctx->f[20]};
    ctx->f[20] = dt;

    const uint32_t s = self.addr;
    const uint32_t matrix = load<uint32_t>(s + 0x88u);
    const uint32_t params = load<uint32_t>(s + 0x64u);

    // The listing copies the matrix translation before transforming [0, 0, 1, 0].
    store<uint32_t>(s + 0x68u, load<uint32_t>(matrix + 0x30u));
    store<uint32_t>(s + 0x6Cu, load<uint32_t>(matrix + 0x34u));
    store<uint32_t>(s + 0x70u, load<uint32_t>(matrix + 0x38u));
    store<float>(sp + 0x00u, 0.0f);
    store<float>(sp + 0x04u, 0.0f);
    store<float>(sp + 0x08u, 1.0f);
    store<float>(sp + 0x0Cu, 0.0f);
    t35vu::multiplyRows(sp, matrix, sp, 1u);

    const auto scale = t35vu::mfc1Qmtc2(25u, load<float>(params + 0x14u));
    auto direction = vu::lqc2(sp);
    direction = vu::mul<vu::XYZ>(direction, direction, vu::bc<0>(scale));
    vu::set(4u, direction);
    vu::set(5u, scale);
    vu::sqc2(sp, direction);

    const float x = load<float>(sp + 0x00u) + load<float>(s + 0x68u);
    const float y = load<float>(sp + 0x04u) + load<float>(s + 0x6Cu);
    const float z = load<float>(sp + 0x08u) + load<float>(s + 0x70u);
    store<float>(s + 0x74u, x);
    store<float>(s + 0x78u, y);
    store<float>(s + 0x7Cu, z);

    // The probe record starts with the prior point and the newly translated point.
    store<float>(sp + 0x10u, load<float>(s + 0x68u));
    store<float>(sp + 0x14u, load<float>(s + 0x6Cu));
    store<float>(sp + 0x18u, load<float>(s + 0x70u));
    store<float>(sp + 0x1Cu, 1.0f);
    store<float>(sp + 0x20u, x);
    store<float>(sp + 0x24u, y);
    store<float>(sp + 0x28u, z);
    store<float>(sp + 0x2Cu, 1.0f);
    store<uint32_t>(sp + 0x30u, 0u);
    store<uint32_t>(sp + 0x34u, 0u);
    store<uint32_t>(sp + 0x38u, 0u);
    store<uint32_t>(sp + 0x3Cu, 0u);
    store<uint32_t>(sp + 0x40u, 2u);
    store<uint32_t>(sp + 0x44u, 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    store<uint32_t>(sp + 0x48u, 1u);
    store<uint32_t>(sp + 0x4Cu, 0u);
    store<uint32_t>(sp + 0x50u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x54u, 0u);
#endif
#else
    store<uint32_t>(sp + 0x48u, 0u);
    store<uint32_t>(sp + 0x4Cu, 0u);
#endif
    if (load<uint32_t>(s + 0x8Cu) != 0u)
    {
        store<uint32_t>(sp + 0x30u, load<uint32_t>(params + 0x08u));
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp + 0x38u, load<uint32_t>(params + 0x20u));
#endif
    }
    const uint32_t owner = load<uint32_t>(s + 0x80u);
    store<uint32_t>(sp + 0x34u, load<uint32_t>(owner + 0x168u));

    const uint32_t game = load<uint32_t>(kData_Ptr_Game_t200);
    const uint32_t probe = sp + 0x10u;
    uint32_t hit = 0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (load<uint32_t>(game + 0x54Cu) == 0u)
        hit = Game_ProbeSlotAndQueue_C06807(gptr<void>(game), gptr<void>(probe));
    else
        hit = Game_FindSlotHitByProbe_C06806(gptr<void>(game), gptr<void>(probe));
#else
    Game_ProbeThenIntersect_C01693(gptr<void>(game), gptr<void>(probe));
    hit = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2]));
#endif

    if (hit != 0u)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        if (load<uint32_t>(s + 0x8Cu) != 0u)
        {
            const uint32_t currentGame = load<uint32_t>(kData_Ptr_Game_t200);
            if (load<uint32_t>(currentGame + 0x54Cu) != 0u)
            {
                const uint32_t transfer = sp + 0x70u;
                store<uint32_t>(transfer + 0x00u, load<uint32_t>(hit + 0x168u));
                store<uint32_t>(transfer + 0x04u, load<uint32_t>(sp + 0x30u));
                store<uint32_t>(transfer + 0x08u, load<uint32_t>(sp + 0x34u));
                store<uint32_t>(transfer + 0x10u, 0u);
                Game_StepUnitEntry_C06808(gptr<void>(currentGame), gptr<int32_t>(transfer));
            }
        }
#else
        if (load<uint32_t>(s + 0x8Cu) != 0u)
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t transferKind = 0xAu;
#else
            constexpr uint32_t transferKind = 0x14u;
#endif
            if (load<uint32_t>(hit + 0x16Cu) != transferKind)
            {
                const uint32_t transfer = sp + 0x80u;
                store<uint32_t>(transfer + 0x00u, load<uint32_t>(hit + 0x168u));
                store<uint32_t>(transfer + 0x04u, load<uint32_t>(sp + 0x30u));
                store<uint32_t>(transfer + 0x08u, load<uint32_t>(sp + 0x34u));
                store<uint32_t>(transfer + 0x10u, 0u);
#if GA2_DISC_IS(EIGOU_1)
                store<uint32_t>(transfer + 0x0Cu, load<uint32_t>(sp + 0x38u));
#endif
                Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_Game_t200)), gptr<void>(transfer));
            }
        }
#endif
        store<uint32_t>(s + 0x8Cu, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const float radius = Game_GetFloatByRange168(gptr<void>(hit)) * load<float>(hit + 0x7ECu);
        constexpr uint32_t centerOffset = 0x180u;
        constexpr uint32_t directionOffset = 0xA0u;
        constexpr uint32_t resultOffset = 0x90u;
#else
        const float range = Game_GetFloatByState16C(gptr<void>(hit));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t targetRadiusOffset = 0x85Cu;
#else
        constexpr uint32_t targetRadiusOffset = 0x964u;
#endif
        const float radius = range * load<float>(hit + targetRadiusOffset);
        constexpr uint32_t centerOffset = 0x190u;
        constexpr uint32_t directionOffset = 0xB0u;
        constexpr uint32_t resultOffset = 0xA0u;
#endif
        const uint32_t differenceAddress = sp + directionOffset;
        auto difference = vu::sub<vu::XYZW>(vu::lqc2(sp + 0x20u), vu::lqc2(sp + 0x20u), vu::lqc2(sp + 0x10u));
        vu::set(4u, difference);
        vu::set(5u, vu::lqc2(sp + 0x10u));
        vu::sqc2(differenceAddress, difference);
        auto vector = vu::lqc2(differenceAddress);
        auto square = vu::mul<vu::XYZ>(vu::reg(5u), vector, vector);
        square = vu::add<vu::X>(square, square, vu::bc<1>(square));
        square = vu::add<vu::X>(square, square, vu::bc<2>(square));
        vu::set(4u, vector);
        vu::set(5u, square);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(square)));
        auto root = vu::addq<vu::X>(vu::reg(5u), vu::reg(0u), vu::q());
        const float reciprocal = vu::div(vu::lane<vu::w>(vu::reg(0u)), vu::lane<vu::x>(root));
        vu::setQ(reciprocal);
        auto normalized = vu::sub<vu::XYZW>(vu::reg(6u), vu::reg(0u), vu::reg(0u));
        normalized = vu::mulq<vu::XYZ>(normalized, vector, reciprocal);
        vu::set(5u, root);
        vu::set(6u, normalized);
        vu::sqc2(differenceAddress, normalized);

        const uint32_t result = sp + resultOffset;
        if (Common_RaySphereNearIntersection_C00070(radius, gptr<void>(result),
                gptr<const void>(hit + centerOffset), gptr<const void>(probe), gptr<void>(differenceAddress)) != 0u)
        {
            store<uint32_t>(s + 0x74u, load<uint32_t>(result));
            store<uint32_t>(s + 0x78u, load<uint32_t>(result + 4u));
            store<uint32_t>(s + 0x7Cu, load<uint32_t>(result + 8u));

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr int64_t modelIndex = 12;
#else
            constexpr int64_t modelIndex = 11;
#endif
            const uint32_t handle = load<uint32_t>(s + 0x90u);
            uint32_t object = 0u;
            if (handle != load<uint32_t>(kData_Word_EmptyHandle_C02999))
            {
                uint32_t table = load<uint32_t>(kData_Ptr_HandleTable_C02999);
                if (table == 0u)
                {
                    table = C00059(0x144Cu).addr;
                    Common_InitRaHandleTables_C00077(gptr<void>(table));
                    store<uint32_t>(kData_Ptr_HandleTable_C02999, table);
                }
                object = HandleTable_GetValue(gptr<void>(table), load<uint32_t>(s + 0x90u));
            }
            if (object != 0u)
                Game_CopyQuadwordToMember70_C02448(gptr<void>(object), gptr<void>(result));
            else
            {
                const uint32_t created = Game_CreateIndexedModelTask_C02445(gptr<void>(result), modelIndex).addr;
                store<uint32_t>(s + 0x90u, load<uint32_t>(created + 0x30u));
            }
        }
    }

    if (load<float>(s + 0x84u) <= 0.0f)
        Common_QueueTreeOfWord30_C00090(self);
    // The listing reloads the timer after the queue call before subtracting dt.
    store<float>(s + 0x84u, load<float>(s + 0x84u) - dt);
}
GA2_END_DISC_NS
