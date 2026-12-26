#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"

#include <cmath>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0017bbb0, mugen-1 0x001868c0, mugen-2 0x0017d650, eigou-1 0x0018a7e8, eigou-2 0x001873e0; cluster C02086
// Predict the selected shot's arrival point, turn the model, then advance its shot and model-task state.
void C02086(gptr<void> self, float dt)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTimer = 0x9b4u, kState = 0x9b0u, kEntry = 0x9b8u, kOwner = 0x2fcu;
    constexpr uint32_t kTarget = 0x9c4u, kCleared = 0x9ecu, kTaskFlag = 0x9e8u, kModel = 0x624u;
    constexpr uint32_t kShotCount = 0x9e4u, kTask0 = 0x9f0u, kTask1 = 0x9f4u, kTask2 = 0x9f8u;
    constexpr uint32_t kDirection = 0x190u, kOwnerDirection = 0x190u, kOwnerPosition = 0x180u;
    constexpr uint32_t kOwnerSpeed = 0x1a8u, kMatrix = 0x710u, kCountLimit = 0x1dcu;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kThreshold = 0x002cd17cu;
#else
    constexpr uint32_t kThreshold = 0x002cec9cu;
#endif
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTimer = 0xba4u, kState = 0xba0u, kEntry = 0xba8u, kOwner = 0x360u;
    constexpr uint32_t kTarget = 0xbb4u, kCleared = 0xbdcu, kTaskFlag = 0xbd8u, kModel = 0x764u;
    constexpr uint32_t kShotCount = 0xbd4u, kTask0 = 0xbe0u, kTask1 = 0xbe4u, kTask2 = 0xbe8u;
    constexpr uint32_t kDirection = 0x1a0u, kOwnerDirection = 0x1a0u, kOwnerPosition = 0x190u;
    constexpr uint32_t kOwnerSpeed = 0x1b8u, kMatrix = 0x870u, kCountLimit = 0x21cu;
    constexpr uint32_t kThreshold = 0x002f77b4u;
#else
    constexpr uint32_t kTimer = 0xaa4u, kState = 0xaa0u, kEntry = 0xaa8u, kOwner = 0x340u;
    constexpr uint32_t kTarget = 0xab4u, kCleared = 0xadcu, kTaskFlag = 0xad8u, kModel = 0x684u;
    constexpr uint32_t kShotCount = 0xad4u, kTask0 = 0xae0u, kTask1 = 0xae4u, kTask2 = 0xae8u;
    constexpr uint32_t kDirection = 0x1a0u, kOwnerDirection = 0x1a0u, kOwnerPosition = 0x190u;
    constexpr uint32_t kOwnerSpeed = 0x1b8u, kMatrix = 0x780u, kCountLimit = 0x210u;
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kThreshold = 0x002e9704u;
#else
    constexpr uint32_t kThreshold = 0x002ea7b4u;
