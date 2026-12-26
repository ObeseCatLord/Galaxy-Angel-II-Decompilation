#include "ga2gen.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/vu0.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
constexpr uint32_t frameBase = kStack - (GA2_FAMILY_IS(A) ? 0xe0u : 0xc0u);
constexpr uint32_t point = frameBase + (GA2_FAMILY_IS(A) ? 0x80u : 0x90u);
constexpr uint32_t self = 0x00900000u;
constexpr uint32_t object = 0x00910000u;
constexpr uint32_t game = 0x00920000u;
constexpr uint32_t table = 0x00930000u;
constexpr uint32_t entries = 0x00931000u;
constexpr uint32_t view = 0x00932000u;
constexpr uint32_t effect = 0x00933000u;
constexpr uint32_t selected = 0x00934000u;
constexpr uint32_t handleTable = 0x00935000u;
constexpr uint32_t gameSlots[5] = {0x2cca6cu, 0x2e8fbcu, 0x2ce58cu, 0x2f7070u, 0x2ea06cu};
constexpr uint32_t tableSlots[5] = {0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};
constexpr uint32_t stateOffsets[5] = {0x448u, 0x450u, 0x448u, 0x4f0u, 0x450u};
constexpr uint32_t originOffsets[5] = {0x180u, 0x190u, 0x180u, 0x190u, 0x190u};
constexpr uint32_t counterOffsets[5] = {0xac8u, 0xc98u, 0xac8u, 0xd98u, 0xc98u};
constexpr uint32_t aliveOffsets[5] = {0x6a0u, 0x6a0u, 0x6a0u, 0x764u, 0x6a0u};
constexpr uint32_t slotScaleOffsets[5] = {0u, 0x2e4u, 0u, 0x2f8u, 0x2e4u};

void putFloat(uint32_t p, float f) { put32(p, floatBitsOf(f)); }
float getFloat(uint32_t p) { return floatOf(get32(p)); }
void setup(bool guest, Env &env)
{
    (void)guest;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);

    put32(self + 0x8cu, object);
    put32(self + 0x90u, effect);
    put32(self + 0x30u, 0u); // C00090 resolves no handle and performs no queue operation.
    putFloat(self + 0x70u, 2.0f); putFloat(self + 0x74u, -1.0f);
    putFloat(self + 0x7cu, 321.0f); putFloat(self + 0x80u, 242.0f);
    putFloat(self + 0x88u, 4.0f); putFloat(self + 0x94u, 0.5f);
    putFloat(self + 0x98u, -0.25f); putFloat(self + 0x9cu, 1.25f);

    put32(gameSlots[GA2_DISC], game);
    put32(tableSlots[GA2_DISC], table);
    put32(table + 0x0cu, entries);
    put32(entries + 6u * 4u, view); // Camera index matches the selected game mode.
    put32(game + stateOffsets[GA2_DISC], 6u);
    if (GA2_FAMILY_IS(A)) put32(game + 0x448u, 6u); // unsupported mode: C06807 returns zero before probing.
    put32(game + 0x174u, selected); // C06807 owner lookup for the no-hit request.
    put32(game + 0x178u, selected); // C01653 reads slot zero before its state-6 no-hit return.
    put32(game + aliveOffsets[GA2_DISC], 0u);
    putFloat(selected + slotScaleOffsets[GA2_DISC], 1.0f);
    putFloat(selected + 0x278u, 1.0f);

    // Identity matrix at view + 0x60, with camera z at +0xbc.
    for (unsigned row = 0; row < 4; ++row)
        for (unsigned col = 0; col < 4; ++col)
            putFloat(view + 0x60u + row * 16u + col * 4u, row == col ? 1.0f : 0.0f);
    putFloat(view + 0xbcu, 2.0f);
    const uint32_t origin = object + originOffsets[GA2_DISC];
    putFloat(origin, 10.0f); putFloat(origin + 4u, 20.0f); putFloat(origin + 8u, 30.0f); putFloat(origin + 12u, 1.0f);
    put32(object + 0x168u, 0u);
    put32(object + counterOffsets[GA2_DISC], 9u);
    putFloat(effect + 0x14u, 3.0f);
    put32(effect + (GA2_FAMILY_IS(A) ? 0x84u : 0xb4u), 0u);
    put32(effect + (GA2_FAMILY_IS(A) ? 0x90u : 0xc0u), 0u);
    put32(kData_Word_C00090_HandleTable_t131, handleTable);
}

