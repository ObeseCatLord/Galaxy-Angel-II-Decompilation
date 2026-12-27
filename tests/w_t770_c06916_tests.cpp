#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "w_t295_data_support.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

void modelIndex(bool guest, uint32_t kind, bool weapons, bool reserved)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();
    t181test::seedDefaultHeap();
    t157test::seedStdio();
    constexpr uint32_t obj = 0x940000u, path = 0x942000u, vt = 0x943000u, words = 0x944000u;
    constexpr uint32_t entry = GA2_DISC_IS(ZETTAI) ? 0x183b28u : 0x1855c8u;
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memset(mem(obj), 0, 0x1000u);
    std::memset(mem(words), 0xab, 16u);
    std::strcpy(reinterpret_cast<char *>(mem(path)), "ga2_missing_770.idx");
    if (weapons) {
        t295test::namedFile();
        strtodenv::seedDivisionTables();
        std::strcpy(reinterpret_cast<char *>(mem(path)), "map");
        constexpr uint32_t outer = GA2_DISC_IS(ZETTAI) ? 0x2e18a8u : 0x2e3548u;
        std::strcpy(reinterpret_cast<char *>(mem(outer)), "list");
        std::strcpy(reinterpret_cast<char *>(mem(outer + 16u)), "types");
        constexpr char idx[] = "[list]\n#0=map\n[types]\n#0=1\n#1=1\n#2=1\n#3=2\n";
        std::memcpy(mem(t295test::source), idx, sizeof(idx));
        put32(t295test::entry + 8u, sizeof(idx)-1u);
        if (reserved) {
            put32(obj+0x340u, 0x946000u);
            put32(obj+0x344u, 0x946000u);
            put32(obj+0x348u, 0x946010u);
        }
    }
    put32(obj + 0x168u, kind);
    const uint32_t selected = obj + (kind == 10u ? 0x650u : 0x628u);
    vtableSlot(selected, vt, 0x10u, 4, stubAddress(0));
    for (uint32_t slot : {0x80u, 0x88u, 0x90u, 0x60u})
        vtableSlot(selected, vt, slot, -4, stubAddress(1));
    vtableSlot(selected, vt, 0xa8u, 0, stubAddress(2));
    vtableSlot(obj + 8u, vt + 0x200u, 0x30u, 12, stubAddress(3));
    stubs().results[1] = {words, words + 4u, words + 8u, words + 12u};
    const uint32_t sp = get(env.ctx, 29u);
    invoke<&C06916>(env, guest, entry, gptr<void>(obj), gptr<const char>(path));
    if (weapons) {
        const uint32_t begin = get32(obj+0x340u);
        GA2T_CHECK(begin && get32(obj+0x344u) == begin+16u);
        if (begin && get32(obj+0x344u) == begin+16u) {
            for (unsigned i=0; i<4; ++i) {
                const uint32_t item = get32(begin+4u*i);
                GA2T_CHECK(item && get32(item) == (i==3 ? 2u : 1u));
            }
            GA2T_CHECK(get32(sp-0x400u+0x250u) == get32(begin+12u));
        }
    }
    GA2T_CHECK(get32(obj + 0x624u) == selected);
    GA2T_CHECK(get32(selected + 0x58u) == (kind == 10u ? obj : 0u));
    const auto &calls = stubs().seen;
    GA2T_CHECK(calls.size() == 7u);
    if (calls.size() == 7u) {
        GA2T_CHECK(calls[0].stub == 0u && calls[0].a0 == selected + 4u && calls[0].a1 == path);
        for (unsigned i = 1; i <= 4; ++i)
            GA2T_CHECK(calls[i].stub == 1u && calls[i].a0 == selected - 4u);
        GA2T_CHECK(calls[5].stub == 2u && calls[5].a0 == selected);
        GA2T_CHECK(calls[6].stub == 3u && calls[6].a0 == obj + 12u && calls[6].a1 == sp - 0x400u);
    }
    GA2T_CHECK(get32(words) == 1u && get32(words + 4u) == 0u);
    GA2T_CHECK(get32(words + 8u) == 1u && get32(words + 12u) == 0u);
    for (uint32_t off : {0x270u,0x274u,0x278u,0x27cu,0x280u,0x284u,0x298u})
        GA2T_CHECK(get32(obj + off) == 0x3f800000u);
    GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
}
}
int runW770C06916()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (uint32_t kind : {0u, 10u})
            modelIndex(guest, kind, false, false);
    for (bool guest : {false,true})
        for (bool reserved : {false,true})
            modelIndex(guest, 0u, true, reserved);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW770C06916);
}
GA2_END_DISC_NS
#endif