#endif
#endif

    ::ga2::GuestFrame frame(0xb0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x88u, 17u);
    store<float>(sp + 0xa8u, ::ga2::g_env.ctx->f[20]);
    ::ga2::g_env.ctx->f[20] = dt;
    w114::save(frame, 0x80u, 16u);
    w114::save(frame, 0x90u, 18u);
    w114::save(frame, 0x98u, 19u);
    w114::save(frame, 0xa0u, 31u);
    const uint32_t s1 = self.addr;
    const auto restore = [&]() {
        auto *const ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[16], load<uint64_t>(sp + 0x80u));
        ::ga2::abi::setScalarReg(ctx->r[17], load<uint64_t>(sp + 0x88u));
        ::ga2::abi::setScalarReg(ctx->r[18], load<uint64_t>(sp + 0x90u));
        ::ga2::abi::setScalarReg(ctx->r[19], load<uint64_t>(sp + 0x98u));
        ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(sp + 0xa0u));
        ctx->f[20] = load<float>(sp + 0xa8u);
    };

    store<float>(s1 + kTimer, load<float>(s1 + kTimer) + dt);
    if (Game_SelectUsableListEntry_C02092(self) == 0u)
    {
        store<uint32_t>(s1 + kTimer, 0u);
        store<uint32_t>(s1 + kState, 5u);
        restore();
        return;
    }
    uint32_t entry = load<uint32_t>(s1 + kEntry);
    if (load<uint32_t>(entry + 4u) != 4u)
    {
        restore();
        return;
    }

    namespace vu = ::ga2::vu0;
    const uint32_t shot = entry + 8u;
    const uint32_t predicted = sp + 0x10u;
    const uint32_t difference = sp + 0x20u;
    const uint32_t point = sp;
    float low = 0.0f;
    float high = load<float>(shot + 0x20u);
    float middle = 0.0f;
    int32_t iteration = 0;
    for (; iteration < 10; ++iteration)
    {
        middle = (low + high) * 0.5f;
        const uint32_t owner = load<uint32_t>(s1 + kOwner);
        const float travel = load<float>(owner + kOwnerSpeed) * middle;
        vu::Vec vf4 = vu::lqc2(owner + kOwnerDirection);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, travel);
        vf4 = vu::mul<vu::XYZW>(vf4, vf4, vu::bc<vu::x>(vf5));
        vu::set(4u, vf4);
        vu::set(5u, vf5);
        vu::sqc2(predicted, vf4);

        const uint32_t ownerPosition = load<uint32_t>(s1 + kOwner) + kOwnerPosition;
        vf4 = vu::lqc2(ownerPosition);
        const vu::Vec vf6 = vu::lqc2(predicted);
        vf4 = vu::add<vu::XYZW>(vf4, vf4, vf6);
        vu::set(4u, vf4);
        vu::set(5u, vf6);
        vu::sqc2(predicted, vf4);

        const uint32_t target = load<uint32_t>(s1 + kTarget);
        vf4 = vu::lqc2(ownerPosition);
        const vu::Vec vf7 = vu::lqc2(target + 0xa0u);
        vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf7);
        vu::set(4u, vf4);
        vu::set(5u, vf7);
        vu::sqc2(difference, vf4);

        vf4 = vu::lqc2(predicted);
        const vu::Vec vf8 = vu::lqc2(difference);
        vf4 = vu::add<vu::XYZW>(vf4, vf4, vf8);
        vu::set(4u, vf4);
        vu::set(5u, vf8);
        vu::sqc2(point, vf4);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::y>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<vu::z>(vf4));
        vu::set(4u, vf4);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
        t35vu::setGprLow(25u, vu::bits(vu::q()));
        ::ga2::g_env.ctx->f[2] = vu::q();
        const float range = load<float>(shot + 0x14u) * middle;
        const float miss = ::ga2::g_env.ctx->f[2] - range;
        if (!(std::fabs(miss) > 1.0f))
            break;
        if (miss < -1.0f)
            high = middle;
        else
            low = middle;
    }
    if (iteration == 100)
    {
        restore();
        return;
    }

    const uint32_t target = load<uint32_t>(s1 + kTarget);
    vu::Vec vf4 = vu::lqc2(predicted);
    const vu::Vec vf5 = vu::lqc2(target + 0xa0u);
    vf4 = vu::sub<vu::XYZW>(vf4, vf4, vf5);
    vu::set(4u, vf4);
    vu::set(5u, vf5);
    vu::sqc2(difference, vf4);
    vf4 = vu::lqc2(difference);
    vu::Vec vf6 = t35vu::squaredLength(vu::reg(5u), vf4);
    const float distance = vu::sqrt(vu::lane<vu::x>(vf6));
    vu::setQ(distance);
    vu::Vec vf7 = vu::sub<vu::XYZW>(vu::reg(6u), vu::reg(0u), vu::reg(0u));
    vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0u)), distance));
    vf7 = vu::mulq<vu::XYZ>(vf7, vf4, vu::q());
    vu::set(4u, vf4);
    vu::set(5u, vf6);
    vu::set(6u, vf7);
    vu::sqc2(difference, vf7);

    vf4 = vu::lqc2(target + 0x90u);
    vf6 = t35vu::squaredLength(vu::reg(5u), vf4);
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vf6)));
    vu::setQ(vu::div(vu::lane<vu::w>(vu::reg(0u)), vu::lane<vu::x>(vf6)));
    vf7 = vu::sub<vu::XYZW>(vu::reg(6u), vu::reg(0u), vu::reg(0u));
    vf7 = vu::mulq<vu::XYZ>(vf7, vf4, vu::q());
    vu::set(4u, vf4);
    vu::set(5u, vf6);
    vu::set(6u, vf7);
    const uint32_t current = sp + 0x30u;
    vu::sqc2(current, vf7);
    const uint32_t rotation = sp + 0x40u;
    t35vu::makeIdentity(rotation);
    const float turn = (dt * ::ga2::floatFromBits(0x40490fdau)) * ::ga2::floatFromBits(0x3dccccccu);
    (void)Common_BuildAlignRotation_C00067(gptr<float>(rotation), gptr<float>(current), gptr<float>(difference), turn);
    t35vu::multiplyRows(s1 + kDirection, rotation, s1 + kDirection, 1u);
    t35vu::multiplyRows(s1 + kMatrix, rotation, s1 + kMatrix, 4u);

    const float timer = load<float>(s1 + kTimer);
    const float threshold = load<float>(kThreshold);
    const uint32_t shotReady = threshold < timer ? 1u : 0u;
    if (threshold - ::ga2::floatFromBits(0x3f666666u) < timer && load<uint32_t>(s1 + kCleared) == 0u)
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        C01941(self, 0x1bu);
#else
        Game_ClaimCurrentSceneRecord_C06848(self, 0x1bu);
