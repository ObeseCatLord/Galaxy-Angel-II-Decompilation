#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "w_t115_support.h"

#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self = 0x900000u, game = 0x910000u, camera = 0x920000u;
constexpr uint32_t fieldA = 0x930000u, tableA = 0x931000u, fieldB = 0x940000u, tableB = 0x941000u;
constexpr uint32_t firstOut = 0x950000u, secondOut = 0x951000u, vectorWord = 0x960000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x1a7258u, kIndex = 0x544u, kPosition = 0x180u, kCameraField = 0x624u, kTable = 0x174u, kState = 0x448u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x1b4b90u, kIndex = 0x554u, kPosition = 0x190u, kCameraField = 0x684u, kTable = 0x178u, kState = 0x450u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x1a8cf8u, kIndex = 0x544u, kPosition = 0x180u, kCameraField = 0x624u, kTable = 0x174u, kState = 0x448u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x1ba648u, kIndex = 0x5fcu, kPosition = 0x190u, kCameraField = 0x764u, kTable = 0x178u, kState = 0x4f0u;
#else
constexpr uint32_t kEntry = 0x1b5728u, kIndex = 0x554u, kPosition = 0x190u, kCameraField = 0x684u, kTable = 0x178u, kState = 0x450u;
#endif
uint32_t replacementField = 0u;
void reloadField(unsigned stub, R5900Context *)
{
    if (stub == 0u && replacementField != 0u)
        put32(camera + kCameraField, replacementField);
}

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    put32(kData_GamePtr_2cca6c, game);
    put32(game + kIndex, 1u);
    put32(game + kTable + 4u, camera);
    put32(game + kState, 0u);
    put32(self + 0x140u, 0u); // C01844 sees an unchanged cached state and returns without resetting the model pair.
    put32(camera + kCameraField, fieldA);
    const std::array<uint32_t, 4> vec{0x41200000u, 0xc1200000u, 0x42f60000u, 0x3f800000u};
    for (unsigned i = 0; i != vec.size(); ++i)
        put32(camera + kPosition + 4u * i, vec[i]);
    vtableSlot(fieldA, tableA, 0x60u, -8, stubAddress(0));
    vtableSlot(fieldA, tableA, 0x68u, 12, stubAddress(1));
    vtableSlot(fieldB, tableB, 0x68u, -16, stubAddress(1));
    replacementField = fieldB;
    stubs().effect = &reloadField;
    stubs().results[0] = {firstOut};
    put32(firstOut, 1u);
    put32(secondOut, 0x3f800000u);
}

void checkFrame(const Seen &call, uint32_t expectedA0, unsigned expectedStub, unsigned ordinal)
{
    GA2T_CHECK(call.stub == expectedStub);
    GA2T_CHECK(call.a0 == expectedA0);
    const bool bridge = call.ra == 0x10u;
    constexpr uint32_t returns[]{0x64u,0x8cu,0xb8u};
    GA2T_CHECK(bridge || call.ra == kEntry + returns[ordinal]);
    const uint32_t frame = kStack - 0x30u;
    GA2T_CHECK(call.sp + (bridge ? kCalloutGap : 0u) == frame);
    auto saved = [&](unsigned i) { return bridge ? call.frame[i] : get64(frame + 8u*i); };
    GA2T_CHECK(saved(0) == pattern(16u));
    GA2T_CHECK(saved(1) == pattern(17u));
    GA2T_CHECK(saved(2) == pattern(18u));
    GA2T_CHECK(saved(3) == kReturn);
    GA2T_CHECK(static_cast<uint32_t>(saved(4)) == 0x3f000014u);
    GA2T_CHECK(call.f20 == 0x3f800000u);
}

void cameraHooks(bool guest, uint32_t firstWord, uint32_t secondWord, unsigned expectedSecondCalls, bool expectStore)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env);
    put32(firstOut, firstWord);
    put32(secondOut, secondWord);
    stubs().results[0] = {firstOut};
    stubs().results[1] = expectedSecondCalls == 2u ? std::vector<uint64_t>{secondOut, secondOut}
                                                   : std::vector<uint64_t>{secondOut};
    const uint32_t beforeSp = static_cast<uint32_t>(get(env.ctx, 29u));
    const uint32_t beforeF20 = floatBitsOf(env.ctx.f[20]);
    const int beforeFailures = ::ga2test::counters().failures;
    invoke<&CCockpitViewCamera_vfn_2>(env, guest, kEntry, gptr<void>(self));
    GA2T_CHECK(static_cast<uint32_t>(get(env.ctx, 29u)) == beforeSp);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == beforeF20);
    GA2T_CHECK(get32(self) == 0x41200000u && get32(self + 4u) == 0xc1200000u);
    GA2T_CHECK(get32(self + 8u) == 0x42f60000u && get32(self + 12u) == 0x3f800000u);
    GA2T_CHECK(stubs().seen.size() == 1u + expectedSecondCalls);
    if (stubs().seen.empty()) return;
    checkFrame(stubs().seen[0], fieldA - 8u, 0u, 0u);
    for (unsigned i = 1; i < stubs().seen.size() && i < 3u; ++i)
        checkFrame(stubs().seen[i], fieldB - 16u, 1u, i); // field pointer is reloaded after the first virtual call
    GA2T_CHECK(get32(secondOut) == (expectStore ? 0x3f800000u : secondWord));
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(::ga2test::counters().failures - beforeFailures == 0);
}
}

int runW487C02665()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        cameraHooks(guest, 1u, 0u, 0u, false);                    // first hook nonzero skips the +0x68 hook
        cameraHooks(guest, 0u, 0x3f800000u, 1u, false);          // +0x68 reports already one
        cameraHooks(guest, 0u, 0x40000000u, 2u, true);            // mismatch calls +0x68 again and writes 1.0
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW487C02665);
}
#endif
GA2_END_DISC_NS
