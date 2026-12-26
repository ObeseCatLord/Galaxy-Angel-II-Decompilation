#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
#if GA2_FAMILY_IS(A)
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t unit6885 = 0x900000u;
constexpr uint32_t target6885 = 0x920000u;
constexpr uint32_t vtable6885 = 0x930000u;
constexpr uint32_t kDtBits6885 = 0x3e800000u;

void setup6885(Env &env, uint32_t active, uint32_t mode, uint32_t targetFlag, uint32_t targetWord)
{
    clearArena();
    env.prepare();
    stubs().reset();
    put32(unit6885 + 0x2f0u, active);
    put32(unit6885 + 0x2f4u, mode);
    put32(unit6885 + 0x2f8u, 0x11223344u);
    put32(unit6885 + 0x2fcu, target6885);
    put32(unit6885 + 0x1f4u, 0u);
    put32(unit6885 + 0x5ecu, 0x55667788u);
    put32(unit6885 + 8u, vtable6885);
    put16(vtable6885 + 0x28u, static_cast<uint16_t>(-8));
    put32(vtable6885 + 0x2cu, stubAddress(0));
    put32(target6885 + 0x364u, targetFlag);
    put32(target6885 + 0x1d0u, targetWord);
    stubs().peekAddress = unit6885 + 0x2f4u;
}

void checkMode6885(bool guest, uint32_t mode, uint32_t active, uint32_t targetFlag, uint32_t targetWord)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup6885(env, active, mode, targetFlag, targetWord);
    invoke<&CUnit_vfn_4_C06885>(env, guest, kAddr_CUnit_vfn_4_C06885, gptr<void>(unit6885), 0.25f);
    const bool callAim = active == 1u && mode == 2u && targetFlag != 0u && targetWord != 0u;
    if (callAim) {
        GA2T_CHECK(stubs().seen.size() == 1u);
        if (!stubs().seen.empty()) {
            const auto &call = stubs().seen[0];
            GA2T_CHECK(call.stub == 0u);
            GA2T_CHECK(call.a0 == unit6885 - 8u);
            GA2T_CHECK(call.f12 == kDtBits6885 && call.f20 == kDtBits6885);
            const bool bridge = call.ra == 0x10u;
            GA2T_CHECK(call.sp == kStack - 0x30u - (bridge ? kCalloutGap : 0u));
            GA2T_CHECK(call.frame[bridge ? 2u : 0u] == pattern(16u));
            GA2T_CHECK(call.frame[bridge ? 3u : 1u] == kReturn);
            GA2T_CHECK(call.peek == 2u);
        }
        GA2T_CHECK(get32(unit6885 + 0x2f4u) == 2u);
        GA2T_CHECK(get32(unit6885 + 0x2fcu) == target6885);
    } else if (active == 1u && (mode == 2u || mode == 3u)) {
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(get32(unit6885 + 0x2f4u) == 0u);
        GA2T_CHECK(get32(unit6885 + 0x2f8u) == 0u);
        GA2T_CHECK(get32(unit6885 + 0x5ecu) == 0u);
        GA2T_CHECK(get32(unit6885 + 0x2fcu) == unit6885);
    } else {
        GA2T_CHECK(stubs().seen.empty());
        GA2T_CHECK(get32(unit6885 + 0x2f4u) == mode);
        GA2T_CHECK(get32(unit6885 + 0x2fcu) == target6885);
    }
    GA2T_CHECK(env.preserved());
}
}
#endif

int runW447C06885()
{
    const auto previousEnvironment = ::ga2::g_env;
    const int before = ::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for (bool guest : {false, true}) {
        checkMode6885(guest, 2u, 1u, 1u, 8u);
        checkMode6885(guest, 2u, 1u, 0u, 8u);
        checkMode6885(guest, 2u, 1u, 1u, 0u);
        checkMode6885(guest, 3u, 1u, 0u, 8u);
        checkMode6885(guest, 2u, 0u, 1u, 8u);
        checkMode6885(guest, 12u, 1u, 1u, 8u);
    }
#endif
    ::ga2::g_env = previousEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW447C06885);
}
GA2_END_DISC_NS
