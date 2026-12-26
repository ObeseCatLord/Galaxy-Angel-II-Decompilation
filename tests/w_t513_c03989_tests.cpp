// Synthetic scene/event fixture for the C03975 forwarding wrapper.
#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kOut513 = 0x00900000u;
constexpr uint32_t kScene513 = 0x00910000u;
constexpr uint32_t kSceneObject513 = 0x00920000u;
constexpr uint32_t kHandles513 = 0x00930000u;
constexpr uint32_t kSlots513 = 0x00940000u;
constexpr uint32_t kGenerations513 = 0x00950000u;
constexpr uint32_t kEvent513 = 0x00960000u;
constexpr uint32_t kOwner513 = 0x00970000u;
constexpr uint32_t kSceneGlobals513[] = {0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kHandleGlobals513[] = {0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t kEventGlobals513[] = {0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t kSceneWords513[] = {0x5d74u,0x7444u,0x5d7cu,0x77bcu,0x7448u};

uint64_t get64_513(uint32_t address)
{
    uint64_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}

void seed_513(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kOut513), 0xa5, 0x20u);
    std::memset(mem(kScene513), 0, 0x40u);
    std::memset(mem(kSceneObject513), 0, 0x8000u);
    std::memset(mem(kHandles513), 0, 0x100u);
    std::memset(mem(kSlots513), 0, 0x20u);
    std::memset(mem(kGenerations513), 0, 0x20u);
    std::memset(mem(kEvent513), 0, 0x200u);
    std::memset(mem(kOwner513), 0, 0x300u);
    put32(kSceneGlobals513[GA2_DISC], kScene513);
    put32(kScene513 + 0x1cu, kSceneObject513);
    put32(kHandleGlobals513[GA2_DISC], kHandles513);
    put32(kEventGlobals513[GA2_DISC], kEvent513);
    put16(kSceneObject513 + kSceneWords513[GA2_DISC], 0x1122u);
    put16(kSceneObject513 + kSceneWords513[GA2_DISC] + 2u, 0x3344u);
    // The preinstalled handle table maps the event key to kOwner.
    put32(kHandles513 + 4u, kSlots513);
    put32(kHandles513 + 8u, kSlots513 + 4u);
    put32(kHandles513 + 0x14u, kGenerations513);
    put32(kSlots513, kOwner513);
    put32(kGenerations513, 1u);
    put32(kEvent513 + 0x24u, 0x10000u);
    put32(kOwner513 + 0x228u, 0x12345678u);
}

void exercise_513(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    seed_513(env);
    invoke<&C03989>(env, guest, kAddr_C03989, gptr<void>(kOut513));
    // The callee writes the scene halfword pair and the low halfword of its resolved word.
    GA2T_CHECK(get16(kOut513) == 0x1122u);
    GA2T_CHECK(get16(kOut513 + 2u) == 0x3344u);
    GA2T_CHECK(get16(kOut513 + 4u) == 0x5678u);
    GA2T_CHECK(get64_513(kStack - 0x10u) == kReturn);
    GA2T_CHECK(env.preserved());
}
}

int runW513C03989()
{
    const int before = ::ga2test::counters().failures;
    exercise_513(false);
    exercise_513(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW513C03989);
}
GA2_END_DISC_NS
#endif
