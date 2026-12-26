// Synthetic direct and guest checks for C02656's inactive-state timer and expiration path.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self = 0x009a0000u, root = 0x009b0000u, record = 0x009c0000u;
constexpr uint32_t bank = 0x009d0000u, children = 0x009e0000u, keyTable = 0x009f0000u;
constexpr uint32_t child = 0xa00000, vtable = 0xa10000, peer = 0xa20000;
constexpr uint32_t enabled = GA2_FAMILY_IS(A) ? 0x5f8 : GA2_DISC_IS(EIGOU_1) ? 0xb90 : 0xa84;
constexpr uint32_t state = GA2_FAMILY_IS(A) ? 0x5ec : GA2_DISC_IS(EIGOU_1) ? 0x720 : 0x648;
constexpr uint32_t keys = GA2_FAMILY_IS(A) ? 0x71c : GA2_DISC_IS(EIGOU_1) ? 0xdac : 0xbc0;
constexpr uint32_t table = GA2_FAMILY_IS(A) ? 0x174 : 0x178;
constexpr uint32_t toggle = GA2_FAMILY_IS(A) ? 0x9b4 : GA2_DISC_IS(EIGOU_1) ? 0xba4 : 0xaa4;
constexpr uint32_t reset = GA2_FAMILY_IS(A) ? 0x994 : GA2_DISC_IS(EIGOU_1) ? 0xb74 : 0xa74;
constexpr uint32_t count = GA2_FAMILY_IS(A) ? 0x1d0 : GA2_DISC_IS(EIGOU_1) ? 0x208 : 0x204;
constexpr uint32_t roots[]{0x2cca6cu, 0x2e8fbcu, 0x2ce58cu, 0x2f7070u, 0x2ea06cu};
constexpr uint32_t banks[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
void setup(Env &env)
{
    clearArena();
    env.prepare();
    put32(self + 4u, 0u);
    put32(self + 8u, floatBitsOf(4.75f));
    put32(self + 0xcu, 0u);
    put32(roots[GA2_DISC], root);
    put32(banks[GA2_DISC], bank);
    put32(bank + 0x24u, children);
    put32(children + 0x48u, keyTable);
    put32(root + table, record);
    put32(root + (GA2_FAMILY_IS(A) ? 0x544u : (GA2_DISC_IS(EIGOU_1) ? 0x5fcu : 0x554u)), 0u);
    put32(children, child);
    vtableSlot(child, vtable, 0x10, -4, stubAddress(0));
    vtableSlot(child, vtable, 8, 12, stubAddress(1));
    put32(record + count, 7);
    put32(record + reset, 0x55);
    put32(record + (GA2_FAMILY_IS(A) ? 0x620 : GA2_DISC_IS(EIGOU_1) ? 0x760 : 0x680), 0xffffffffu);
}
void key(uint32_t index)
{
    put32(root + keys + index * 4, 1);
    put32(keyTable + index * 4, index + 0x100);
}
void call(Env &env, bool guest)
{
    invoke<&C02656>(env, guest, kAddr_C02656, gptr<void>(self), 0.125f);
    GA2T_CHECK(env.preserved());
}
void toggleCase(bool guest, bool active, bool old, int32_t life, bool pending)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setup(env);
    put32(root + enabled, active);
    put32(record + toggle, old);
    put32(self + 0xc, pending);
    put32(root + table + 12, peer);
    put32(peer + (GA2_FAMILY_IS(A) ? 0x364 : GA2_DISC_IS(EIGOU_1) ? 0x3ec : 0x3bc), 1);
    put32(peer + count, life);
    key(0x18);
    stubs().results[0] = {0x100000000ull};
    call(env, guest);
    GA2T_CHECK(stubs().seen.size() == (active ? 1u : 0u));
    if (!stubs().seen.empty())
    {
        GA2T_CHECK(stubs().seen[0].a0 == child - 4);
        GA2T_CHECK(stubs().seen[0].a1 == 0x118);
    }
    const bool on = active && !old && life > 0;
    GA2T_CHECK(get32(record + toggle) == (active ? on : old));
    GA2T_CHECK(get32(record + reset) == (active && !on ? 0u : 0x55u));
    const bool held = pending && (!active || old);
    GA2T_CHECK(get32(self + 0xc) == held);
    GA2T_CHECK(get32(self + 8) == floatBitsOf(held ? 4.75f : 4.875f));
}
void stateCase(bool guest, bool alternate, bool first, bool second)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setup(env);
    put32(root + enabled, 1);
    put32(record + state, 9);
#if GA2_FAMILY_IS(A)
    key(0x1f);
    key(0x20);
    put32(record + 0xab0, alternate);
    put32(record + 0xab4, 3);
    stubs().results[0] = {first, second};
    call(env, guest);
    const int delta = static_cast<int>(first) - static_cast<int>(second);
    GA2T_CHECK(get32(record + 0xab4) == static_cast<uint32_t>(3 + (alternate ? delta : -delta)));
    GA2T_CHECK(stubs().seen.size() == 2);
#else
    key(0x20);
    key(0x21);
    constexpr uint32_t base = GA2_DISC_IS(EIGOU_1) ? 0xd54 : 0xc54;
    put32(record + base + 0x24, alternate);
    put32(record + base + 4, 11);
    put32(record + base + 8, 22);
    put32(record + base + 12, 33);
    put32(record + base + 24, 44);
    put32(record + base + 28, 55);
    stubs().results[1] = {first, second};
    call(env, guest);
    const bool copy99 = alternate ? first : !first && second;
    GA2T_CHECK(get32(record + base) == (copy99 ? 22u : first || second ? 33u : 11u));
    GA2T_CHECK(get32(record + base + 20) == (copy99 ? 55u : 44u));
    GA2T_CHECK(stubs().seen.size() == (first ? 1u : 2u));
#endif
}
void timer(bool guest, float elapsed, float dt, float expected, bool expires)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setup(env);
    put32(self + 8u, floatBitsOf(elapsed));
    (void)invoke<&C02656>(env, guest, kAddr_C02656, gptr<void>(self), dt);
    GA2T_CHECK(get32(self + 8u) == floatBitsOf(expires ? 0.f : expected));
    GA2T_CHECK(get32(self + 0xcu) == (expires ? 1u : 0u));
    GA2T_CHECK(env.preserved());
}
} // namespace
int runW427C02656()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        toggleCase(guest, false, false, 1, true);
        toggleCase(guest, true, true, 1, true);
        toggleCase(guest, true, false, -1, true);
        toggleCase(guest, true, false, 1, true);
        toggleCase(guest, true, false, 1, false);
        for (bool alternate : {false, true})
            for (bool first : {false, true})
                for (bool second : {false, true})
                    stateCase(guest, alternate, first, second);
        timer(guest, 4.75f, 0.125f, 4.875f, false);
        timer(guest, 4.75f, 0.25f, 5.f, true);
        timer(guest, 4.75f, 0.5f, 5.25f, true);
        Env env;
        GA2T_CHECK(env.ok);
        if (env.ok)
        {
            setup(env);
            put32(self + 4, 1);
            call(env, guest);
            GA2T_CHECK(get32(self + 8) == floatBitsOf(4.75f));
            GA2T_CHECK(stubs().seen.empty());
        }
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW427C02656);
} // namespace tests
GA2_END_DISC_NS
