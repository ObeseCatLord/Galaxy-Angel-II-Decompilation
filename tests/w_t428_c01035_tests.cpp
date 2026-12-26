// Synthetic callback and early state gates for C01035, through C++ dispatch and guest entry.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t41.h"
#include "ga2/data_addr_wave_t52.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object = 0x00910000u;
constexpr uint32_t vtable = 0x00911000u;
constexpr int16_t adjust = 0x24;
constexpr uint32_t framework = 0x00920000u;
constexpr uint32_t elements = 0x00921000u;
constexpr uint32_t keys = 0x00922000u;
constexpr uint32_t dispatchObject = 0x00923000u;
constexpr uint32_t dispatchVtable = 0x00924000u;
constexpr uint32_t voiceManager = 0x00930000u;
constexpr uint32_t voiceSlots = 0x00931000u;
constexpr uint32_t frameworkSlots[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t sceneSlots[]{0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t sceneLookupOffsets[]{0x8b3cu, 0x9d85u, 0x8b44u, 0xae98u, 0x9d89u};
constexpr uint32_t sceneStoreOffsets[]{0x8b44u, 0x9d8du, 0x8b4cu, 0xaea0u, 0x9d91u};
inline void put8(uint32_t address, uint8_t value) { std::memcpy(mem(address), &value, 1); }
inline uint8_t get8(uint32_t address)
{
    uint8_t value;
    std::memcpy(&value, mem(address), 1);
    return value;
}

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    std::memset(mem(object), 0, 0x80u);
    put32(object + 0x18u, vtable);
    put16(vtable + 0x20u, static_cast<uint16_t>(adjust));
    put32(vtable + 0x24u, stubAddress(0));
    put16(vtable + 0x18u, static_cast<uint16_t>(-8));
    put32(vtable + 0x1cu, stubAddress(2));
}

void seedBusyVoiceManager()
{
    put32(kData_Word_VoiceManager_t237, voiceManager);
    for (uint32_t i = 0; i < 24u; ++i) {
        const uint32_t entry = voiceSlots + i * 0x20u;
        put32(voiceManager + 8u + i * 4u, entry);
        put32(entry, 0u);
        put32(entry + 8u, 1u);
    }
}

void earlyGates(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);

    // A false vfn_8 result exits before framework creation.
    stubs().results[0].push_back(0);
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u)
        GA2T_CHECK(stubs().seen[0].a0 == object + static_cast<uint32_t>(adjust));
    GA2T_CHECK(env.preserved());

    // The true callback result reaches each independent object-state guard.
    put32(object + 0x0cu, 1u);
    stubs().reset();
    stubs().results[0].push_back(1u);
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));
    GA2T_CHECK(stubs().seen.size() == 1u);
    GA2T_CHECK(env.preserved());

    put32(object + 0x0cu, 0u);
    put32(object + 0x08u, 1u);
    stubs().reset();
    stubs().results[0].push_back(1u);
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));
    GA2T_CHECK(stubs().seen.size() == 1u);
    GA2T_CHECK(env.preserved());
}

void dispatchTransition(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);

    put32(frameworkSlots[GA2_DISC], framework);
    put32(framework + 0x24u, elements);
    put32(elements + 0x48u, keys);
    put32(elements + 0x4cu, 0u);
    put32(elements, dispatchObject);
    put32(keys + 5u * 4u, 0x12345678u);
    put32(dispatchObject, dispatchVtable);
    put16(dispatchVtable + 0x10u, 8u);
    put32(dispatchVtable + 0x14u, stubAddress(1));

    // C00842 reaches C00843; make all 24 voice entries busy so it returns without
    // entering a voice-slot callback or requiring any audio fixture.
    seedBusyVoiceManager();

    stubs().reset();
    stubs().results[0].push_back(1u); // initial vfn_8 gate
    stubs().results[1].push_back(1u); // object dispatch for key 5
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() == 3u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u);
        GA2T_CHECK(stubs().seen[0].a0 == object + static_cast<uint32_t>(adjust));
        GA2T_CHECK(stubs().seen[1].stub == 1u);
        GA2T_CHECK(stubs().seen[1].a0 == dispatchObject + 8u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x12005678u);
        GA2T_CHECK(stubs().seen[2].stub == 2u);
        GA2T_CHECK(stubs().seen[2].a0 == object - 8u);
        GA2T_CHECK(stubs().seen[2].a1 == 0u);
    }
    GA2T_CHECK(get32(object + 0x0cu) == 1u);
    GA2T_CHECK(get32(object + 0x08u) == 0u);
    GA2T_CHECK(env.preserved());
}

