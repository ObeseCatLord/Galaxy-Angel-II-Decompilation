#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "game/w_t35_vu.h"
#include "game/w_t213_vu.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;
uint64_t signed414(uint32_t n) {
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(n)));
}
void live414(unsigned reg, uint32_t value);
uint32_t modelActive414(uint32_t model) {
    return Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model + 4)));
}
void voice414(uint32_t id, uint32_t position) {
    Game_UpdateVoiceReference_C01873(gptr<void>(id), signed414(position));
}
// Advance the two model animations and release the owner once both conditions are met.
void updateAnimation414(uint32_t self, float dt) {
    const uint32_t data = self + 0x60;
    uint32_t state = load<uint32_t>(data + 0x40);
    if (state != 2) {
        uint32_t model = load<uint32_t>(data + 8 + state * 4);
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(data + 8 + 4 * load<uint32_t>(data + 0x40))));
        state = load<uint32_t>(data + 0x40);
        if (!state) {
            const float progress = load<float>(data + 0x44) + dt;
            store<float>(data + 0x44, progress);
            Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(data + 0xc) + 4)), progress);
        }
        state = load<uint32_t>(data + 0x40);
        model = load<uint32_t>(data + 8 + state * 4);
        if (!modelActive414(model)) {
            if (!state) {
                ::ga2::g_env.ctx->f[20] = 0.f;
                Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(data + 8) + 4)), 0.f);
                Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(data + 8 + 4 * load<uint32_t>(data + 0x40)) + 4)), 1);
                store<float>(data + 0x44, 0.f);
            } else if (0.f <= load<float>(data + 0x28)) {
                Axl_SetFloat_4(gptr<void>(load<uint32_t>(model + 4)), 0.f);
                model = load<uint32_t>(data + 8 + 4 * load<uint32_t>(data + 0x40));
                Axl_SetWord_0(gptr<void>(load<uint32_t>(model + 4)), 1);
                store<uint32_t>(data + 0x40, 2);
            }
        }
    }
    if (!(load<float>(data + 0x28) <= 0.f)) return;
    state = load<uint32_t>(data + 0x40);
    if (!state) { state = 1; store<uint32_t>(data + 0x40, state); }
    if (state != 2 && modelActive414(load<uint32_t>(data + 0xc))) return;
    store<uint32_t>(load<uint32_t>(data + 0x30) + 0x398, 0);
    Common_QueueTreeOfWord30_C00090(gptr<void>(self));
}
// Once the initial effect has finished, create the two follow-up sprites and fade the beam.
bool beginBeam414(uint32_t self, uint32_t sp, float dt) {
    const uint32_t data = self + 0x60;
    const auto handles = t104::handleTable();
    if (HandleTable_GetValue(handles, load<uint32_t>(data + 0x60))) return false;
    live414(21, 0x510000); live414(16, kData_Word_NullHandleB_t222);
    const uint32_t empty = load<uint32_t>(kData_Word_NullHandleB_t222);
    if (load<uint32_t>(data + 0x68) == empty) {
        const uint32_t matrix = load<uint32_t>(data + 0x34);
        const uint32_t effect = Game_NewIndexedCloneSprite_C02404(0x73, signed414(matrix), 1, 0, 0.f, 0.f, 0.f).addr;
        store<uint32_t>(data + 0x68, load<uint32_t>(effect + 0x30));
        for (unsigned axis = 0; axis < 3; ++axis)
            store<uint32_t>(sp + 4 * axis, load<uint32_t>(data + 0x10 + 4 * axis));
        store<float>(sp + 0xc, 1.f);
        voice414(0x9f, sp);
    }
    if (load<uint32_t>(data + 0x64) == load<uint32_t>(kData_Word_NullHandleB_t222)) {
        const uint32_t effect = Game_NewIndexedCloneSprite_C02404(0x74,
            signed414(load<uint32_t>(data + 0x34)), 2, 0, 0.f, 0.f, 0.f).addr;
        store<uint32_t>(data + 0x64, load<uint32_t>(effect + 0x30));
    }
    const float remaining = load<float>(data + 0x28) - dt;
    store<uint32_t>(data + 0x3c, 1); store<float>(data + 0x28, remaining);
    const uint32_t params = load<uint32_t>(data + 4) + 8;
    float width = load<float>(params + 0x1c);
    store<float>(data + 0x2c, width);
    if (remaining < 1.5f) {
        width = width * ::ga2::fdivS(remaining, 1.5f);
        store<float>(data + 0x2c, width);
    }
    if (width < 0.f) width = 0.f;
    store<float>(data + 0x2c, width);
    ::ga2::g_env.ctx->f[20] = 0.f;
    return 0.f <= remaining;
}
// Construct the ray and apply the primary hit's damage and notification.
uint32_t primaryHit414(uint32_t data, uint32_t params, uint32_t sp, float dt, float &amount) {
    const uint32_t matrix = load<uint32_t>(data + 0x34), owner = load<uint32_t>(data + 0x30);
    ::ga2::store128(sp + 0x10, ::ga2::load128(matrix + 0x20));
    for (unsigned axis = 0; axis < 3; ++axis) {
        const float origin = load<float>(matrix + 0x30 + 4 * axis);
        const float direction = load<float>(sp + 0x10 + 4 * axis);
        store<float>(data + 0x10 + 4 * axis, origin + direction * 20.f);
    }
    store<float>(sp + 0x20, 0.f); store<float>(sp + 0x24, 0.f);
    store<float>(sp + 0x28, 1.f); store<float>(sp + 0x2c, 0.f);
    t35vu::multiplyRows(sp + 0x20, matrix, sp + 0x20, 1);
    t213vu::scale(sp + 0x20, ::ga2::floatFromBits(0x48127c00), sp + 0x20);
    for (unsigned axis = 0; axis < 3; ++axis) {
        const float start = load<float>(data + 0x10 + 4 * axis);
        const float end = start + load<float>(sp + 0x20 + 4 * axis);
        store<float>(data + 0x1c + 4 * axis, end);
        store<float>(sp + 0x30 + 4 * axis, start);
        store<float>(sp + 0x40 + 4 * axis, end);
    }
    store<float>(sp + 0x3c, 1.f); store<float>(sp + 0x4c, 1.f);
    store<uint32_t>(sp + 0x50, 0); store<uint32_t>(sp + 0x54, load<uint32_t>(owner + 0x168));
    store<uint32_t>(sp + 0x58, 0); store<float>(sp + 0x5c, 0.f);
    store<uint32_t>(sp + 0x60, 2); store<uint32_t>(sp + 0x64, 1);
    store<uint32_t>(sp + 0x68, 1); store<uint32_t>(sp + 0x6c, 1);
    store<uint32_t>(sp + 0x70, 0); store<uint32_t>(sp + 0x74, 0);
    const float base = ::ga2::fdivS(static_cast<float>(load<int32_t>(params + 0xc)), load<float>(params + 0x10));
    amount = (base * dt) * ::ga2::fdivS(load<float>(data + 0x2c), load<float>(params + 0x1c));
    ::ga2::g_env.ctx->f[23] = amount;
    store<int32_t>(sp + 0x50, ::ga2::cvtWS(amount));
    const uint32_t game = load<uint32_t>(kData_Ptr_GameSystem_t196);
    live414(16, 1); live414(17, kData_Ptr_GameSystem_t196); live414(22, 0x2f0000);
    const uint32_t hit = Game_FindIntersectedSlot_C01653(gptr<void>(game), gptr<void>(sp + 0x30)).addr;
    live414(20, hit);
    if (!hit) {
        if (!load<uint32_t>(data + 0x40)) store<uint32_t>(data + 0x40, 1);
        return 0;
    }
    if (load<uint32_t>(hit + 0x16c) != 0x14) {
        store<uint32_t>(sp + 0xa0, load<uint32_t>(hit + 0x168));
        store<uint32_t>(sp + 0xa4, load<uint32_t>(sp + 0x50));
        store<uint32_t>(sp + 0xa8, load<uint32_t>(sp + 0x54));
        store<uint32_t>(sp + 0xac, load<uint32_t>(sp + 0x58));
        store<uint32_t>(sp + 0xb0, 0);
        Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)), gptr<void>(sp + 0xa0));
    }
    (void)Game_UpdateRaySphereOffset_C03180(gptr<void>(data), gptr<void>(hit), gptr<const void>(sp + 0x30));
    const uint32_t slot = load<uint32_t>(hit + 8) + 0x38;
    const uint32_t adjusted = hit + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
    ::ga2::call<void(gptr<void>)>(load<uint32_t>(slot + 4), gptr<void>(adjusted));
    if (load<int32_t>(hit + 0x208) <= 0) {
        const uint32_t currentMatrix = load<uint32_t>(data + 0x34);
        for (unsigned row = 0; row < 4; ++row)
            ::ga2::store128(sp + 0xc0 + 16 * row, ::ga2::load128(currentMatrix + 16 * row));
        for (unsigned axis = 0; axis < 3; ++axis)
            store<uint32_t>(sp + 0xf0 + 4 * axis, load<uint32_t>(data + 0x1c + 4 * axis));
        (void)Game_NewIndexedCloneSprite_C02403(0x75, gptr<const void>(sp + 0xc0), 0, 1, 1, 0.f, 0.f, 0.f);
    }
    return hit;
}
// Build or remove the beam sprite and orient its matrix from the hit point.
void updateBeamVisual414(uint32_t data, uint32_t hit, uint32_t sp) {
    if (!hit) {
        const uint32_t handle = load<uint32_t>(data + 0x6c);
        if (handle != load<uint32_t>(kData_Word_NullHandleB_t222)) {
            const auto table = t104::handleTable();
            Common_QueueTreeOfHandle_C00102(signed414(table.addr), handle);
            store<uint32_t>(data + 0x6c, load<uint32_t>(kData_Word_NullHandleB_t222));
        }
        return;
    }
    live414(16, data + 0x6c); live414(19, data + 0x70);
    if (load<uint32_t>(data + 0x6c) == load<uint32_t>(kData_Word_NullHandleB_t222)) {
        const uint32_t sprite = Game_NewIndexedCloneSprite_C02404(0x76, signed414(data + 0x70), 2, 1, 0.f, 0.f, 0.f).addr;
        store<uint32_t>(data + 0x6c, load<uint32_t>(sprite + 0x30));
        voice414(0x6b, load<uint32_t>(data + 0x34) + 0x30);
    }
    for (unsigned axis = 0; axis < 3; ++axis)
        store<uint32_t>(sp + 0x110 + 4 * axis, load<uint32_t>(data + 0x1c + 4 * axis));
    store<float>(sp + 0x11c, 1.f);
    Game_ComputeObjectPoint(gptr<void>(hit), gptr<void>(data + 0xa0));
    auto endpoint = vu::lqc2(sp + 0x110), point = vu::lqc2(data + 0xa0);
    endpoint = vu::sub<vu::XYZW>(endpoint, endpoint, point);
    vu::set(4, endpoint); vu::set(5, point); vu::sqc2(sp + 0x100, endpoint);
    const float distance = t213vu::length(sp + 0x100);
    const float scale = ::ga2::fdivS(distance, 50.f);
    ::ga2::g_env.ctx->f[20] = scale;
    if (0.f < t213vu::length(sp + 0x100)) {
        (void)Libc_memset(gptr<void>(sp + 0x120), 0, 0x10);
        store<float>(sp + 0x124, -1.f);
        ::ga2::store128(data + 0x90, ::ga2::load128(sp + 0x100));
        t213vu::cross(sp + 0x100, sp + 0x120, data + 0x70);
        t213vu::cross(data + 0x70, data + 0x90, data + 0x80);
        t213vu::normalize(data + 0x70); t213vu::normalize(data + 0x80); t213vu::normalize(data + 0x90);
    }
    t213vu::scale(data + 0x70, scale, data + 0x70);
    t213vu::scale(data + 0x80, scale, data + 0x80);
    t213vu::scale(data + 0x90, scale, data + 0x90);
}
// Transpose the rigid rotation and transform its translation for local-space tests.
void invertMatrix414(uint32_t source, uint32_t destination) {
    const __m128i r0 = ::ga2::load128(source), r1 = ::ga2::load128(source + 0x10);
    const __m128i r2 = ::ga2::load128(source + 0x20);
    auto v4 = vu::lqc2(source + 0x30), v5 = vu::move<vu::XYZW>(vu::reg(5), v4);
    v4 = vu::sub<vu::XYZ>(v4, v4, v4);
    const auto zero = vu::move<vu::XYZW>(vu::reg(9), v4);
    const __m128i r3 = vu::qmfc2(v4);
    const __m128i lo01 = _mm_unpacklo_epi32(r0, r1), hi01 = _mm_unpackhi_epi32(r0, r1);
    const __m128i lo23 = _mm_unpacklo_epi32(r2, r3), hi23 = _mm_unpackhi_epi32(r2, r3);
    const __m128i c0 = _mm_unpacklo_epi64(lo01, lo23), c1 = _mm_unpackhi_epi64(lo01, lo23);
    const __m128i c2 = _mm_unpacklo_epi64(hi01, hi23);
    const auto v6 = vu::qmtc2(c0), v7 = vu::qmtc2(c1), v8 = vu::qmtc2(c2);
    auto acc = vu::mula<vu::XYZ>(vu::acc(), v6, vu::bc<0>(v5));
    acc = vu::madda<vu::XYZ>(acc, v7, vu::bc<1>(v5));
    v4 = vu::madd<vu::XYZ>(v4, acc, v8, vu::bc<2>(v5));
    v4 = vu::sub<vu::XYZ>(v4, zero, v4);
    vu::set(4, v4); vu::set(5, v5); vu::set(6, v6); vu::set(7, v7);
    vu::set(8, v8); vu::set(9, zero); vu::setAcc(acc);
    ::ga2::store128(destination, c0); ::ga2::store128(destination + 0x10, c1);
    ::ga2::store128(destination + 0x20, c2); vu::sqc2(destination + 0x30, v4);
}
// Probe each live neighbouring slot in the owner's record list.
void updateArea414(uint32_t data, uint32_t primary, uint32_t sp, float amount) {
    const uint32_t game = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t owner = load<uint32_t>(data + 0x30);
    uint32_t cursor = game + 0x904 + load<uint32_t>(owner + 0x174) * 100u;
    if (load<int8_t>(cursor) < 0) return;
    ::ga2::g_env.ctx->f[22] = 100.f;
    do {
        const int32_t index = load<int8_t>(cursor);
        const uint32_t candidate = Game_GetTableWord174(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)), index);
        if (candidate && candidate != primary && load<uint32_t>(candidate + 0x3ec) && load<int32_t>(candidate + 0x208) > 0) {
            invertMatrix414(load<uint32_t>(data + 0x34), sp + 0x150);
            t35vu::multiplyRows(candidate + 0x190, sp + 0x150, sp + 0x140, 1);
            ::ga2::g_env.ctx->f[21] = 1.f;
            for (unsigned axis = 0; axis < 3; ++axis)
                store<uint32_t>(sp + 0x130 + 4 * axis, load<uint32_t>(data + 0x1c + 4 * axis));
            store<float>(sp + 0x13c, 1.f);
            t35vu::multiplyRows(sp + 0x130, sp + 0x150, sp + 0x130, 1);
            const float z = load<float>(sp + 0x148);
            if (z < load<float>(sp + 0x138) && 0.f < z) {
                store<float>(sp + 0x148, 0.f);
                const float distance = t213vu::length(sp + 0x140);
                ::ga2::g_env.ctx->f[20] = distance;
                const float radius = Game_GetFloatByState16C(gptr<void>(candidate)) * load<float>(candidate + 0x964) + 3000.f;
                if (distance < radius) {
                    for (unsigned axis = 0; axis < 3; ++axis) {
                        const float position = load<float>(candidate + 0x190 + 4 * axis);
                        store<float>(sp + 0x30 + 4 * axis, position - 100.f);
                        store<float>(sp + 0x40 + 4 * axis, position);
                    }
                    store<float>(sp + 0x3c, 1.f); store<float>(sp + 0x4c, 1.f);
                    const float strength = amount * ::ga2::fdivS(3000.f - distance, 3000.f);
                    store<int32_t>(sp + 0x50, ::ga2::cvtWS(strength));
                    const uint32_t target = Game_FindIntersectedSlot_C01653(
                        gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)), gptr<void>(sp + 0x30)).addr;
                    if (target && load<uint32_t>(target + 0x16c) != 0x14) {
                        store<uint32_t>(sp + 0x190, load<uint32_t>(target + 0x168));
                        store<uint32_t>(sp + 0x194, load<uint32_t>(sp + 0x50));
                        store<uint32_t>(sp + 0x198, load<uint32_t>(sp + 0x54));
                        store<uint32_t>(sp + 0x19c, load<uint32_t>(sp + 0x58));
                        store<uint32_t>(sp + 0x1a0, 0);
                        Game_TransferSlotAmount_C01654(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)), gptr<void>(sp + 0x190));
                    }
                }
            }
        }
        ++cursor;
    } while (load<int8_t>(cursor) >= 0);
}
void live414(unsigned reg, uint32_t value) {
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], signed414(value));
}
}