#endif
        store<uint32_t>(s1 + kCleared, 1u);
    }

    if (0.5f < load<float>(s1 + kTimer) && load<uint32_t>(s1 + kTaskFlag) == 0u)
    {
        const uint32_t taskOffsets[] = {kTask0, kTask1, kTask2};
        for (uint32_t i = 0; i < 3u; ++i)
        {
            const uint32_t oldTask = load<uint32_t>(s1 + taskOffsets[i]);
            if (oldTask != 0u)
                Common_QueueTreeOfWord30_C00090(gptr<void>(oldTask));
            store<uint32_t>(s1 + taskOffsets[i], 0u);
        }
        const uint32_t model = load<uint32_t>(s1 + kModel);
        const uint32_t vtable = load<uint32_t>(model) + 0x78u;
        const int32_t adjust = load<int16_t>(vtable);
        const uint32_t function = load<uint32_t>(vtable + 4u);
        const uint64_t modelResult = ::ga2::call<uint64_t(gptr<void>)>(function,
            gptr<void>(model + static_cast<uint32_t>(adjust)));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t task = Game_CreateIndexedModelTask_C06979(0x41, gptr<void>(static_cast<uint32_t>(modelResult)), 0.0f).addr;
#else
        const uint32_t task = Game_NewIndexedCloneSprite_C02404(0x39, static_cast<uint64_t>(modelResult), 1u, 0u,
                                                                 0.0f, 0.0f, 0.0f).addr;
#endif
        store<uint32_t>(s1 + kTask2, task);
        store<uint32_t>(s1 + kTaskFlag, 1u);
    }

    if (shotReady == 0u)
    {
        restore();
        return;
    }
    const uint32_t targetVector = load<uint32_t>(s1 + kTarget) + 0x70u;
    entry = load<uint32_t>(s1 + kEntry);
    (void)Game_NewShotTask_C03015(gptr<const void>(entry), self, load<uint32_t>(s1 + kOwner),
                                  gptr<const void>(targetVector), gptr<const void>(predicted));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(entry + 0x7cu)), static_cast<uint64_t>(s1 + 0x190u));
#else
    Game_UpdateModelVoice_C06833(gptr<void>(load<uint32_t>(entry + 0x78u)), static_cast<uint64_t>(s1 + 0x180u));
#endif
    store<uint32_t>(s1 + kCleared, 0u);
    const int32_t count = static_cast<int32_t>(load<uint32_t>(s1 + kShotCount)) - 1;
    store<uint32_t>(s1 + kState, 3u);
    store<uint32_t>(s1 + kShotCount, static_cast<uint32_t>(count));
    store<uint32_t>(s1 + kTaskFlag, 0u);
    store<uint32_t>(s1 + kTimer, 0u);
    if (count <= 0 || static_cast<int32_t>(load<uint32_t>(s1 + kCountLimit)) <
                          static_cast<int32_t>(load<uint32_t>(entry + 0x20u)))
    {
        store<uint32_t>(s1 + kTimer, 0u);
        store<uint32_t>(s1 + kState, 5u);
    }
    restore();
}
GA2_END_DISC_NS
