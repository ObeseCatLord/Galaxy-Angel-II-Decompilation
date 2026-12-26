#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_n5_c.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace t181test;
constexpr uint32_t s = 0x800000, game = 0x810000, other = 0x820000;
constexpr uint32_t table = 0x830000, object = 0x840000, vtable = 0x850000;
constexpr uint32_t entries = 0x860000, desc = 0x870000, bank = 0x880000;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entry = 0x1818c0, root = 0x2f7070, flag = 0x2f7604, sound = 0x2f75dc;
constexpr uint32_t selected = 0x5fc, enabled = 0xb90, command = 0x4f0, slot = 0x48;
constexpr uint32_t state = 0x354, pending = 0x35c, target = 0x360, hold = 0x398;
constexpr uint32_t mode = 0x3a4, begin = 0x3c4, aim = 0x720, anim = 0xb50;
constexpr uint32_t current = 0x224, limit = 0x228, randomize = 0x238, pair = 0x3f8;
constexpr uint32_t health = 0x208, active = 0x3ec, threshold = 0x30c1a0;
#else
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry = 0x17daa0, root = 0x2e8fbc, flag = 0x2e9554, sound = 0x2e952c;
#else
constexpr uint32_t entry = 0x17e5c0, root = 0x2ea06c, flag = 0x2ea604, sound = 0x2ea5dc;
#endif
constexpr uint32_t selected = 0x554, enabled = 0xa84, command = 0x450, slot = 0x40;
constexpr uint32_t state = 0x334, pending = 0x33c, target = 0x340, hold = 0x378;
constexpr uint32_t mode = 0x384, begin = 0x394, aim = 0x648, anim = 0xa50;
constexpr uint32_t current = 0x218, limit = 0x21c, randomize = 0x22c, pair = 0x3c8;
constexpr uint32_t health = 0x204, active = 0x3bc, threshold = s + 0x3a0;
#endif

void reset1957(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    stubs().reset();
    put32(root, game);
    put32(flag, 0);
    put32(s + 0x168, 7);
    put32(s + 0x170, 3);
    put32(s + state, 9);
    put32(s + pending, 2);
    put32(s + aim, 2);
    put32(s + target, other);
    put32(s + (GA2_DISC_IS(EIGOU_1) ? 0x240u : 0x234u), 11);
    put32(s + 8, table);
    put16(table + slot, 0xfff0);
    put32(table + slot + 4, stubAddress(0));
    put32(other + active, 1);
    put32(other + health, 1);
    put32(s + 0x190, floatBitsOf(4.f));
    put32(s + 0x194, floatBitsOf(6.f));
    put32(other + 0x190, floatBitsOf(1.f));
    put32(other + 0x194, floatBitsOf(2.f));
#if GA2_DISC_IS(EIGOU_1)
    put32(other + 0x184, 1);
    put32(other + 0x16c, 0x14);
    put32(other + 0x7c0, floatBitsOf(0.5f));
    put32(other + 0x968, floatBitsOf(3.f));
    put32(s + 0x764, object);
#else
    put32(other + 0x16c, 0xa);
    put32(other + 0x6e0, floatBitsOf(0.5f));
    put32(other + 0x860, floatBitsOf(3.f));
    put32(s + 0x684, object);
#endif
    put32(s + begin, entries);
    put32(s + begin + 4, entries + 8);
    put32(entries, desc);
    put32(entries + 4, desc + 0x100);
    put32(entries + 8, desc + 0x200);
    put32(desc + 0x100, 3);
    put32(desc + 0x200, 3);
    put32(object, vtable);
    put16(vtable + 0x28, 0xfff8);
    put32(vtable + 0x2c, stubAddress(1));
    put16(vtable + 0x38, 0x10);
    put32(vtable + 0x3c, stubAddress(2));
    put32(threshold, floatBitsOf(3.25f));
    stubs().peekAddress = s + anim;
}

