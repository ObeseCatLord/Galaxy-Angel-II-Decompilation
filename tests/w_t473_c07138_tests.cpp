#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry473 = 0x001bbe20u;
constexpr uint32_t kFrameworkSlot473 = 0x002d3be4u;
constexpr uint32_t kGameSlot473 = 0x002cca6cu;
#else
constexpr uint32_t kEntry473 = 0x001bd8c0u;
constexpr uint32_t kFrameworkSlot473 = 0x002d56e4u;
constexpr uint32_t kGameSlot473 = 0x002ce58cu;
#endif
constexpr uint32_t kSelf473 = 0x00800000u;
constexpr uint32_t kStream473 = 0x00810000u;
constexpr uint32_t kBytes473 = 0x00811000u;
constexpr uint32_t kFrameworkA473 = 0x00820000u;
constexpr uint32_t kFrameworkB473 = 0x00821000u;
constexpr uint32_t kElement473 = 0x00824000u;
constexpr uint32_t kEntries473 = 0x00825000u;
constexpr uint32_t kChild473 = 0x00826000u;
constexpr uint32_t kVtable473 = 0x00827000u;
constexpr uint32_t kGame473 = 0x00828000u;
constexpr uint32_t kDispatchEntries473 = 0x00829000u;

uint32_t reloadFramework473 = 0u;
void reloadGlobalEffect473(unsigned, R5900Context *)
{
    put32(kFrameworkSlot473, reloadFramework473);
}

uint64_t entrySp473(Env &env)
{
    return t115test::get(env.ctx, 29u);
}
void start473(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void seedStream473()
{
    put32(kSelf473, kStream473);
    put32(kStream473 + 4u, 0x100u);
    put32(kStream473 + 8u, kBytes473);
    put32(kStream473 + 0x10u, 0xfeedbeefu);
}
void seedFramework473(uint32_t framework, uint32_t element)
{
    put32(framework + 0x24u, element);
    put32(kFrameworkSlot473, framework);
}
void seedDispatchChild473(uint32_t element)
{
    put32(element, kChild473);
    put32(element + 0x40u, 0u);
    put32(element + 0x4cu, 1u);
    put32(element + 0x48u, kDispatchEntries473);
    put32(kDispatchEntries473 + 0x0cu, 0x12345678u);
    put32(kChild473, kVtable473);
    put16(kVtable473 + 0x10u, static_cast<uint16_t>(-0x14));
    put32(kVtable473 + 0x14u, stubAddress(0));
}
void checkOuterFrame473(const Env &env, uint64_t entrySp)
{
    const uint32_t frame = static_cast<uint32_t>(entrySp) - 0x30u;
    GA2T_CHECK(t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(get64(frame + 0x00u) == pattern(16u));
    GA2T_CHECK(get64(frame + 0x08u) == pattern(17u));
    GA2T_CHECK(get64(frame + 0x10u) == pattern(18u));
    GA2T_CHECK(get64(frame + 0x18u) == pattern(19u));
    GA2T_CHECK(get64(frame + 0x20u) == kReturn);
}

void seekAccepted473(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    start473(env);
    seedStream473();
    seedFramework473(kFrameworkA473, kElement473);
    put32(kBytes473 + 4u, 0x800u);
    seedDispatchChild473(kElement473);
    stubs().results[0] = {1u};
    const uint64_t entrySp = entrySp473(env);
    const uint32_t result = static_cast<uint32_t>(invoke<&Game_SeekStreamOrDispatchChild_C07138>(
        env, guest, kEntry473, gptr<void>(kSelf473)));
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].a0 == kChild473 - 0x14u);
        GA2T_CHECK(stubs().seen[0].a1 == 0x800u);
        GA2T_CHECK(stubs().seen[0].sp + kCalloutGap + 0x40u == entrySp - 0x30u);
    }
    GA2T_CHECK(get32(kStream473 + 8u) == 0x900u);
    GA2T_CHECK(get32(kStream473 + 0x10u) == 0u);
    checkOuterFrame473(env, entrySp);
    GA2T_CHECK(env.preserved());
}

