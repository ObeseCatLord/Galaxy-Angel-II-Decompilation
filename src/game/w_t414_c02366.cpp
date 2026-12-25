#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t35_vu.h"
#include "game/w_t104_singletons.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/data_addr_wave_t196.h"

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// Copy the launch position, check its owner and construct the initial forward vector.
// The caller handles the aiming and effect creation after a successful return.
bool prepareLaunch414(uint32_t self, uint32_t parameters, uint32_t sp, float dt) {
    const uint32_t data = self + 0x60;
    const uint32_t matrix = load<uint32_t>(data + 0x2c);
    const uint32_t owner = load<uint32_t>(data + 0x24);
    for (unsigned axis = 0; axis < 3; ++axis)
        store<uint32_t>(data + 8 + 4 * axis, load<uint32_t>(matrix + 0x30 + 4 * axis));
    if (load<int32_t>(owner + 0x8c) <= 0) {
        Common_QueueTreeOfWord30_C00090(gptr<void>(self));
        return false;
    }
    auto *ctx = ::ga2::g_env.ctx;
    ctx->f[20] = 0.f;
    const float timer = load<float>(data + 0x28);
    if (timer > 0.f) {
        store<float>(data + 0x28, timer - dt);
        return false;
    }
    ctx->f[21] = 1.f;
    store<uint32_t>(data + 0x28, load<uint32_t>(parameters + 0x14));
    store<uint32_t>(data + 0x34, 1);
    store<float>(sp, 0.f); store<float>(sp + 4, 0.f);
    store<float>(sp + 8, 1.f); store<float>(sp + 0xc, 0.f);
    t35vu::multiplyRows(sp, matrix, sp, 1);
    return true;
}
uint64_t signed414(uint32_t address) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address)));
}
void normalize414(uint32_t address) {
    namespace vu = ::ga2::vu0;
    const auto source = vu::lqc2(address);
    auto squared = t35vu::squaredLength(vu::reg(5), source);
    auto normalized = vu::reg(6);
    t35vu::normalise(source, squared, normalized);
    vu::set(4, source); vu::set(5, squared); vu::set(6, normalized);
    vu::sqc2(address, normalized);
}
// Select the initial direction and place the first effect at the resulting offset.
void fire414(uint32_t self, uint32_t parameters, uint32_t sp, uint32_t slotResult) {
    namespace vu = ::ga2::vu0;
    const uint32_t data = self + 0x60;
    const uint32_t random = Common_RandomNext31();
    const float fraction = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(random)),
                                       ::ga2::floatFromBits(0x4effffff));
    store<float>(data + 0x48, fraction);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t targetOffset = 0x360;
#else
    constexpr uint32_t targetOffset = 0x340;
