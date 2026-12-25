#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/bits.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t ownerBusy414 = 0x398, animator414 = 0x764, ownerMatrix414 = 0x870;
constexpr uint32_t targetAlive414 = 0x3ec, targetHp414 = 0x208, targetKind414 = 0x14;
constexpr uint32_t mode414 = 0x4f0, ownerResource414 = 0x758;
#else
constexpr uint32_t ownerBusy414 = 0x378, animator414 = 0x684, ownerMatrix414 = 0x780;
constexpr uint32_t targetAlive414 = 0x3bc, targetHp414 = 0x204, targetKind414 = 0x0a;
constexpr uint32_t mode414 = 0x450, ownerResource414 = 0x678;
#endif
uint64_t signedAddress414(uint32_t a) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(a)));
}
void live414(unsigned reg, uint32_t value) {
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], signedAddress414(value));
}
void copyMatrix414(uint32_t dst, uint32_t src) {
    const auto a = ::ga2::load128(src), b = ::ga2::load128(src + 0x10);
    const auto c = ::ga2::load128(src + 0x20), d = ::ga2::load128(src + 0x30);
    ::ga2::store128(dst, a); ::ga2::store128(dst + 0x10, b);
    ::ga2::store128(dst + 0x20, c); ::ga2::store128(dst + 0x30, d);
}
void updateModel414(uint32_t model, float dt) {
    EffectModelAnimUpdate(gptr<void>(model), dt);
    Common_UpdateObjectFrames(gptr<void>(model));
}
uint32_t modelActive414(uint32_t model) {
    return Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model + 4)));
}
void voice414(uint32_t id, uint32_t position) {
    Game_UpdateVoiceReference_C01873(gptr<void>(id), signedAddress414(position));
}
void setOwnerAnimation414(uint32_t owner, uint64_t value) {
    const uint32_t object = load<uint32_t>(owner + animator414);
    const uint32_t slot = load<uint32_t>(object) + 0x28;
    const uint32_t adjusted = object + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
    ::ga2::call<void(gptr<void>, uint64_t, gptr<void>)>(
        load<uint32_t>(slot + 4), gptr<void>(adjusted), value, gptr<void>(object));
}
// The owner-attached model follows the owner while its introductory animation plays.
void updateOwnerModel414(uint32_t data, float dt) {
    uint32_t model = load<uint32_t>(data + 4);
    if (!model) return;
    if (!load<uint32_t>(data + 0xbc)) {
        voice414(0x3f, load<uint32_t>(data + 0x18) + 0x190);
        store<uint32_t>(data + 0xbc, 1);
        model = load<uint32_t>(data + 4);
    }
    if (!model || load<uint32_t>(data + 0xa4) != 1) return;
    uint32_t owner = load<uint32_t>(data + 0x18);
    copyMatrix414(model + 0x10, owner + ownerMatrix414);
    for (unsigned axis = 0; axis < 3; ++axis)
        store<uint32_t>(model + 0x40 + 4 * axis, load<uint32_t>(owner + 0x190 + 4 * axis));
    updateModel414(model, dt);
    if (modelActive414(load<uint32_t>(data + 4))) return;
    if (load<uint32_t>(load<uint32_t>(data + 0x24) + 4) == 0x23f0) {
        setOwnerAnimation414(load<uint32_t>(data + 0x18), 4);
        C01941(gptr<void>(load<uint32_t>(data + 0x18)), 0x34);
    }
    store<uint32_t>(data + 0xa4, 0);
}
// Release the held matrix and start the model's animation once the timer expires.
void updateLaunchTimer414(uint32_t data, float dt) {
    if (load<uint32_t>(data + 0xa0) != 1) return;
    float remaining = load<float>(data + 0x9c);
    if (remaining <= 0.f) {
        const uint32_t model = load<uint32_t>(data + 0x10);
        copyMatrix414(model + 0x10, load<uint32_t>(load<uint32_t>(data + 0x24) + 8));
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(model + 4)), 0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(data + 0x10) + 4)), 1);
        store<uint32_t>(data + 0xa0, 0);
        remaining = load<float>(data + 0x9c);
    }
    store<float>(data + 0x9c, remaining - dt);
}
// Advance the remaining models and queue the task once its release conditions hold.
enum class MainStep { Waiting, Active, AfterFlight };
void updateFinishing414(uint32_t self, float dt, MainStep step) {
    const uint32_t data = self + 0x60;
    if (step == MainStep::Waiting) {
        // The positive launch timer branches directly to the secondary models.
    } else if (step == MainStep::AfterFlight && load<uint32_t>(data + 0x94)) {
        float remaining = load<float>(data + 0xa8);
        if (remaining <= 0.f) {
            (void)Game_NewModelSetEffect_C03134(gptr<void>(load<uint32_t>(data + 0x18)),
                load<uint32_t>(data + 0x1c), gptr<void>(load<uint32_t>(data + 0x24)), 0);
            store<uint32_t>(data + 0x94, 0);
            remaining = load<float>(data + 0xa8);
        }
        store<float>(data + 0xa8, remaining - dt);
    } else {
        const uint32_t mainModel = load<uint32_t>(data + 0x10);
        copyMatrix414(mainModel + 0x10, load<uint32_t>(load<uint32_t>(data + 0x24) + 8));
        updateModel414(mainModel, dt);
    }
    live414(16, 1);
    uint32_t model = load<uint32_t>(data + 8);
    if (modelActive414(model) == 1) {
        copyMatrix414(model + 0x10, load<uint32_t>(load<uint32_t>(data + 0x24) + 8));
        updateModel414(model, dt);
    }
    model = load<uint32_t>(data + 0xc);
    if (modelActive414(model) == 1) {
        const uint32_t owner = load<uint32_t>(data + 0x18);
        const uint32_t info = load<uint32_t>(data + 0x24);
        const uint32_t frame = Game_GetClumpFrameByUserId_C01933(
            gptr<void>(owner), signedAddress414(load<uint32_t>(info + 4) + 2)).addr;
        copyMatrix414(model + 0x10, frame + 0x70);
        updateModel414(model, dt);
    }
    if (load<uint32_t>(data + 0x8c) != 1 || !(load<float>(data + 0xb0) < 0.f) ||
        load<uint32_t>(data + 0x94) || modelActive414(load<uint32_t>(data + 8)) ||
        modelActive414(load<uint32_t>(data + 0xc))) return;
    if (load<uint32_t>(data + 0xb4))
        store<uint32_t>(load<uint32_t>(data + 0x18) + ownerBusy414, 0);
    Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}