void missResetsStream473(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    start473(env);
    seedStream473();
    seedFramework473(kFrameworkA473, kElement473);
    put32(kElement473 + 0x40u, 1u); // C00347 returns zero before its child iteration.
    put32(kStream473 + 8u, kBytes473);
    put16(kBytes473 + 2u, 3u);
    put32(kGameSlot473, kGame473);
    put32(kGame473 + 0x71cu + 3u * 4u, 1u);
    put32(kElement473 + 0x48u, kDispatchEntries473);
    put32(kDispatchEntries473 + 3u * 4u, 0x76543210u);
    const uint64_t entrySp = entrySp473(env);
    const uint32_t result = static_cast<uint32_t>(invoke<&Game_SeekStreamOrDispatchChild_C07138>(
        env, guest, kEntry473, gptr<void>(kSelf473)));
    GA2T_CHECK(result == 1u);
    GA2T_CHECK(get32(kStream473 + 0x10u) == 0u);
    GA2T_CHECK(stubs().seen.empty());
    checkOuterFrame473(env, entrySp);
    GA2T_CHECK(env.preserved());
}

void dispatchFound473(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    start473(env);
    seedStream473();
    seedFramework473(kFrameworkA473, kElement473);
    seedDispatchChild473(kElement473);
    put16(kBytes473 + 2u, 3u);
    put32(kStream473 + 8u, kBytes473);
    put32(kGameSlot473, kGame473);
    put32(kGame473 + 0x71cu + 3u * 4u, 1u);
    // C00361 forwards the selected element-table word to the callback.
    put32(kDispatchEntries473 + 3u * 4u, 0x76543210u);
    stubs().results[0] = {0u, 1u}; // C00347 misses; C00361's second query finds the child.
    const uint64_t entrySp = entrySp473(env);
    const uint32_t result = static_cast<uint32_t>(invoke<&Game_SeekStreamOrDispatchChild_C07138>(
        env, guest, kEntry473, gptr<void>(kSelf473)));
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(stubs().seen.size() == 2u);
    if (stubs().seen.size() == 2u) {
        GA2T_CHECK(stubs().seen[0].a1 == 0x800u);
        GA2T_CHECK(stubs().seen[1].a1 == 0x76543210u);
        GA2T_CHECK(stubs().seen[1].a0 == kChild473 - 0x14u);
    }
    GA2T_CHECK(get32(kStream473 + 0x10u) == 0xfeedbeefu);
    checkOuterFrame473(env, entrySp);
    GA2T_CHECK(env.preserved());
}

void reloadsFramework473(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    start473(env);
    seedStream473();
    seedFramework473(kFrameworkA473, kElement473);
    seedDispatchChild473(kElement473);
    put32(kFrameworkB473 + 0x24u, 0u);
    reloadFramework473 = kFrameworkB473;
    stubs().effect = &reloadGlobalEffect473;
    stubs().results[0] = {0u};
    const uint64_t entrySp = entrySp473(env);
    const uint32_t result = static_cast<uint32_t>(invoke<&Game_SeekStreamOrDispatchChild_C07138>(
        env, guest, kEntry473, gptr<void>(kSelf473)));
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    GA2T_CHECK(get32(kFrameworkSlot473) == kFrameworkB473);
    GA2T_CHECK(get32(kStream473 + 0x10u) == 0xfeedbeefu);
    checkOuterFrame473(env, entrySp);
    GA2T_CHECK(env.preserved());
}
}

int runW473C07138()
{
    const int before = ::ga2test::counters().failures;
    const auto savedEnvironment = ::ga2::g_env;
    for (bool guest : {false, true}) {
        seekAccepted473(guest);
        missResetsStream473(guest);
        dispatchFound473(guest);
        reloadsFramework473(guest);
    }
    ::ga2::g_env = savedEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW473C07138);
}
#endif
GA2_END_DISC_NS
