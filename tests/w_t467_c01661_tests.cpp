#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t self467 = 0x00900000u;
constexpr uint32_t root467 = 0x00910000u;
constexpr uint32_t object467 = 0x00911000u;
constexpr uint32_t table467 = 0x00912000u;
constexpr uint32_t scene467 = 0x00920000u;
constexpr uint32_t child467 = 0x00930000u;
constexpr uint32_t kManagerSlot467[] = {0x002b6640u, 0x002d2b40u, 0x002b8140u, 0x002e0bc0u, 0x002d3bc0u};
constexpr uint32_t kSceneSlot467[] = {0x002d3be8u, 0x002f01e8u, 0x002d56e8u, 0x002fe2e8u, 0x002f12a8u};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t selfState467 = 0x74u, sceneGate467 = 0x8b4cu, managerGlobal467 = 0x2cca6cu, managerField467 = 0x53cu, cgGate467 = 0x1e8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t selfState467 = 0x74u, sceneGate467 = 0x9d9cu, managerGlobal467 = 0x2e8fbcu, managerField467 = 0x54cu, cgGate467 = 0x1ecu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t selfState467 = 0x74u, sceneGate467 = 0x8b54u, managerGlobal467 = 0x2ce58cu, managerField467 = 0x53cu, cgGate467 = 0x1e8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t selfState467 = 0x74u, sceneGate467 = 0xaeb0u, managerGlobal467 = 0x2f7070u, managerField467 = 0x5ecu, cgGate467 = 0x24cu;
#else
constexpr uint32_t selfState467 = 0x74u, sceneGate467 = 0x9da0u, managerGlobal467 = 0x2ea06cu, managerField467 = 0x54cu, cgGate467 = 0x1ecu;
#endif

void start467(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void installManager467()
{
    put32(kManagerSlot467[GA2_DISC], root467);
    put32(root467, object467);
}
void checkEntry467(bool guest, uint32_t selector, uint32_t state)
{
    Env env;
    if (!env.ok) return;
    start467(env);
    installManager467();
    put32(self467 + selfState467, state);
    // C01714's real C01665 callee takes its guard-failure exit for these selector cases.
    put32(managerGlobal467, self467);
    put32(root467, self467);
    (void)invoke<&Game_DispatchInterfaceState_C01661>(env, guest,
        kAddr_Game_DispatchInterfaceState_C01661, gptr<void>(self467), selector);
    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x18u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(env.preserved());
}
void checkInterface467(bool guest)
{
    Env env;
    if (!env.ok) return;
    start467(env);
    installManager467();
    put32(self467 + selfState467, 2u);
    put32(object467 + 0x34u, table467);
    put16(table467 + 0x20u, 0x18u);
    put32(table467 + 0x24u, stubAddress(0));
    stubs().results[0] = {};
    (void)invoke<&Game_DispatchInterfaceState_C01661>(env, guest,
        kAddr_Game_DispatchInterfaceState_C01661, gptr<void>(self467), 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty()) {
        const auto &seen = stubs().seen[0];
        GA2T_CHECK(seen.a0 == object467 + 0x18u);
        GA2T_CHECK(seen.a1 == 5u && seen.a2 == 0u);
        GA2T_CHECK(seen.a3 == object467);
        GA2T_CHECK(seen.sp + (seen.ra == 0x10u ? kCalloutGap : 0u) == kStack - 0x20u);
    }
    GA2T_CHECK(get64(kStack - 0x20u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x18u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
    GA2T_CHECK(env.preserved());
}
void checkSceneDispatch467(bool guest)
{
    Env env;
    if (!env.ok) return;
    start467(env);
    installManager467();
    put32(self467 + selfState467, 3u);
    put32(kSceneSlot467[GA2_DISC], scene467);
    put32(scene467 + 0x1cu, child467);
    put32(child467 + sceneGate467, 1u);
    const uint32_t cg = 0x00940000u;
    put32(managerGlobal467, cg);
    put32(cg + managerField467, 0x00950000u);
    // C01530's documented guard branch returns immediately after it is reached.
    put32(0x00950000u + cgGate467, 1u);
    (void)invoke<&Game_DispatchInterfaceState_C01661>(env, guest,
        kAddr_Game_DispatchInterfaceState_C01661, gptr<void>(self467), 0u);
    GA2T_CHECK(get32(kSceneSlot467[GA2_DISC]) == scene467);
    GA2T_CHECK(get32(child467 + sceneGate467) == 1u);
    GA2T_CHECK(get32(0x00950000u + cgGate467) == 1u);
    GA2T_CHECK(env.preserved());
}
}

int runW467C01661()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        checkEntry467(guest, 0u, 0u);
        checkEntry467(guest, 7u, 0u);   // unsigned upper bound exits before dispatch
        checkEntry467(guest, 1u, 0u);   // selector 1 invokes the real guarded C01714 path
        for (uint32_t selector = 2u; selector <= 6u; ++selector)
            checkEntry467(guest, selector, 0u);
        checkInterface467(guest);           // selector 0, state 2: adjusted virtual call
        checkSceneDispatch467(guest);       // selector 0, state 3: choose the 0x1d CG slot
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW467C01661);
}
GA2_END_DISC_NS