// orig eigou-1 0x1e7df8; cluster C03181
// Update the beam, nearby hit probes, sprites and owner animation.
// UNVERIFIED: collision, local-space area effects and nested live-register state need integrated comparison.
void C03181(gptr<void> self, float dt) {
    ::ga2::GuestFrame frame(0x240);
    for (unsigned i = 0; i < 8; ++i) w114::save(frame, 0x1c0 + 8 * i, 16 + i);
    w114::save(frame, 0x200, 30); w114::save(frame, 0x208, 31);
    const uint32_t sp = frame.addr(), data = self.addr + 0x60;
    auto *ctx = ::ga2::g_env.ctx;
    for (unsigned i = 0; i < 5; ++i) store<float>(sp + 0x210 + 8 * i, ctx->f[20 + i]);
    struct Restore414 {
        uint32_t sp;
        ~Restore414() {
            auto *ctx = ::ga2::g_env.ctx;
            for (unsigned i = 0; i < 8; ++i)
                ::ga2::abi::setScalarReg(ctx->r[16 + i], load<uint64_t>(sp + 0x1c0 + 8 * i));
            ::ga2::abi::setScalarReg(ctx->r[30], load<uint64_t>(sp + 0x200));
            ::ga2::abi::setScalarReg(ctx->r[31], load<uint64_t>(sp + 0x208));
            for (unsigned i = 0; i < 5; ++i) ctx->f[20 + i] = load<float>(sp + 0x210 + 8 * i);
        }
    } restore{sp};
    ctx->f[24] = dt;
    store<uint32_t>(sp + 0x1b0, self.addr);
    live414(18, data);
    live414(19, load<uint32_t>(data + 4) + 8);
    const uint32_t owner = load<uint32_t>(data + 0x30);
    if (!load<uint32_t>(owner + 0x160)) return;
    if (!load<uint32_t>(owner + 0x398)) Common_QueueTreeOfWord30_C00090(self);
    if (load<uint32_t>(data + 0xb0)) {
        C01941(gptr<void>(load<uint32_t>(data + 0x30)), 0x1b);
        store<uint32_t>(data + 0xb0, 0);
    }
    live414(23, 0x2e0000); live414(17, 0x2e0a40);
    if (beginBeam414(self.addr, sp, dt)) {
        const uint32_t params = load<uint32_t>(data + 4) + 8;
        float amount = 0.f;
        const uint32_t hit = primaryHit414(data, params, sp, dt, amount);
        updateBeamVisual414(data, hit, sp);
        updateArea414(data, hit, sp, amount);
    }
    updateAnimation414(self.addr, dt);
}
#endif
GA2_END_DISC_NS