uint32_t game414() { return load<uint32_t>(kData_Ptr_GameSystem_t196); }
bool eligibleTarget414(uint32_t target, uint32_t owner) {
    return target && target != owner && load<uint32_t>(target + targetAlive414) &&
           load<int32_t>(target + targetHp414) > 0;
}
// Acquire a target if necessary and turn the flight matrix toward it.
void steer414(uint32_t data, float dt) {
    uint32_t owner = load<uint32_t>(data + 0x18);
    uint32_t target = load<uint32_t>(data + 0x1c);
    if (!eligibleTarget414(target, owner)) {
        target = static_cast<uint32_t>(Game_FindNearestInCone_C03130(
            gptr<void>(owner), signedAddress414(target), gptr<float>(data + 0x70),
            gptr<float>(data + 0x30), ::ga2::floatFromBits(0x3e32b8c1)));
        store<uint32_t>(data + 0x1c, target);
        owner = load<uint32_t>(data + 0x18);
    }
    if (eligibleTarget414(target, owner)) {
        const float rate = dt * ::ga2::floatFromBits(0x3edf66f1);
        Game_TurnMatrixToward_C03129(gptr<float>(data + 0x30), gptr<float>(data + 0x30),
            gptr<float>(data + 0x70), gptr<float>(target + 0x190), rate);
    }
}
// Position the main model using the flight matrix and current display mode.
void orientModel414(uint32_t data) {
    const uint32_t model = load<uint32_t>(data + 0x10);
    t35vu::makeIdentity(model + 0x10);
    const uint32_t mode = load<uint32_t>(game414() + mode414);
    store<uint32_t>(data + 0xb8, mode);
    if (!mode) {
        const float scale = ::ga2::floatFromBits(0x3a83126e);
        for (uint32_t offset : {0x10u, 0x24u, 0x38u})
            store<float>(model + offset, load<float>(model + offset) * scale);
        t35vu::multiplyRows(model + 0x10, data + 0x30, model + 0x10, 4);
        store<float>(model + 0x40, load<float>(data + 0x70) * scale);
        store<uint32_t>(model + 0x44, 0);
        store<float>(model + 0x48, load<float>(data + 0x78) * scale);
    } else {
        t35vu::multiplyRows(model + 0x10, data + 0x30, model + 0x10, 4);
        for (unsigned axis = 0; axis < 3; ++axis)
            store<uint32_t>(model + 0x40 + 4 * axis, load<uint32_t>(data + 0x70 + 4 * axis));
    }
}
// Initialise the flight matrix and emit its first sound once per shot.
void beginFlight414(uint32_t data) {
    if (load<uint32_t>(data + 0xc0)) return;
    const uint32_t info = load<uint32_t>(data + 0x24);
    ::ga2::store128(data + 0x70, ::ga2::load128(load<uint32_t>(info + 8) + 0x30));
    copyMatrix414(data + 0x30, load<uint32_t>(data + 0x10) + 0x10);
    const uint32_t owner = load<uint32_t>(data + 0x18);
    voice414(0x40, owner + 0x190);
    store<uint32_t>(data + 0xc0, 1);
    const uint32_t root = load<uint32_t>(kData_Ptr_DrawRoot_t196);
    const uint32_t table = load<uint32_t>(root + 0xc);
    const uint32_t mode = load<uint32_t>(game414() + mode414);
    Game_QueueModelPair_C01837(gptr<void>(load<uint32_t>(table + 4 * mode)), 8,
        signedAddress414(owner + 0x190));
}
// Advance using the matrix's forward vector; retain the VU0 operations from the original.
void advanceFlight414(uint32_t data, uint32_t sp, float dt) {
    ::ga2::store128(sp + 0x70, ::ga2::load128(data + 0x50));
    namespace vu = ::ga2::vu0;
    auto v = vu::lqc2(sp + 0x70);
    const auto factor = t35vu::mfc1Qmtc2(25, load<float>(load<uint32_t>(data + 0x24) + 0x24));
    v = vu::mul<vu::XYZW>(v, v, vu::bc<0>(factor));
    vu::set(4, v); vu::set(5, factor); vu::sqc2(sp + 0x70, v);
    for (unsigned axis = 0; axis < 3; ++axis) {
        const float speed = load<float>(sp + 0x70 + 4 * axis);
        store<float>(data + 0x80 + 4 * axis, speed);
        store<float>(data + 0x70 + 4 * axis, load<float>(data + 0x70 + 4 * axis) + speed * dt);
    }
    orientModel414(data);
}
// Probe the segment just travelled, transfer its recorded damage and notify the hit object.
void probeFlight414(uint32_t data, uint32_t sp, float dt) {
    for (unsigned axis = 0; axis < 3; ++axis) {
        const float pos = load<float>(data + 0x70 + 4 * axis);
        const float velocity = load<float>(data + 0x80 + 4 * axis);
        store<float>(sp + 4 * axis, pos - velocity * dt);
        store<float>(sp + 0x10 + 4 * axis, pos);
    }
    store<float>(sp + 0xc, 1.f); store<float>(sp + 0x1c, 1.f);
    store<uint32_t>(sp + 0x20, load<uint32_t>(data + 0x90));
    store<uint32_t>(sp + 0x24, load<uint32_t>(load<uint32_t>(data + 0x18) + 0x168));
    store<uint32_t>(sp + 0x28, 0); store<uint32_t>(sp + 0x34, 1);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x3c, 1);