#endif
    if (slotResult || fraction <= load<float>(data + 0x3c)) {
        const uint32_t target = load<uint32_t>(load<uint32_t>(data + 0x20) + targetOffset);
        if (target) {
            for (unsigned axis = 0; axis < 3; ++axis)
                store<float>(sp + 0x10 + 4 * axis,
                    load<float>(target + 0x190 + 4 * axis) - load<float>(data + 8 + 4 * axis));
            store<float>(sp + 0x1c, 1.f);
            normalize414(sp + 0x10);
            auto forward = vu::lqc2(sp), direction = vu::lqc2(sp + 0x10);
            forward = vu::mul<vu::XYZ>(forward, forward, direction);
            forward = vu::add<vu::X>(forward, forward, vu::bc<1>(forward));
            forward = vu::add<vu::X>(forward, forward, vu::bc<2>(forward));
            vu::set(4, forward); vu::set(5, direction);
            if (::ga2::floatFromBits(0x3f733333) <= vu::lane<vu::x>(forward)) {
                for (unsigned axis = 0; axis < 3; ++axis)
                    store<float>(sp + 0x10 + 4 * axis,
                        load<float>(target + 0x190 + 4 * axis) - load<float>(data + 8 + 4 * axis));
                const float y = load<float>(sp + 0x14);
                store<float>(sp + 0x14, y >= 0.f ? y + 0.5f : y - 0.5f);
                store<float>(sp + 0x1c, 1.f);
                normalize414(sp + 0x10);
                ::ga2::store128(sp, ::ga2::load128(sp + 0x10));
                store<uint32_t>(data + 0x40, 1);
            }
        }
    }
    auto direction = vu::lqc2(sp);
    const auto scale = t35vu::mfc1Qmtc2(25, load<float>(parameters + 0xc));
    direction = vu::mul<vu::XYZ>(direction, direction, vu::bc<0>(scale));
    vu::set(4, direction); vu::set(5, scale); vu::sqc2(sp, direction);
    for (unsigned axis = 0; axis < 3; ++axis)
        store<float>(data + 0x14 + 4 * axis,
            load<float>(sp + 4 * axis) + load<float>(data + 8 + 4 * axis));
    const uint32_t matrix = load<uint32_t>(data + 0x2c);
    (void)Game_NewIndexedCloneSprite_C02404(0x31, signed414(matrix), 1, 0, 0.f, 0.f, 0.f);
    Game_QueueTreesOfKind9D_C01878(signed414(self));
    Game_UpdateVoiceReference_C01873(gptr<void>(0x66), signed414(load<uint32_t>(data + 0x2c) + 0x30));
}
// Fill the collision probe and transfer the configured amount when it finds a slot.
uint32_t hitProbe414(uint32_t self, uint32_t parameters, uint32_t sp) {
    const uint32_t data = self + 0x60, game = load<uint32_t>(kData_Ptr_GameSystem_t196);
    for (unsigned axis = 0; axis < 3; ++axis) {
        store<uint32_t>(sp + 0x40 + 4 * axis, load<uint32_t>(data + 8 + 4 * axis));
        store<uint32_t>(sp + 0x50 + 4 * axis, load<uint32_t>(data + 0x14 + 4 * axis));
    }
    store<float>(sp + 0x4c, 1.f); store<float>(sp + 0x5c, 1.f);
    store<uint32_t>(sp + 0x60, 0); store<uint32_t>(sp + 0x64, 0);
    store<uint32_t>(sp + 0x68, 0); store<uint32_t>(sp + 0x6c, 0);
    store<uint32_t>(sp + 0x70, 2); store<uint32_t>(sp + 0x74, 0);
    store<uint32_t>(sp + 0x78, 1); store<uint32_t>(sp + 0x7c, 0);
    store<uint32_t>(sp + 0x80, 0);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(sp + 0x84, 0);
#endif
    if (load<uint32_t>(data + 0x38)) {
        store<uint32_t>(sp + 0x60, load<uint32_t>(parameters));
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp + 0x68, load<uint32_t>(parameters + 0x18));
#endif
    }
    store<uint32_t>(sp + 0x64, load<uint32_t>(load<uint32_t>(data + 0x20) + 0x168));
    const uint32_t hit = Game_FindSlotHitByProbe_C01652(gptr<void>(game), gptr<void>(sp + 0x40));
    if (!hit) return 0;
    if (load<uint32_t>(data + 0x38)) {
        store<uint32_t>(sp + 0xb0, load<uint32_t>(hit + 0x168));
        store<uint32_t>(sp + 0xb4, load<uint32_t>(sp + 0x60));
        store<uint32_t>(sp + 0xb8, load<uint32_t>(sp + 0x64));
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(sp + 0xbc, load<uint32_t>(sp + 0x68));
#endif
        store<uint32_t>(sp + 0xc0, 1);
        Game_TransferSlotAmount_C01654(gptr<void>(game), gptr<void>(sp + 0xb0));
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t alive = 0x3ec, health = 0x208;
#else
        constexpr uint32_t alive = 0x3bc, health = 0x204;
#endif
        const int32_t current = load<int32_t>(hit + health);
        if (load<uint32_t>(hit + alive) && current > 0) {
            const uint32_t raw = load<uint32_t>(hit + 0x200) * 30u;
            const int32_t threshold = static_cast<int32_t>(raw) / 100;
            C01941(gptr<void>(hit), current < threshold ? 0x0d : 0x0c);
        }
        const uint32_t owner = load<uint32_t>(data + 0x20);
        if (owner && load<uint32_t>(owner + alive) && load<int32_t>(owner + health) > 0)
            C01941(gptr<void>(owner), 0x11);
    }
    store<uint32_t>(data + 0x38, 0);
    return hit;
}
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t invalidHandle414 = 0x509118;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t invalidHandle414 = 0x517998;
#else
constexpr uint32_t invalidHandle414 = 0x50a598;
#endif
// Reuse the impact marker when its handle resolves; otherwise create a new one.
void updateMarker414(uint32_t data, uint32_t position) {
    const uint32_t handle = load<uint32_t>(data + 0x44);
    if (handle != load<uint32_t>(invalidHandle414)) {
        const auto table = t104::handleTable();
        const uint32_t object = HandleTable_GetValue(table, handle);
        if (object) {
            Game_CopyQuadwordToMember70_C02448(gptr<void>(object), gptr<void>(position));
            return;
        }
    }
    const uint32_t marker = Game_CreateIndexedModelTask_C02445(gptr<void>(position), 0x0b).addr;
    store<uint32_t>(data + 0x44, load<uint32_t>(marker + 0x30));
}
// On expiration release the optional marker before queuing the projectile itself.
void expireImpact414(uint32_t self, uint32_t slotResult, float dt) {
    const uint32_t data = self + 0x60;
    float timer = load<float>(data + 0x28);
    if (timer <= 0.f) {
        if (slotResult) {
            const uint32_t handle = load<uint32_t>(data + 0x44);
            if (handle != load<uint32_t>(invalidHandle414)) {
                const auto table = t104::handleTable();
                const uint32_t object = HandleTable_GetValue(table, handle);
                if (object) Common_QueueTreeOfWord30_C00090(gptr<void>(object));
            }
        }
        Common_QueueTreeOfWord30_C00090(gptr<void>(self));
        timer = load<float>(data + 0x28);
    }
    store<float>(data + 0x28, timer - dt);
}
// Place the marker at the probe hit, or at the near intersection with the hit sphere.
void positionHit414(uint32_t data, uint32_t hit, uint32_t slotResult, uint32_t sp) {
    namespace vu = ::ga2::vu0;
    if (slotResult) {
        for (unsigned axis = 0; axis < 3; ++axis) {
            const uint32_t value = load<uint32_t>(sp + 0x90 + 4 * axis);
            store<uint32_t>(data + 0x14 + 4 * axis, value);
            store<uint32_t>(sp + 0xd0 + 4 * axis, value);
        }
        store<float>(sp + 0xdc, 1.f);
        const uint32_t translation = load<uint32_t>(data + 0x2c) + 0x30;
        auto point = vu::lqc2(sp + 0xd0), origin = vu::lqc2(translation);
        point = vu::sub<vu::XYZ>(point, point, origin);
        vu::set(4, point); vu::set(5, origin); vu::sqc2(sp + 0xd0, point);
        ::ga2::store128(sp + 0xe0, ::ga2::load128(sp + 0xd0));
        normalize414(sp + 0xe0);
        auto direction = vu::lqc2(sp + 0xe0);
        const auto factor = t35vu::mfc1Qmtc2(25, 10.f);
        direction = vu::mul<vu::XYZ>(direction, direction, vu::bc<0>(factor));
        vu::set(4, direction); vu::set(5, factor); vu::sqc2(sp + 0xe0, direction);
        point = vu::lqc2(sp + 0xd0); direction = vu::lqc2(sp + 0xe0);
        point = vu::sub<vu::XYZ>(point, point, direction);
        vu::set(4, point); vu::set(5, direction); vu::sqc2(sp + 0xd0, point);
        point = vu::lqc2(sp + 0xd0); origin = vu::lqc2(translation);
        point = vu::add<vu::XYZ>(point, point, origin);
        vu::set(4, point); vu::set(5, origin); vu::sqc2(sp + 0xd0, point);
        updateMarker414(data, sp + 0xd0);
    } else {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t radiusScale = 0x964;
#else
        constexpr uint32_t radiusScale = 0x85c;
#endif
        const float radius = Game_GetFloatByState16C(gptr<void>(hit)) * load<float>(hit + radiusScale);
        auto end = vu::lqc2(sp + 0x50), start = vu::lqc2(sp + 0x40);
        end = vu::sub<vu::XYZW>(end, end, start);
        vu::set(4, end); vu::set(5, start); vu::sqc2(sp + 0x100, end);
        normalize414(sp + 0x100);
        if (Common_RaySphereNearIntersection_C00070(radius, gptr<void>(sp + 0xf0),
                gptr<const void>(hit + 0x190), gptr<const void>(sp + 0x40), gptr<void>(sp + 0x100))) {
            for (unsigned axis = 0; axis < 3; ++axis)
                store<uint32_t>(data + 0x14 + 4 * axis, load<uint32_t>(sp + 0xf0 + 4 * axis));
            updateMarker414(data, sp + 0xf0);
        }
    }
}
// Build the current probe direction, including the target-dependent vertical adjustment.
void aimProbe414(uint32_t data, uint32_t parameters, uint32_t slotResult, uint32_t sp) {
    namespace vu = ::ga2::vu0;
    const uint32_t matrix = load<uint32_t>(data + 0x2c);
    for (unsigned axis = 0; axis < 3; ++axis)
        store<uint32_t>(data + 8 + 4 * axis, load<uint32_t>(matrix + 0x30 + 4 * axis));
    store<float>(sp + 0x20, 0.f); store<float>(sp + 0x24, 0.f);
    store<float>(sp + 0x28, 1.f); store<float>(sp + 0x2c, 0.f);
    t35vu::multiplyRows(sp + 0x20, matrix, sp + 0x20, 1);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t targetOffset = 0x360;
#else
    constexpr uint32_t targetOffset = 0x340;
#endif
    if (slotResult || load<float>(data + 0x48) <= load<float>(data + 0x3c)) {
        const uint32_t target = load<uint32_t>(load<uint32_t>(data + 0x20) + targetOffset);
        if (target) {
            for (unsigned axis = 0; axis < 3; ++axis)
                store<float>(sp + 0x30 + 4 * axis,
                    load<float>(target + 0x190 + 4 * axis) - load<float>(data + 8 + 4 * axis));
            store<float>(sp + 0x3c, 1.f);
            auto delta = vu::lqc2(sp + 0x30);
            auto squared = t35vu::squaredLength(delta, delta);
            const float distance = vu::sqrt(vu::lane<vu::x>(squared));
            vu::set(4, squared); vu::setQ(distance);
            ::ga2::g_env.ctx->f[20] = distance;
            normalize414(sp + 0x30);
            auto forward = vu::lqc2(sp + 0x20), direction = vu::lqc2(sp + 0x30);
            forward = vu::mul<vu::XYZ>(forward, forward, direction);
            forward = vu::add<vu::X>(forward, forward, vu::bc<1>(forward));
            forward = vu::add<vu::X>(forward, forward, vu::bc<2>(forward));
            vu::set(4, forward); vu::set(5, direction);
            if (::ga2::floatFromBits(0x3f733333) <= vu::lane<vu::x>(forward)) {
                direction = vu::lqc2(sp + 0x30);
                const auto scale = t35vu::mfc1Qmtc2(25, load<float>(parameters + 0xc));
                direction = vu::mul<vu::XYZ>(direction, direction, vu::bc<0>(scale));
                vu::set(4, direction); vu::set(5, scale); vu::sqc2(sp + 0x20, direction);
                const float adjustment = ::ga2::fdivS((1000.f - distance) * 0.5f, 500.f);
                const float y = load<float>(sp + 0x24);
                if (load<float>(sp + 0x34) >= 0.f) {
                    const uint64_t initial = Libgcc_extendsfdf2(y);
                    const uint64_t converted = Libgcc_extendsfdf2(adjustment);
                    const uint64_t adjusted = Libgcc_adddf3(converted, 0x3fe0000000000000ull);
                    store<float>(sp + 0x24, Libgcc_truncdfsf2(Libgcc_adddf3(initial, adjusted)));
                } else {
                    store<float>(sp + 0x24, y - (adjustment + 0.5f));
                }
                normalize414(sp + 0x20);
                store<uint32_t>(data + 0x40, 1);
            }
        }
    }
    auto direction = vu::lqc2(sp + 0x20);
    const auto scale = t35vu::mfc1Qmtc2(25, load<float>(parameters + 0xc));
    direction = vu::mul<vu::XYZ>(direction, direction, vu::bc<0>(scale));
    vu::set(4, direction); vu::set(5, scale); vu::sqc2(sp + 0x20, direction);
    for (unsigned axis = 0; axis < 3; ++axis)
        store<float>(data + 0x14 + 4 * axis,
            load<float>(data + 8 + 4 * axis) + load<float>(sp + 0x20 + 4 * axis));
}
void live414(unsigned reg, uint32_t value) {
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], signed414(value));
}
}

