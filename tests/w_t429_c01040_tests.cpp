#include "ga2gen.h"
#include "ga2/data_addr_wave_t41.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object = 0x00910000u;
constexpr uint32_t vtable = 0x00911000u;
constexpr uint32_t framework = 0x00920000u;
constexpr uint32_t elements = 0x00921000u;
constexpr uint32_t keys = 0x00922000u;
constexpr uint32_t dispatchObject = 0x00923000u;
constexpr uint32_t dispatchVtable = 0x00924000u;
constexpr uint32_t voiceManager = 0x00930000u;
constexpr uint32_t voiceSlots = 0x00931000u;
constexpr uint32_t frameworkSlots01040[]{0u, 0x002f01e4u, 0u, 0x002fe2e4u, 0x002f12a4u};
constexpr int16_t adjust = 0x24;

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(object), 0, 0x100u);
    put32(object + 0x18u, vtable);
    put16(vtable + 0x20u, static_cast<uint16_t>(adjust));
    put32(vtable + 0x24u, stubAddress(0));
    put16(vtable + 0x18u, static_cast<uint16_t>(-8));
    put32(vtable + 0x1cu, stubAddress(2));

    // C01040 lazily allocates and initializes this framework when its global
    // slot is zero. Its initializer reaches a scheduler checkpoint, which a
    // native test frame cannot service. Give every invocation the same valid
    // preinitialized framework instead of seeding it only in the key tests.
    put32(frameworkSlots01040[GA2_DISC], framework);
    put32(framework + 0x24u, elements);
    put32(elements + 0x48u, keys);
    put32(elements, dispatchObject);
    put32(dispatchObject, dispatchVtable);
    put16(dispatchVtable + 0x10u, 8u);
    put32(dispatchVtable + 0x14u, stubAddress(1));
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

void callbackAndStateGates(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    setup(env);

    stubs().results[0] = {0u};
    invoke<&C01040>(env, guest, kAddr_C01040, gptr<void>(object));
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (stubs().seen.size() == 1u)
        GA2T_CHECK(stubs().seen[0].a0 == object + static_cast<uint32_t>(adjust));

    put32(object + 0x0cu, 1u);
    stubs().reset(); stubs().results[0] = {1u};
    invoke<&C01040>(env, guest, kAddr_C01040, gptr<void>(object));
    GA2T_CHECK(stubs().seen.size() == 1u);

    put32(object + 0x0cu, 0u); put32(object + 0x08u, 1u);
    stubs().reset(); stubs().results[0] = {1u};
    invoke<&C01040>(env, guest, kAddr_C01040, gptr<void>(object));
    GA2T_CHECK(stubs().seen.size() == 1u);
    GA2T_CHECK(env.preserved());
}

void key6WithoutSelection(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    setup(env);
    put32(keys + 6u * 4u, 0x22334455u);
    seedBusyVoiceManager();

    stubs().reset();
    stubs().results[0] = {1u};
    stubs().results[1] = {1u};
    invoke<&C01040>(env, guest, kAddr_C01040, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() == 3u) {
        GA2T_CHECK(stubs().seen[0].a0 == object + static_cast<uint32_t>(adjust));
        GA2T_CHECK(stubs().seen[1].a0 == dispatchObject + 8u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x22004455u);
        GA2T_CHECK(stubs().seen[2].a0 == object - 8u);
        GA2T_CHECK(stubs().seen[2].a1 == 0u);
    }
    GA2T_CHECK(get32(object + 0x0cu) == 2u);
    GA2T_CHECK(get32(object + 0x08u) == 0u);
    GA2T_CHECK(env.preserved());
}

void key5Transition(bool guest)
{
    Env env;
    if (!env.ok) { GA2T_CHECK(env.ok); return; }
    setup(env);
    put32(keys + 5u * 4u, 0x12345678u);
    seedBusyVoiceManager();

    stubs().reset();
    stubs().results[0] = {1u};
    stubs().results[1] = {1u};
    invoke<&C01040>(env, guest, kAddr_C01040, gptr<void>(object));

    GA2T_CHECK(stubs().seen.size() == 3u);
    if (stubs().seen.size() == 3u) {
        GA2T_CHECK(stubs().seen[0].a0 == object + static_cast<uint32_t>(adjust));
        GA2T_CHECK(stubs().seen[1].a0 == dispatchObject + 8u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x12005678u);
        GA2T_CHECK(stubs().seen[2].a0 == object - 8u);
        GA2T_CHECK(stubs().seen[2].a1 == 0u);
    }
    GA2T_CHECK(get32(object + 0x0cu) == 1u);
    GA2T_CHECK(get32(object + 0x08u) == 0u);
    GA2T_CHECK(env.preserved());
}
}
int runW429C01040()
{
    const int before = ::ga2test::counters().failures;
    callbackAndStateGates(false); callbackAndStateGates(true);
    key5Transition(false); key5Transition(true);
    key6WithoutSelection(false); key6WithoutSelection(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW429C01040);
#endif
}
GA2_END_DISC_NS