#endif
    const uint32_t owner = load<uint32_t>(data + 0x18);
    const uint32_t before = load<uint32_t>(owner + ownerResource414);
#if GA2_DISC_IS(EIGOU_1)
    live414(19, 1); live414(20, kData_Ptr_GameSystem_t196);
#else
    live414(20, 1); live414(19, kData_Ptr_GameSystem_t196);
#endif
    live414(18, before);
    Game_ProbeThenIntersect_C01693(gptr<void>(game414()), gptr<void>(sp));
    const uint32_t hit = static_cast<uint32_t>(_mm_cvtsi128_si32(::ga2::g_env.ctx->r[2]));
    live414(16, hit);
    if (!hit || hit == load<uint32_t>(data + 0x20)) return;
    store<uint32_t>(data + 0x20, hit);
    if (load<uint32_t>(hit + 0x16c) != targetKind414) {
        store<uint32_t>(sp + 0x80, load<uint32_t>(hit + 0x168));
        store<uint32_t>(sp + 0x84, load<uint32_t>(sp + 0x20));
        store<uint32_t>(sp + 0x88, load<uint32_t>(sp + 0x24));
        store<uint32_t>(sp + 0x8c, load<uint32_t>(sp + 0x28));
        store<uint32_t>(sp + 0x90, 0);
        Game_TransferSlotAmount_C01654(gptr<void>(game414()), gptr<void>(sp + 0x80));
    }
    ::ga2::g_env.ctx->f[20] = 0.f;
    const uint32_t slot = load<uint32_t>(hit + 8) + 0x38;
    const uint32_t adjusted = hit + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
    ::ga2::call<void(gptr<void>)>(load<uint32_t>(slot + 4), gptr<void>(adjusted));
    const uint32_t after = load<uint32_t>(load<uint32_t>(data + 0x18) + ownerResource414);
    const uint32_t raw = load<uint32_t>(data + 0x90) - (after - before);
    store<uint32_t>(data + 0x90, static_cast<int32_t>(raw) < 0 ? 0u : raw);
    voice414(0x44, data + 0x70);
    uint32_t matrix = load<uint32_t>(data + 0x10) + 0x10;
    (void)Game_NewIndexedCloneSprite_C02403(0x21, gptr<const void>(matrix), 0, 1, 0, 0.f, 0.f, 0.f);
    if (load<int32_t>(load<uint32_t>(data + 0x20) + targetHp414) > 0) {
        store<uint32_t>(data + 0x8c, 1);
    } else {
        matrix = load<uint32_t>(data + 0x10) + 0x10;
        (void)Game_NewIndexedCloneSprite_C02403(0x22, gptr<const void>(matrix), 0, 1, 0, 0.f, 0.f, 0.f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(data + 8) + 4)), 1);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(data + 0xc) + 4)), 1);
    }
}
// The trailing shot is constructed once; subsequent frames receive its flight matrix.
void updateTrail414(uint32_t data, uint32_t sp) {
    uint32_t shot = load<uint32_t>(data + 0x14);
    if (!shot) {
        store<float>(sp + 0xa0, 10.f); store<uint32_t>(sp + 0xa4, 0x47);
        store<uint32_t>(sp + 0xa8, 0x76); store<uint32_t>(sp + 0xac, 0xff);
        store<uint32_t>(sp + 0xb0, 1); store<uint32_t>(sp + 0xb4, 1);
        store<uint32_t>(sp + 0xb8, 0x20); store<uint32_t>(sp + 0xbc, 0x20);
        store<float>(sp + 0xc0, ::ga2::floatFromBits(0x3d4ccccc));
        store<uint32_t>(sp + 0xc4, 1); store<uint32_t>(sp + 0xc8, 3);
        store<float>(sp + 0xcc, 3000.f); store<float>(sp + 0xd0, 50.f);
        store<uint32_t>(sp + 0xd4, 1);
        shot = C00059(0x270).addr;
        live414(16, shot);
        const uint32_t matrix = load<uint32_t>(load<uint32_t>(data + 0x24) + 8);
        Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(sp + 0xa0), signedAddress414(matrix), 0);
        store<uint32_t>(data + 0x14, shot);
        Game_ResetMatrixBuffers(gptr<void>(shot));
    } else {
        t35vu::multiplyRows(load<uint32_t>(data + 0x10) + 0x10, data + 0x30, sp + 0xe0, 4);
        for (unsigned axis = 0; axis < 3; ++axis)
            store<uint32_t>(sp + 0x110 + 4 * axis, load<uint32_t>(data + 0x70 + 4 * axis));
        Game_SetMatrixWithParent(gptr<void>(shot), gptr<void>(sp + 0xe0), 0.f);
    }
}
void updateDistance414(uint32_t data, uint32_t sp, float dt) {
    const uint32_t info = load<uint32_t>(data + 0x24);
    const float distance = load<float>(data + 0xac) + load<float>(info + 0x24) * dt;
    store<float>(data + 0xac, distance);
    if (load<float>(info + 0x14) * 10.f <= distance) store<uint32_t>(data + 0x8c, 1);
    const float scale = ::ga2::floatFromBits(0x3a83126e);
    const int32_t crossed = Game_FindCrossingMapSegmentOfWord510(
        load<float>(sp) * scale, load<float>(sp + 8) * scale,
        load<float>(sp + 0x10) * scale, load<float>(sp + 0x18) * scale,
        gptr<void>(game414()), gptr<float>(sp + 0x120));
    if (crossed == 1) store<uint32_t>(data + 0x8c, 1);
    if (load<uint32_t>(data + 0x8c) == 1)
        store<float>(data + 0xb0, load<float>(data + 0xb0) - dt);
}
}