void cases1957(Env &env, bool guest)
{
    auto run = [&] {
        invoke<&CUnitCrest_vfn_12>(env, guest, entry, gptr<void>(s), 0.375f);
        GA2T_CHECK(env.preserved());
    };
    for (uint32_t action : {1u, 2u})
    {
        reset1957(env);
        put32(game + selected, 7);
        put32(game + enabled, 1);
        put32(game + command, action);
        put32(flag, 1);
        run();
        GA2T_CHECK(get32(s + state) == 2 && get32(s + aim) == 0);
        GA2T_CHECK(stubs().seen.size() == 1);
        if (!stubs().seen.empty())
        {
            const auto &call = stubs().seen.front();
            GA2T_CHECK(call.stub == 0 && call.a0 == s - 16);
            const bool bridge = call.ra == 0x10u;
            GA2T_CHECK(call.sp == kStack - 0x40u - (bridge ? kCalloutGap : 0u));
            GA2T_CHECK(call.frame[bridge ? 4u : 2u] == kReturn && get64(kStack - 0x40u) == pattern(16));
            GA2T_CHECK(call.f21 == floatBitsOf(0.375f));
        }
    }
    for (uint32_t invalid : {0u, active, health, 0x184u})
    {
        if (invalid == 0x184 && !GA2_DISC_IS(EIGOU_1)) continue;
        for (uint32_t held : {0u, 1u})
        {
            reset1957(env);
            if (invalid) put32(other + invalid, invalid == health ? 0xffffffffu : 0);
            else put32(s + target, 0);
            put32(s + hold, held);
            put32(s + randomize, 1);
            put32(kData_RngState_7fd890, 0);
            put32(kData_RngState_7fd890 + 8, 0);
            run();
            GA2T_CHECK(get32(s + target) == (held ? (invalid ? other : 0u) : s));
            GA2T_CHECK(get32(s + state) == (held ? 9u : 0u));
            GA2T_CHECK(get32(s + pending) == (held ? 2u : 0u));
            GA2T_CHECK(get32(s + aim) == (held ? 2u : 0u));
            GA2T_CHECK(get32(s + (GA2_DISC_IS(EIGOU_1) ? 0x240u : 0x234u)) == (held ? 11u : 0u));
            GA2T_CHECK(get32(s + pair + 4) == floatBitsOf(held ? 0.f : 1.5f));
        }
    }
    // Length 5 minus 0.5 times 3 gives 3.5, including the equality case.
    // With a clear busy flag the subsequent aim update transitions 4 back to 3.
    for (uint32_t busy : {0u, 1u})
    for (float bound : {3.25f, 3.5f, 3.75f})
    {
        reset1957(env);
        put32(s + mode, 1);
        put32(s + (GA2_DISC_IS(EIGOU_1) ? 0x294u : 0x288u), busy);
        put32(desc + 0x118, floatBitsOf(bound));
        run();
        GA2T_CHECK(get32(s + aim) == (!busy || bound < 3.5f ? 3u : 4u));
        GA2T_CHECK(stubs().seen.empty());
    }
    for (uint32_t value : {5u, 6u, 0xffffffffu})
    {
        reset1957(env);
        put32(game + selected, 7);
        put32(game + enabled, 1);
        put32(s + 0x170, 0xe);
        put32(s + aim, value);
        run();
        GA2T_CHECK(get32(s + aim) == (value == 6 ? 2u : value));
        GA2T_CHECK(get32(s + state) == 2);
    }
    for (uint32_t kind : {3u, 0xeu})
    {
        reset1957(env);
        put32(s + 0x170, kind);
        put32(s + limit, 0xffffffffu);
        run();
        GA2T_CHECK(get32(s + state) == (kind == 3 ? 0u : 2u));
        GA2T_CHECK(get32(s + pending) == 0 && get32(s + target) == other);
    }
    for (uint64_t result : {1ull, 0x100000001ull})
    {
        reset1957(env);
        put32(s + anim, 1);
        put32(s + 0x170, 0xe);
        stubs().results[2] = {result};
        run();
        GA2T_CHECK(get32(s + anim) == (result == 1 ? 1u : 2u));
        const auto &calls = stubs().seen;
        GA2T_CHECK(calls.size() == (result == 1 ? 1u : 2u));
        if (!calls.empty())
        {
            GA2T_CHECK(calls[0].stub == 2 && calls[0].a0 == object + 16 && calls[0].a1 == object);
            GA2T_CHECK(calls[0].f20 == floatBitsOf(3.5f));
        }
        if (calls.size() == 2)
        {
            GA2T_CHECK(calls[1].stub == 1 && calls[1].a0 == object - 8);
            GA2T_CHECK(calls[1].a1 == 2 && calls[1].a2 == object && calls[1].peek == 2);
        }
    }
    reset1957(env);
    put32(threshold, floatBitsOf(3.5f));
    seedDefaultHeap();
    const auto handles = C00059(0x144c);
    Common_InitRaHandleTables_C00077(handles);
    put32(kData_Word_C00090_HandleTable_t131, handles.addr);
    put32(sound, bank);
    stubs().results[2] = {1};
    run();
    GA2T_CHECK(get32(s + anim) == 1 && get32(s + 0x10) != 0);
    GA2T_CHECK(stubs().seen.size() == 2);
    if (stubs().seen.size() == 2)
    {
        GA2T_CHECK(stubs().seen[0].stub == 1 && stubs().seen[0].a1 == 1);
        GA2T_CHECK(stubs().seen[1].stub == 2);
    }
}
}

int runW425C01957()
{
    const int before = ::ga2test::counters().failures;
    const auto saved = ::ga2::g_env;
    {
        Env env;
        GA2T_CHECK(env.ok);
        if (env.ok)
            for (bool guest : {false, true}) cases1957(env, guest);
    }
    ::ga2::g_env = saved;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW425C01957);
}
#endif
GA2_END_DISC_NS
