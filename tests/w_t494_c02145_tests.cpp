#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t12.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self = 0x00940000u;
constexpr uint32_t target = 0x00941000u;
constexpr uint32_t replacement = 0x00942000u;
constexpr uint32_t stale = 0x00943000u;
constexpr uint32_t child = 0x00944000u;
constexpr uint32_t entries = 0x00946000u;
constexpr uint32_t game = 0x00947000u;
constexpr uint32_t config = 0x00948000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry = 0x0018ede8u;
constexpr uint32_t targetOff = 0x364u, previousOff = 0x360u;
constexpr uint32_t validAOff = 0x184u, validBOff = 0x3ecu, countOff = 0x208u;
constexpr uint32_t stateOff = 0x354u, clearOff = 0x36cu, randomOff = 0x238u, resetOff = 0x240u;
constexpr uint32_t vectorOff = 0x3d8u, minOff = 0x3d4u, maxOff = 0x3d0u;
constexpr uint32_t targetForEmitterOff = 0x360u, gameSlot = 0x2f7070u, scaleOff = 0x7c0u;
constexpr uint32_t randomPairOff = 0x3f8u;
#else
constexpr uint32_t entry = GA2_DISC_IS(MUGEN_1) ? 0x0018cb80u : 0x0018d6a0u;
constexpr uint32_t targetOff = 0x344u, previousOff = 0x340u;
constexpr uint32_t validAOff = 0x3bcu, validBOff = 0u, countOff = 0x204u;
constexpr uint32_t stateOff = 0x334u, clearOff = 0x348u, randomOff = 0x22cu, resetOff = 0x234u;
constexpr uint32_t vectorOff = 0x3a8u, minOff = 0x3a4u, maxOff = 0x3a0u;
constexpr uint32_t targetForEmitterOff = 0x340u;
constexpr uint32_t gameSlot = GA2_DISC_IS(MUGEN_1) ? 0x2e8fbcu : 0x2ea06cu;
constexpr uint32_t scaleOff = 0x6e0u, randomPairOff = 0x3c8u;
#endif
uint32_t callbackTarget;
void callbackEffect(unsigned stub, R5900Context *)
{
    if (stub == 0u && callbackTarget != 0u)
        put32(self + targetOff, callbackTarget);
}
void seedBase(Env &env)
{
    clearArena();
    env.prepare();
    stubs().reset();
    std::memset(mem(self), 0, 0x500u);
    std::memset(mem(target), 0, 0x500u);
    std::memset(mem(replacement), 0, 0x500u);
    std::memset(mem(stale), 0, 0x500u);
    put32(self + 0x08u, child);
    put32(self + targetOff, target);
    put32(self + previousOff, 0u);
    put32(self + stateOff, 9u);
    put32(self + clearOff, 0x12345678u);
    put32(self + resetOff, 0xabcdef01u);
    put32(self + randomOff, 0u);
    put32(target + validAOff, 1u);
#if GA2_DISC_IS(EIGOU_1)
    put32(target + validBOff, 1u);
#endif
    put32(target + countOff, 0u);
    put32(self + vectorOff + 4u, entries);
    put32(self + vectorOff + 8u, entries); // real C02164 empty-vector early return
    // The listing reads the thunk pair directly at child+0x28 (halfword adjust, function at +4);
    // there is no vtable indirection at child+0.
    put16(child + 0x28u, static_cast<uint16_t>(-12));
    put32(child + 0x2cu, stubAddress(0));
    stubs().results[0] = {0u};
    callbackTarget = 0u;
}
void frameChecks(Env &env, uint32_t entrySp, float savedF20)
{
    GA2T_CHECK(get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(get64(entrySp - 0x20u) == pattern(16u));
    GA2T_CHECK(get64(entrySp - 0x18u) == kReturn);
    GA2T_CHECK(get32(entrySp - 0x10u) == floatBitsOf(savedF20));
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == floatBitsOf(savedF20));
    GA2T_CHECK(env.preserved());
}
void callbackChecks(float dt)
{
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u) {
        const auto &seen = stubs().seen[0];
        GA2T_CHECK(seen.stub == 0u);
        GA2T_CHECK(seen.a0 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(self - 12u))));
        GA2T_CHECK(seen.f12 == floatBitsOf(dt));
        GA2T_CHECK(seen.sp == kStack - 0x20u - (seen.ra == 0x10u ? kCalloutGap : 0u));
    }
}
void resetWithoutRandom(bool guest)
{
    Env env; if (!env.ok) return;
    seedBase(env);
    put32(self + targetOff, 0u);
    put32(self + randomOff, 0u);
    const float f20 = env.ctx.f[20];
    const uint32_t sp = static_cast<uint32_t>(get(env.ctx, 29u));
    (void)invoke<&CUnit_vfn_10_C02145>(env, guest, entry, 0.375f, gptr<void>(self));
    GA2T_CHECK(get32(self + stateOff) == 0u);
    // The reset arm never writes clearOff in any of the three listings.
    GA2T_CHECK(get32(self + clearOff) == 0x12345678u);
    GA2T_CHECK(get32(self + targetOff) == self && get32(self + previousOff) == self);
    GA2T_CHECK(get32(self + resetOff) == 0u);
    GA2T_CHECK(stubs().seen.empty());
    frameChecks(env, sp, f20);
}
void invalidTargetWithoutRandom(bool guest)
{
    Env env; if (!env.ok) return;
    for (uint32_t why = 1u; why <= (GA2_DISC_IS(EIGOU_1) ? 2u : 1u); ++why) {
        seedBase(env);
        put32(self + randomOff, 0u);
        if (why == 1u) put32(target + validAOff, 0u);
#if GA2_DISC_IS(EIGOU_1)
        if (why == 2u) put32(target + validBOff, 0u);
#endif
        const float f20 = env.ctx.f[20];
        const uint32_t sp = static_cast<uint32_t>(get(env.ctx, 29u));
        (void)invoke<&CUnit_vfn_10_C02145>(env, guest, entry, 0.5f, gptr<void>(self));
        GA2T_CHECK(get32(self + stateOff) == 0u);
        GA2T_CHECK(get32(self + targetOff) == self && get32(self + previousOff) == self);
        GA2T_CHECK(stubs().seen.empty());
        frameChecks(env, sp, f20);
    }
}
void randomReset(bool guest)
{
    Env env; if (!env.ok) return;
    seedBase(env);
    put32(self + targetOff, 0u);
    put32(self + randomOff, 1u);
    put32(self + randomPairOff, floatBitsOf(1.25f));
    const uint32_t state = kData_RngState_7fd890;
    for (uint32_t i = 0; i < 0x210u; ++i)
        put32(state + 4u * i, 0x01000000u * (i + 1u) + 0x35u * i);
    constexpr uint32_t pos = 5u;
    put32(state, pos);
    const uint32_t draw = get32(state + 4u * (pos + 2u)) >> 1u;
    const float second = static_cast<float>(draw & 0xfu) * floatOf(0x3dcccccCu) + 1.5f;
    const float first = 1.25f + floatOf(0x358637bdu);
    const float f20 = env.ctx.f[20];
    const uint32_t sp = static_cast<uint32_t>(get(env.ctx, 29u));
    (void)invoke<&CUnit_vfn_10_C02145>(env, guest, entry, 0.5f, gptr<void>(self));
    GA2T_CHECK(get32(self + stateOff) == 0u && get32(self + targetOff) == self);
    GA2T_CHECK(get32(self + randomPairOff) == floatBitsOf(first));
    GA2T_CHECK(get32(self + randomPairOff + 4u) == floatBitsOf(second));
    GA2T_CHECK(get32(state) == pos + 1u);
    GA2T_CHECK(stubs().seen.empty());
    frameChecks(env, sp, f20);
}
void retargetAfterCallback(bool guest)
{
    Env env; if (!env.ok) return;
    seedBase(env);
    put32(self + previousOff, stale);
    put32(stale + validAOff, 0u); // forces the post-callback delay-slot reload of targetOff
    put32(replacement + validAOff, 1u);
#if GA2_DISC_IS(EIGOU_1)
    put32(replacement + validBOff, 1u);
#endif
    put32(replacement + countOff, 0u);
    callbackTarget = replacement;
    stubs().effect = &callbackEffect;
    const float f20 = env.ctx.f[20];
    const uint32_t sp = static_cast<uint32_t>(get(env.ctx, 29u));
    (void)invoke<&CUnit_vfn_10_C02145>(env, guest, entry, 0.625f, gptr<void>(self));
    callbackChecks(0.625f);
    GA2T_CHECK(get32(self + stateOff) == 4u);
    GA2T_CHECK(get32(self + clearOff) == 0u);
    GA2T_CHECK(get32(self + targetOff) == replacement);
    GA2T_CHECK(get32(self + previousOff) == replacement);
    frameChecks(env, sp, f20);
}
void keepLivePositiveCount(bool guest, bool hasPrevious)
{
    Env env; if (!env.ok) return;
    seedBase(env);
    put32(target + countOff, 2u);
    if (hasPrevious) put32(self + previousOff, target);
    put32(self + stateOff, 7u);
    put32(self + clearOff, 0x87654321u);
    const float f20 = env.ctx.f[20];
    const uint32_t sp = static_cast<uint32_t>(get(env.ctx, 29u));
    (void)invoke<&CUnit_vfn_10_C02145>(env, guest, entry, 0.25f, gptr<void>(self));
    callbackChecks(0.25f);
    GA2T_CHECK(get32(self + stateOff) == (hasPrevious ? 7u : 4u));
    GA2T_CHECK(get32(self + clearOff) == (hasPrevious ? 0x87654321u : 0u));
    GA2T_CHECK(get32(self + previousOff) == target);
    frameChecks(env, sp, f20);
}
void realEmitterCallee(bool guest)
{
    Env env; if (!env.ok) return;
    seedBase(env);
    put32(self + targetForEmitterOff, target);
    put32(self + vectorOff + 8u, entries + 0x18u);
    put32(self + minOff, floatBitsOf(0.0f));
    put32(self + maxOff, floatBitsOf(20.0f));
    put32(self + 0x388u, 0u);
    put32(self + 0x3a0u, floatBitsOf(20.0f));
    put32(target + 0x16cu, GA2_DISC_IS(EIGOU_1) ? 0x14u : 0x0au);
    put32(target + scaleOff, floatBitsOf(0.0f));
    put32(target + 0x190u, floatBitsOf(0.0f));
    put32(target + 0x194u, floatBitsOf(0.0f));
    put32(target + 0x198u, floatBitsOf(0.0f));
    put32(self + 0x190u, floatBitsOf(5.0f));
    put32(self + 0x194u, floatBitsOf(0.0f));
    put32(self + 0x198u, floatBitsOf(0.0f));
    put32(gameSlot, game);
#if GA2_DISC_IS(EIGOU_1)
    put32(game + 0xea4u, config);
#else
    put32(game + 0xcb8u, config);
#endif
    put32(config + 4u, 0u);
    put32(entries + 4u, child); // positive timer takes the no-emission update branch
    put32(entries + 8u, 0u);
    put32(entries + 0x10u, floatBitsOf(1.0f));
    const float f20 = env.ctx.f[20];
    const uint32_t sp = static_cast<uint32_t>(get(env.ctx, 29u));
    (void)invoke<&CUnit_vfn_10_C02145>(env, guest, entry, 0.25f, gptr<void>(self));
    GA2T_CHECK(get32(entries + 0x10u) == floatBitsOf(0.75f));
    callbackChecks(0.25f);
    GA2T_CHECK(get32(self + stateOff) == 4u);
    GA2T_CHECK(get32(self + previousOff) == target);
    frameChecks(env, sp, f20);
}
}
int runW494C02145()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        resetWithoutRandom(guest);
        invalidTargetWithoutRandom(guest);
        randomReset(guest);
        retargetAfterCallback(guest);
        keepLivePositiveCount(guest, false);
        keepLivePositiveCount(guest, true);
        realEmitterCallee(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW494C02145);
}
#endif
GA2_END_DISC_NS