// orig mugen-1 0x19ea10, eigou-1 0x1a3ed0, eigou-2 0x19f598; cluster C02366
// Update the launch direction, collision probe and impact marker.
// UNVERIFIED: aiming, collision, impact marker and callback registers require integrated comparison.
void C02366(gptr<void> self, float dt) {
    ::ga2::GuestFrame frame(0x160);
    for (unsigned i = 0; i < 7; ++i) w114::save(frame, 0x110 + 8 * i, 16 + i);
    w114::save(frame, 0x148, 31);
    const uint32_t sp = frame.addr(), data = self.addr + 0x60;
    auto *ctx = ::ga2::g_env.ctx;
    store<float>(sp + 0x150, ctx->f[20]); store<float>(sp + 0x158, ctx->f[21]);
    struct Restore414 {
        uint32_t sp;
        ~Restore414() {
            auto *ctx = ::ga2::g_env.ctx;
            for (unsigned i = 0; i < 7; ++i)
                ::ga2::abi::setScalarReg(ctx->r[16 + i], load<uint64_t>(sp + 0x110 + 8 * i));
            ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(sp + 0x148));
            ctx->f[20] = load<float>(sp + 0x150); ctx->f[21] = load<float>(sp + 0x158);
        }
    } restore{sp};
    ctx->f[21] = dt;
    live414(17, data); live414(22, self.addr);
    const uint32_t slotResult = Game_GetSlotResult(gptr<void>(load<uint32_t>(data + 0x20)));
    live414(21, slotResult);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t alternate = 0x24;
#else
    constexpr uint32_t alternate = 0x20;
#endif
    const uint32_t parameters = load<uint32_t>(data + 4) + (slotResult ? alternate : 8);
    live414(19, parameters);
    const uint32_t state = load<uint32_t>(data + 0x34);
    store<uint32_t>(data + 0x40, 0); store<uint32_t>(data + 0x30, state);
    if (state == 0) {
        if (prepareLaunch414(self.addr, parameters, sp, dt)) fire414(self.addr, parameters, sp, slotResult);
        return;
    }
    if (state == 1) {
        live414(18, sp + 0x20);
        aimProbe414(data, parameters, slotResult, sp);
        const uint32_t hit = hitProbe414(self.addr, parameters, sp);
        if (hit) positionHit414(data, hit, slotResult, sp);
        expireImpact414(self.addr, slotResult, dt);
        return;
    }
    store<float>(data + 0x28, load<float>(data + 0x28) - dt);
}
#endif
GA2_END_DISC_NS
