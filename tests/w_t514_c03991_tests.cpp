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
constexpr uint32_t kOut514 = 0x00900000u;
constexpr uint32_t kScene514 = 0x00910000u;
constexpr uint32_t kSceneObject514 = 0x00920000u;
constexpr uint32_t kHandles514 = 0x00930000u;
constexpr uint32_t kSlots514 = 0x00940000u;
constexpr uint32_t kGenerations514 = 0x00950000u;
constexpr uint32_t kEvent514 = 0x00960000u;
constexpr uint32_t kOwner514 = 0x00970000u;
constexpr uint32_t kSceneGlobals514[] = {0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kHandleGlobals514[] = {0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t kEventGlobals514[] = {0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t kSceneWords514[] = {0x5d74u,0x7444u,0x5d7cu,0x77bcu,0x7448u};

uint64_t get64_514(uint32_t address)
{
    uint64_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}

void seed_514(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kOut514), 0xa5, 0x20u);
    std::memset(mem(kScene514), 0, 0x40u);
    std::memset(mem(kSceneObject514), 0, 0x8000u);
    std::memset(mem(kHandles514), 0, 0x100u);
    std::memset(mem(kSlots514), 0, 0x20u);
    std::memset(mem(kGenerations514), 0, 0x20u);
    std::memset(mem(kEvent514), 0, 0x200u);
    std::memset(mem(kOwner514), 0, 0x300u);
    put32(kSceneGlobals514[GA2_DISC], kScene514);
    put32(kScene514 + 0x1cu, kSceneObject514);
    put32(kHandleGlobals514[GA2_DISC], kHandles514);
    put32(kEventGlobals514[GA2_DISC], kEvent514);
    put16(kSceneObject514 + kSceneWords514[GA2_DISC], 0x1122u);
    put16(kSceneObject514 + kSceneWords514[GA2_DISC] + 2u, 0x3344u);
    // The preinstalled handle table maps the event key to kOwner.
    put32(kHandles514 + 4u, kSlots514);
    put32(kHandles514 + 8u, kSlots514 + 4u);
    put32(kHandles514 + 0x14u, kGenerations514);
    put32(kSlots514, kOwner514);
    put32(kGenerations514, 1u);
    put32(kEvent514 + 0x24u, 0x10000u);
    put32(kOwner514 + 0x228u, 0x12345678u);
}

void exercise_514(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    seed_514(env);
    invoke<&C03991>(env, guest, kAddr_C03991, gptr<void>(kOut514));
    // The callee writes the scene halfword pair and the low halfword of its resolved word.
    GA2T_CHECK(get16(kOut514) == 0x1122u);
    GA2T_CHECK(get16(kOut514 + 2u) == 0x3344u);
    GA2T_CHECK(get16(kOut514 + 4u) == 0x5678u);
    GA2T_CHECK(get64_514(kStack - 0x10u) == kReturn);
    GA2T_CHECK(env.preserved());
}
}

int runW514C03991()
{
    const int before = ::ga2test::counters().failures;
    exercise_514(false);
    exercise_514(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW514C03991);
}
GA2_END_DISC_NS
#endif