#if GA2_FAMILY_IS(A)
void selectionDirectionA(bool guest, bool secondDirection)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    constexpr uint32_t scene = 0x00925000u;
    constexpr uint32_t settings = 0x00926000u;
    constexpr uint32_t bitObjects[]{0x00927000u, 0x00927100u, 0x00927200u, 0x00927300u};
    put32(frameworkSlots[GA2_DISC], framework);
    put32(framework + 0x24u, elements);
    put32(elements + 0x48u, keys);
    put32(elements, dispatchObject);
    put32(keys + 4u, 0x11223344u);
    put32(keys + 8u, 0x55667788u);
    put32(dispatchObject, dispatchVtable);
    put16(dispatchVtable + 0x20u, 8u);
    put32(dispatchVtable + 0x24u, stubAddress(1));
    put32(object + 0x20u, 0xdead0000u);
    for (uint32_t i = 0; i < 4u; ++i) {
        put32(object + 0x28u + i * 4u, bitObjects[i]);
        put32(bitObjects[i] + 0x10u, 0x100u);
        put32(kData_Tbl_C06728 + i * 4u, i);
    }
    put32(sceneSlots[GA2_DISC], scene);
    put32(scene + 0x1cu, settings);
    put32(object + 0x3cu, 0u);
    put8(settings + sceneStoreOffsets[GA2_DISC], 0xa5u);
    seedBusyVoiceManager();

    stubs().reset();
    stubs().results[0].push_back(1u);
    stubs().results[1].push_back(secondDirection ? 0u : 1u);
    if (secondDirection) stubs().results[1].push_back(1u);
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == (secondDirection ? 3u : 2u));
    if (stubs().seen.size() >= 2u) {
        GA2T_CHECK(stubs().seen[1].a1 == 0x11003344u);
    }
    if (secondDirection && stubs().seen.size() == 3u) {
        GA2T_CHECK(stubs().seen[2].a1 == 0x55007788u);
    }
    GA2T_CHECK(get32(object + 0x3cu) == 1u);
    GA2T_CHECK(get8(settings + sceneStoreOffsets[GA2_DISC]) == 1u);
    GA2T_CHECK((get32(bitObjects[0] + 0x10u) & 0x40000000u) != 0u);
    GA2T_CHECK((get32(bitObjects[1] + 0x10u) & 0x40000000u) == 0u);
    GA2T_CHECK((get32(bitObjects[2] + 0x10u) & 0x40000000u) == 0u);
    GA2T_CHECK((get32(bitObjects[3] + 0x10u) & 0x40000000u) != 0u);
    GA2T_CHECK(env.preserved());
}
#endif

void keySixComparison(bool guest, bool equalName)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    constexpr uint32_t scene = 0x00925000u;
    constexpr uint32_t settings = 0x00926000u;
    constexpr uint32_t slotObject = 0x00928000u;
    constexpr uint32_t name = 0x00929000u;
    constexpr uint32_t flagOffsets[]{0x1e8u, 0x1ecu, 0x1e8u, 0x24cu, 0x1ecu};
    constexpr uint32_t indexOffsets[]{0x1f0u, 0x1f4u, 0x1f0u, 0x254u, 0x1f4u};

    put32(object, name);
    put32(object + 4u, slotObject);
    std::memset(mem(slotObject), 0, 0x300u);
    put32(slotObject + flagOffsets[GA2_DISC], 0u);
    std::memcpy(mem(name), "same\0", 5u);
    put32(frameworkSlots[GA2_DISC], framework);
    put32(framework + 0x24u, elements);
    put32(elements + 0x48u, keys);
    put32(elements, dispatchObject);
    put32(keys + 6u * 4u, 0x12345678u);
    put32(dispatchObject, dispatchVtable);
    put16(dispatchVtable + 0x10u, 8u);
    put32(dispatchVtable + 0x14u, stubAddress(1));
    put32(sceneSlots[GA2_DISC], scene);
    put32(scene + 0x1cu, settings);
    std::memcpy(mem(settings + sceneLookupOffsets[GA2_DISC]),
                equalName ? "same\0" : "sane\0", 5u);
    seedBusyVoiceManager();

    stubs().reset();
    stubs().results[0].push_back(1u);
    stubs().results[1].push_back(1u);
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == (equalName ? 3u : 2u));
    if (stubs().seen.size() >= 2u) {
        GA2T_CHECK(stubs().seen[1].a0 == dispatchObject + 8u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x12005678u);
    }
    if (equalName) {
        if (stubs().seen.size() == 3u) {
            GA2T_CHECK(stubs().seen[2].stub == 2u);
            GA2T_CHECK(stubs().seen[2].a0 == object - 8u);
            GA2T_CHECK(stubs().seen[2].a1 == 0u);
        }
        GA2T_CHECK(get32(object + 0x0cu) == 2u);
        GA2T_CHECK(get32(object + 0x08u) == 0u);
    } else {
        GA2T_CHECK(get32(object + 0x08u) == 1u);
        GA2T_CHECK(get32(object + 0x0cu) == 0u);
        GA2T_CHECK(get32(slotObject + indexOffsets[GA2_DISC]) == 0x1eu);
    }
    GA2T_CHECK(env.preserved());
}

