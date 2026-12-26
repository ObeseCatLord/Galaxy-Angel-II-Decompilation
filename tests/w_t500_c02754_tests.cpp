#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kEntry754[]{0x001ace90u, 0x001bc5c8u, 0x001ae930u, 0x001c2030u, 0x001bd160u};
constexpr uint32_t kRootSlot754[]{0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kFrameworkSlot754[]{0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
constexpr uint32_t kSelf754 = 0x00910000u;
constexpr uint32_t kRoot754 = 0x00920000u;
constexpr uint32_t kFramework754 = 0x00930000u;
constexpr uint32_t kChildren754 = 0x00931000u;
constexpr uint32_t kEntries754 = 0x00932000u;
constexpr uint32_t kChild754 = 0x00933000u;
constexpr uint32_t kVtable754 = 0x00934000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kActivity754 = 0x0b90u;
constexpr uint32_t kRootKeyTable754 = 0x0dacu;
constexpr uint32_t kFlagGuard754 = 0x0d94u;
constexpr uint32_t kFlagCurrent754 = 0x0d90u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kActivity754 = 0x0a84u;
constexpr uint32_t kRootKeyTable754 = 0x0bc0u;
constexpr uint32_t kFlagGuard754 = 0x0ba8u;
constexpr uint32_t kFlagCurrent754 = 0x0ba4u;
#else
constexpr uint32_t kActivity754 = 0x05f8u;
constexpr uint32_t kRootKeyTable754 = 0x071cu;
constexpr uint32_t kFlagGuard754 = 0x0704u;
constexpr uint32_t kFlagCurrent754 = 0x0700u;
#endif

void prepare754(Env &env, uint32_t activity, bool keyEnabled, bool dispatchResult)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf754), 0, 0x20u);
    std::memset(mem(kRoot754), 0, 0x1000u);
    std::memset(mem(kFramework754), 0, 0x40u);
    std::memset(mem(kChildren754), 0, 0x70u);
    put32(kFrameworkSlot754[GA2_DISC], kFramework754);
    put32(kFramework754 + 0x24u, kChildren754);
    put32(kRootSlot754[GA2_DISC], kRoot754);
    put32(kRoot754 + kActivity754, activity);
    put32(kRoot754 + kRootKeyTable754 + 7u * 4u, keyEnabled ? 1u : 0u);
    put32(kChildren754 + 0x40u, 0u);
    put32(kChildren754 + 0x48u, kEntries754);
    put32(kChildren754 + 0x4cu, 1u); // Preserve the complete dispatch key.
    put32(kEntries754 + 7u * 4u, 0x12345678u);
    put32(kChildren754, dispatchResult ? kChild754 : 0u);
    put32(kChild754, kVtable754);
    put16(kVtable754 + 0x10u, static_cast<uint16_t>(-0x10));
    put32(kVtable754 + 0x14u, stubAddress(0u));
    put32(kRoot754 + kFlagGuard754, 0u); // Real C01711/C01712 wrappers take their guarded no-op path.
    put32(kRoot754 + kFlagCurrent754, 0u);
    stubs().results[0].clear();
    stubs().seen.clear();
    stubs().results[0].push_back(dispatchResult ? 1u : 0u);
    stubs().effect = [](unsigned stub, R5900Context *) {
        GA2T_CHECK(stub == 0u);
    };
}

void checkOuter754(Env &env, uint64_t entrySp)
{
    GA2T_CHECK(t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get64(static_cast<uint32_t>(entrySp) - 0x20u) == pattern(16u));
    GA2T_CHECK(get64(static_cast<uint32_t>(entrySp) - 0x18u) == pattern(17u));
    GA2T_CHECK(get64(static_cast<uint32_t>(entrySp) - 0x10u) == kReturn);
}

void alreadyOwned754(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    prepare754(env, 0u, true, true);
    put32(kSelf754 + 4u, 0x1234u);
    const uint64_t entrySp = t115test::get(env.ctx, 29u);
    (void)invoke<&CSLGHyperWeaponCameraManager_vfn_4>(env, guest,
        kAddr_CSLGHyperWeaponCameraManager_vfn_4, gptr<void>(kSelf754));
    GA2T_CHECK(stubs().seen.empty());
    checkOuter754(env, entrySp);
}

void dispatchMiss754(bool guest, bool keyEnabled)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    prepare754(env, 0u, keyEnabled, false);
    const uint64_t entrySp = t115test::get(env.ctx, 29u);
    (void)invoke<&CSLGHyperWeaponCameraManager_vfn_4>(env, guest,
        kAddr_CSLGHyperWeaponCameraManager_vfn_4, gptr<void>(kSelf754));
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(get32(kRoot754 + kFlagCurrent754) == 0u);
    checkOuter754(env, entrySp);
}

void dispatchHit754(bool guest, uint32_t activity)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    prepare754(env, activity, true, true);
    const uint64_t entrySp = t115test::get(env.ctx, 29u);
    (void)invoke<&CSLGHyperWeaponCameraManager_vfn_4>(env, guest,
        kAddr_CSLGHyperWeaponCameraManager_vfn_4, gptr<void>(kSelf754));
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.empty()) return;
    GA2T_CHECK(stubs().seen[0].a0 == kChild754 - 0x10u);
    GA2T_CHECK(stubs().seen[0].a1 == 0x12345678u);
    GA2T_CHECK(stubs().seen[0].sp == kStack - 0x70u);
    GA2T_CHECK(stubs().seen[0].ra == 0x10u); // ga2::call bridge return marker.
    GA2T_CHECK(stubs().seen[0].frame[0] == kChildren754);
    GA2T_CHECK(stubs().seen[0].frame[1] == kRootSlot754[GA2_DISC]);
    GA2T_CHECK(stubs().results[0].size() == 1u);
    GA2T_CHECK(stubs().results[0][0] == 1u);
    GA2T_CHECK(get32(kRoot754 + kFlagCurrent754) == 0u);
    checkOuter754(env, entrySp);
}
}

int runW500C02754()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        alreadyOwned754(guest);
        dispatchMiss754(guest, false); // C01742 returns zero, so C00361 probes dispatch index zero.
        dispatchMiss754(guest, true);  // Key is enabled, but the first child pointer is null.
        dispatchHit754(guest, 0u);     // C01711 path; active field clear.
        dispatchHit754(guest, 1u);     // C01712 path; active field set.
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW500C02754);
}
GA2_END_DISC_NS