void earlyStep(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(self + 0x8cu, object);
    putFloat(self + 0x70u, 2.0f); putFloat(self + 0x74u, -1.0f);
    putFloat(self + 0x88u, 10.0f); putFloat(self + 0x94u, 0.5f);
    putFloat(self + 0x98u, -0.25f); putFloat(self + 0x9cu, 1.25f);
    env.ctx.fcr31 |= 0x00800000u;
    invoke<&C02230>(env, guest, kAddr_C02230, 0.25f, gptr<void>(self));
    GA2T_CHECK((env.ctx.fcr31 & 0x00800000u) == 0u);
    GA2T_CHECK(getFloat(frameBase) == 0.5f && getFloat(frameBase + 4u) == -0.25f);
    GA2T_CHECK(get32(self + 0x64u) == floatBitsOf(2.0f));
    GA2T_CHECK(get32(self + 0x68u) == floatBitsOf(-1.0f));
    GA2T_CHECK(get32(self + 0x70u) == floatBitsOf(2.5f));
    GA2T_CHECK(get32(self + 0x74u) == floatBitsOf(-1.25f));
    GA2T_CHECK(get32(self + 0x88u) == floatBitsOf(5.0f));
    GA2T_CHECK(get32(self + 0x9cu) == floatBitsOf(1.5f));
    GA2T_CHECK(!guest || env.preserved());
}

void noHitProbe(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    setup(guest, env);
    const uint32_t original20 = floatBitsOf(env.ctx.f[20]);
    const uint32_t original21 = floatBitsOf(env.ctx.f[21]);
    put32(frameBase + 0x4cu, 0xffffffffu);
    put32(frameBase + 0x64u, 0xffffffffu);
    put32(point + 4u, 0xffffffffu);
    put32(point + 8u, 0xffffffffu);
    put32(point + 12u, 0xffffffffu);
    invoke<&C02230>(env, guest, kAddr_C02230, 0.25f, gptr<void>(self));

    GA2T_CHECK(getFloat(self + 0x64u) == 2.0f && getFloat(self + 0x68u) == -1.0f);
    GA2T_CHECK(getFloat(self + 0x70u) == 2.5f && getFloat(self + 0x74u) == -1.25f);
    GA2T_CHECK(getFloat(self + 0x88u) == 2.0f && getFloat(self + 0x9cu) == 1.5f);
    GA2T_CHECK(get32(object + counterOffsets[GA2_DISC]) == 8u);
    GA2T_CHECK(getFloat(frameBase) == 0.5f && getFloat(frameBase + 4u) == -0.25f);
    GA2T_CHECK(get32(frameBase + 0x4cu) == 0u);
    if (GA2_DISC_IS(EIGOU_1)) GA2T_CHECK(get32(frameBase + 0x64u) == 0u);
    GA2T_CHECK(getFloat(point) == 11.0f && getFloat(point + 4u) == 22.0f);
    GA2T_CHECK(getFloat(point + 8u) == 32.0f && getFloat(point + 12u) == 0.0f);
    GA2T_CHECK(getFloat(frameBase + 0x30u) == 11.0f && getFloat(frameBase + 0x34u) == 22.0f);
    GA2T_CHECK(getFloat(frameBase + 0x38u) == 32.0f && getFloat(frameBase + 0x3cu) == 1.0f);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == original20 && floatBitsOf(env.ctx.f[21]) == original21);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW429C02230()
{
    const int before = ::ga2test::counters().failures;
    earlyStep(false); earlyStep(true);
    noHitProbe(false); noHitProbe(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW429C02230);
}
GA2_END_DISC_NS