#if !GA2_FAMILY_IS(A)
void sixModeDirection(bool guest, bool next)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put32(frameworkSlots[GA2_DISC], framework);
    put32(framework + 0x24u, elements);
    put32(elements + 0x48u, keys);
    put32(elements, dispatchObject);
    put32(keys + 4u, 0x11223344u);
    put32(keys + 8u, 0x55667788u);
    put32(dispatchObject, dispatchVtable);
    put16(dispatchVtable + 0x20u, 8u);
    put32(dispatchVtable + 0x24u, stubAddress(1));
    put32(object + 0xf8u, 2u);
    put32(object + 0x11cu, 0u);
    std::memset(mem(kData_Words_2f9e80), 0, 0x60u);
    seedBusyVoiceManager();

    stubs().reset();
    stubs().results[0].push_back(1u);
    stubs().results[1].push_back(next ? 0u : 1u);
    if (next) stubs().results[1].push_back(1u);
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == (next ? 3u : 2u));
    if (stubs().seen.size() >= 2u)
        GA2T_CHECK(stubs().seen[1].a1 == 0x11003344u);
    if (next && stubs().seen.size() == 3u)
        GA2T_CHECK(stubs().seen[2].a1 == 0x55007788u);
    GA2T_CHECK(get32(object + 0xf8u) == (next ? 3u : 1u));
    GA2T_CHECK(env.preserved());
}

void laterKeyDIndex(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    constexpr uint32_t slotObject = 0x00928000u;
    constexpr uint32_t flagOffsets[]{0x1e8u, 0x1ecu, 0x1e8u, 0x24cu, 0x1ecu};
    constexpr uint32_t indexOffsets[]{0x1f0u, 0x1f4u, 0x1f0u, 0x254u, 0x1f4u};
    std::memset(mem(slotObject), 0, 0x300u);
    put32(object + 4u, slotObject);
    put32(slotObject + flagOffsets[GA2_DISC], 0u);
    put32(frameworkSlots[GA2_DISC], framework);
    put32(framework + 0x24u, elements);
    put32(elements + 0x48u, keys);
    put32(elements, dispatchObject);
    put32(keys + 0xdu * 4u, 0xaabbccddu);
    put32(dispatchObject, dispatchVtable);
    put16(dispatchVtable + 0x10u, 8u);
    put32(dispatchVtable + 0x14u, stubAddress(1));

    stubs().reset();
    stubs().results[0].push_back(1u);
    stubs().results[1].push_back(1u);
    invoke<&C01035>(env, guest, kAddr_C01035, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u)
        GA2T_CHECK(stubs().seen[1].a1 == 0xffffffffaa00ccddull);
    GA2T_CHECK(get32(slotObject + indexOffsets[GA2_DISC]) == 0x1fu);
    GA2T_CHECK(get32(object + 8u) == 1u);
    GA2T_CHECK(env.preserved());
}
#endif
}

int runW428C01035Tests()
{
    const int before = ::ga2test::counters().failures;
    earlyGates(false);
    earlyGates(true);
    dispatchTransition(false);
    dispatchTransition(true);
    keySixComparison(false, true);
    keySixComparison(true, true);
    keySixComparison(false, false);
    keySixComparison(true, false);
#if GA2_FAMILY_IS(A)
    selectionDirectionA(false, false);
    selectionDirectionA(true, false);
    selectionDirectionA(false, true);
    selectionDirectionA(true, true);
#else
    sixModeDirection(false, false);
    sixModeDirection(true, false);
    sixModeDirection(false, true);
    sixModeDirection(true, true);
    laterKeyDIndex(false);
    laterKeyDIndex(true);
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW428C01035Tests);
}
GA2_END_DISC_NS