// orig mugen-1 0x1d82a8, eigou-1 0x1dfb78, eigou-2 0x1d8e40; cluster C03131
// Update the attached animation, the flight and the associated effects.
// UNVERIFIED: collision, targeting, effects, and guest register state need integrated comparison.
void C03131(gptr<void> self, float dt) {
    ::ga2::GuestFrame frame(0x180);
    for (unsigned i = 0; i < 7; ++i) w114::save(frame, 0x130 + i * 8, 16 + i);
    w114::save(frame, 0x168, 31);
    const uint32_t sp = frame.addr(), data = self.addr + 0x60;
    auto *ctx = ::ga2::g_env.ctx;
    store<float>(sp + 0x170, ctx->f[20]); store<float>(sp + 0x178, ctx->f[21]);
    struct RestoreRegisters414 {
        uint32_t sp;
        ~RestoreRegisters414() {
            auto *ctx = ::ga2::g_env.ctx;
            for (unsigned i = 0; i < 7; ++i)
                ::ga2::abi::setScalarReg(ctx->r[16 + i], load<uint64_t>(sp + 0x130 + i * 8));
            ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(sp + 0x168));
            ctx->f[20] = load<float>(sp + 0x170); ctx->f[21] = load<float>(sp + 0x178);
        }
    } restore{sp};
    ctx->f[21] = dt;
    live414(16, 1); live414(17, data); live414(22, self.addr);
    store<uint32_t>(sp + 0x20, 0); store<uint32_t>(sp + 0x24, 0);
    store<uint32_t>(sp + 0x28, 0); store<float>(sp + 0x2c, 0.f);
    store<uint32_t>(sp + 0x30, 2); store<uint32_t>(sp + 0x34, 0);
    store<uint32_t>(sp + 0x38, 1); store<uint32_t>(sp + 0x3c, 0);
    store<uint32_t>(sp + 0x40, 0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x44, 0);
