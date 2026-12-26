#include "ga2gen.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t115_support.h"

#include <array>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t selfAddr = 0x00900000u;
constexpr uint32_t outputAddr = 0x00910000u;
constexpr uint32_t managerAddr = 0x00920000u;
constexpr uint32_t objectAddr = 0x00921000u;
constexpr uint32_t frameworkAddr = 0x00930000u;
constexpr uint32_t inputAddr = 0x00940000u;
constexpr uint32_t childAddr = 0x00941000u;
constexpr uint32_t vtableAddr = 0x00942000u;
constexpr uint32_t entriesAddr = 0x00943000u;
constexpr uint32_t frameworkSlot = 0x002fe2e4u;
constexpr uint32_t selectorTable = 0x003084c0u;
constexpr uint32_t voiceManager = 0x00950000u;
constexpr uint32_t busyEntry = 0x00951000u;

void boot(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    put32(frameworkSlot, frameworkAddr);
    put32(frameworkAddr + 0x24u, inputAddr);
    put32(selfAddr, outputAddr);
    put32(selfAddr + 4u, managerAddr);
    put32(selfAddr + 8u, 1u);
    put32(selfAddr + 0x14u, objectAddr);
    put32(selfAddr + 0x9cu, 5u);
    put32(objectAddr + 8u, 4u);
    put32(objectAddr + 0x10u, 4u);
    put32(inputAddr + 0x48u, entriesAddr);
    put32(inputAddr, childAddr);
    vtableSlot(childAddr, vtableAddr, 0x10u, 0, stubAddress(0));
}

void keyCase(bool guest, unsigned key, bool cgFlag)
{
    Env env;
    if (!env.ok)
        return;
    boot(env);
    for (uint32_t selected = 0; selected != 4u; ++selected)
        put32(selectorTable + (5u * 4u + selected) * 4u, 0xffffffffu);
    if (key != 0u)
    {
        put32(entriesAddr + key * 4u, 0x12345678u);
        // The earlier selector probes have empty table entries and therefore never reach the child stub.
        stubs().results[0] = {1u};
    }
    put32(objectAddr + 0x10u, cgFlag ? 4u : 0u);

    const uint32_t f20 = floatBitsOf(env.ctx.f[20]);
    const uint32_t f21 = floatBitsOf(env.ctx.f[21]);
    const uint32_t f22 = floatBitsOf(env.ctx.f[22]);
    invoke<&COmakeGalleryTopPage_vfn_2>(env, guest, kAddr_COmakeGalleryTopPage_vfn_2, gptr<void>(selfAddr));

    const unsigned dispatchCount = key == 0u ? 0u : 1u;
    GA2T_CHECK(stubs().seen.size() == dispatchCount);
    for (unsigned i = 0; i < stubs().seen.size(); ++i)
    {
        GA2T_CHECK(stubs().seen[i].stub == 0u);
        GA2T_CHECK(stubs().seen[i].a0 == childAddr);
        GA2T_CHECK(stubs().seen[i].a1 == 0x12005678u);
    }
    GA2T_CHECK(get32(selfAddr + 0x9cu) == 5u);
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == f20 && floatBitsOf(env.ctx.f[21]) == f21 && floatBitsOf(env.ctx.f[22]) == f22);
    GA2T_CHECK(!guest || env.preserved());
}

void actionCase(bool guest, unsigned key)
{
    Env env;
    if (!env.ok)
        return;
    boot(env);
    put32(kData_Word_VoiceManager_t227, voiceManager);
    put32(busyEntry, 0x100u);
    put32(busyEntry + 8u, 2u);
    for (uint32_t i = 0; i < 24u; ++i)
        put32(voiceManager + 8u + i * 4u, busyEntry);
    put32(entriesAddr + key * 4u, 0x76543210u);
    stubs().results[0] = {1u};

    invoke<&COmakeGalleryTopPage_vfn_2>(env, guest, kAddr_COmakeGalleryTopPage_vfn_2, gptr<void>(selfAddr));
    const uint32_t first = GA2_DISC_IS(EIGOU_1) ? 0x1cu : 0x18u;
    GA2T_CHECK(get32(outputAddr + first) == (key == 5u ? 1u : 2u));
    GA2T_CHECK(get32(outputAddr + first + 4u) == (key == 5u ? 3u : 6u));
    GA2T_CHECK(get32(outputAddr + first + 8u) == (key == 5u ? 5u : 0u));
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty())
    {
        GA2T_CHECK(stubs().seen[0].a0 == childAddr);
        GA2T_CHECK(stubs().seen[0].a1 == 0x76003210u);
    }
    GA2T_CHECK(!guest || env.preserved());
}

void inactiveCase(bool guest)
{
    Env env;
    if (!env.ok)
        return;
    boot(env);
    put32(selfAddr + 8u, 0u);
    put32(selfAddr + 0x9cu, 7u);
    invoke<&COmakeGalleryTopPage_vfn_2>(env, guest, kAddr_COmakeGalleryTopPage_vfn_2, gptr<void>(selfAddr));
    GA2T_CHECK(get32(selfAddr + 0x9cu) == 7u);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW445C01112()
{
    const auto savedEnvironment = ::ga2::g_env;
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        inactiveCase(guest);
        keyCase(guest, 0u, false);
        keyCase(guest, 1u, false);
        keyCase(guest, 2u, false);
        keyCase(guest, 4u, false);
        keyCase(guest, 3u, false);
        keyCase(guest, 1u, true);
        actionCase(guest, 5u);
        actionCase(guest, 6u);
    }
    ::ga2::g_env = savedEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW445C01112);
}
#endif
GA2_END_DISC_NS
