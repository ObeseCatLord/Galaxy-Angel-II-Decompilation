// Synthetic live key transitions for C01028, through C++ dispatch and guest entry.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object = 0x00941000u;
constexpr uint32_t vtable = 0x00941100u;
constexpr uint32_t replacementVtable = 0x00941200u;
constexpr uint32_t framework = 0x00942000u;
constexpr uint32_t elements = 0x00942100u;
constexpr uint32_t keys = 0x00942200u;
constexpr uint32_t dispatchObject = 0x00942300u;
constexpr uint32_t dispatchVtable = 0x00942400u;
constexpr uint32_t voiceManager = 0x00943000u;
constexpr uint32_t voiceSlots = 0x00944000u;
constexpr uint32_t frameworkSlots[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t sceneSlots[]{0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t sceneNameOffsets[]{0x8b3cu, 0x9d85u, 0x8b44u, 0xae98u, 0x9d89u};

void replaceCallbackVtable(unsigned stub, R5900Context *)
{
    if (stub == 1u)
        put32(object + 0x18u, replacementVtable);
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
    vtableSlot(object, vtable, 0x20u, 0x24, stubAddress(0));
    vtableSlot(object, vtable, 0x18u, -8, stubAddress(2));
    put32(object + 0x18u, vtable);
    put32(frameworkSlots[GA2_DISC], framework);
    put32(framework + 0x24u, elements);
    put32(elements + 0x48u, keys);
    put32(elements, dispatchObject);
    put32(dispatchObject, dispatchVtable);
    put16(dispatchVtable + 0x10u, 8u);
    put32(dispatchVtable + 0x14u, stubAddress(1));
    // Keep C00842's voice scan on its all-busy return path.
    put32(kData_Word_VoiceManager_t237, voiceManager);
    for (uint32_t i = 0; i < 24u; ++i) {
        const uint32_t entry = voiceSlots + i * 0x20u;
        put32(voiceManager + 8u + i * 4u, entry);
        put32(entry, 0u);
        put32(entry + 8u, 1u);
    }
    stubs().reset();
    stubs().results[0].push_back(1u);
}

void keyFive(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put32(keys + 5u * 4u, 0x12345678u);
    stubs().results[1].push_back(1u);
    invoke<&C01028>(env, guest, kAddr_C01028, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() == 3u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[0].a0 == object + 0x24u);
        GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a0 == dispatchObject + 8u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x12005678u);
        GA2T_CHECK(stubs().seen[2].stub == 2u && stubs().seen[2].a0 == object - 8u);
        GA2T_CHECK(stubs().seen[2].a1 == 0u);
    }
    GA2T_CHECK(get32(object + 0x0cu) == 1u);
    GA2T_CHECK(get32(object + 0x08u) == 0u);
    GA2T_CHECK(env.preserved());
}

void keySixEqualName(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    constexpr uint32_t scene = 0x00945000u;
    constexpr uint32_t settings = 0x00946000u;
    constexpr uint32_t name = 0x00947000u;
    put32(keys + 6u * 4u, 0x10203040u);
    put32(object, name);
    put16(replacementVtable + 0x18u, 0x34u);
    put32(replacementVtable + 0x1cu, stubAddress(3));
    put32(sceneSlots[GA2_DISC], scene);
    put32(scene + 0x1cu, settings);
    constexpr char text[] = "same-scene";
    std::memcpy(mem(name), text, sizeof(text));
    std::memcpy(mem(settings + sceneNameOffsets[GA2_DISC]), text, sizeof(text));
    stubs().results[1].push_back(1u);
    stubs().effect = replaceCallbackVtable;
    invoke<&C01028>(env, guest, kAddr_C01028, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() == 3u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u && stubs().seen[0].a0 == object + 0x24u);
        GA2T_CHECK(stubs().seen[1].stub == 1u && stubs().seen[1].a0 == dispatchObject + 8u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x10003040u);
        GA2T_CHECK(stubs().seen[2].stub == 3u && stubs().seen[2].a0 == object + 0x34u);
        GA2T_CHECK(stubs().seen[2].a1 == 0u);
    }
    GA2T_CHECK(get32(object + 0x0cu) == 2u);
    GA2T_CHECK(get32(object + 0x08u) == 0u);
    GA2T_CHECK(env.preserved());
}
void keyBGuardsAndLive(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put32(keys + 0xbu * 4u, 0x01020304u);

    // A nonzero key is ignored while self+0x10 is zero.
    stubs().reset();
    stubs().results[0].push_back(1u);
    invoke<&C01028>(env, guest, kAddr_C01028, gptr<void>(object));
    GA2T_CHECK(get32(object + 0x14u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u) GA2T_CHECK(stubs().seen[0].stub == 0u);

    // With the gate open, an empty key entry also leaves state untouched.
    put32(object + 0x10u, 1u);
    put32(keys + 0xbu * 4u, 0u);
    stubs().reset();
    stubs().results[0].push_back(1u);
    invoke<&C01028>(env, guest, kAddr_C01028, gptr<void>(object));
    GA2T_CHECK(get32(object + 0x14u) == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);

    // A live key 0xB stores +1 and reaches the clip-3 callback path.
    put32(keys + 0xbu * 4u, 0x01020304u);
    stubs().reset();
    stubs().results[0].push_back(1u);
    stubs().results[1].push_back(1u);
    invoke<&C01028>(env, guest, kAddr_C01028, gptr<void>(object));
    GA2T_CHECK(get32(object + 0x14u) == 1u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u) {
        GA2T_CHECK(stubs().seen[0].stub == 0u);
        GA2T_CHECK(stubs().seen[1].stub == 1u);
        GA2T_CHECK(stubs().seen[1].a0 == dispatchObject + 8u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x01000304u);
    }
    GA2T_CHECK(env.preserved());
}

}

int runW428C01028Tests()
{
    const int before = ::ga2test::counters().failures;
    keyFive(false);
    keyFive(true);
    keySixEqualName(false);
    keySixEqualName(true);
    keyBGuardsAndLive(false);
    keyBGuardsAndLive(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW428C01028Tests);
}
GA2_END_DISC_NS