#endif
    const uint32_t owner = load<uint32_t>(data + 0x18);
    if (!load<uint32_t>(owner + 0x160)) return;
    const float delay = load<float>(data + 0x98);
    if (delay > 0.f) { store<float>(data + 0x98, delay - dt); return; }
    if (!load<uint32_t>(owner + ownerBusy414)) Common_QueueTreeOfWord30_C00090(self);
    if (load<uint32_t>(data + 0xc4)) {
        C01941(gptr<void>(load<uint32_t>(data + 0x18)), 0x33);
        store<uint32_t>(data + 0xc4, 0);
    }
    updateOwnerModel414(data, dt);
    const bool waiting = load<uint32_t>(data + 0xa0) == 1 && load<float>(data + 0x9c) > 0.f;
    updateLaunchTimer414(data, dt);
    if (waiting) { updateFinishing414(self.addr, dt, MainStep::Waiting); return; }
    // The active branch goes directly to the matrix copy (Mugen-1 0x1d84fc -> 0x1d8c70).
    const bool active = modelActive414(load<uint32_t>(data + 0x10)) != 0;
    if (!active) {
        live414(18, 1); live414(21, 0x2f0000);
        if (load<uint32_t>(data + 0x8c) != 1) {
            live414(16, data + 0x30);
            ctx->f[20] = dt * ::ga2::floatFromBits(0x3edf66f1);
            beginFlight414(data);
            steer414(data, dt);
            advanceFlight414(data, sp, dt);
            probeFlight414(data, sp, dt);
        }
        updateTrail414(data, sp);
        updateDistance414(data, sp, dt);
    }
    updateFinishing414(self.addr, dt, active ? MainStep::Active : MainStep::AfterFlight);
}
#endif
GA2_END_DISC_NS
