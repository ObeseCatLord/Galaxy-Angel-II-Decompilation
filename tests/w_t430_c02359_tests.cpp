#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t64.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry[]{0, 0x19de90, 0, 0x1a3330, 0x19ea18};
constexpr uint32_t task = 0x900000, holder = 0x910000, owner = 0x920000, record = 0x930000;

void noHit(bool guest, bool alternate)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(kData_Holder_t64, holder);
    put32(holder + 0x178, owner);
    put32(holder + (GA2_DISC_IS(EIGOU_1) ? 0x4f0 : 0x450), 4);
    put32(owner + 0x174, 0);
    put32(task + 0x64, record);
    constexpr bool eigou1 = GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t peer = 0x940000, active = 0x950000;
    put32(task + 0x90, peer);
    put32(peer + 0x168, 0);
    put32(holder + (eigou1 ? 0x5fc : 0x554), 3);
    put32(holder + 0x178 + 12, active);
    put32(active + (eigou1 ? 0x3ec : 0x3bc), 1);
    put32(active + (eigou1 ? 0x360 : 0x340), peer);
    put32(peer + (eigou1 ? 0x3ec : 0x3bc), 1);
    put32(active + (eigou1 ? 0xd74 : 0xc74), alternate ? 7 : 0);
    if (eigou1) put32(record + 0x38, floatBitsOf(6.f));
    put32(record + (eigou1 ? 0x3c : 0x38), floatBitsOf(15.f));
    put32(record + 0x34, floatBitsOf(eigou1 ? -2.f : 6.f));
    put32(record + 0x18, floatBitsOf(2.f));
    put32(record + 0x1c, floatBitsOf(10.f));
    put32(task + 0x8c, floatBitsOf(3.f));
    put32(task + 0x68, floatBitsOf(4.f));
    put32(task + 0x6c, floatBitsOf(5.f));
    put32(task + 0x70, floatBitsOf(6.f));
    put32(task + 0x74, floatBitsOf(7.f));
    put32(task + 0x78, floatBitsOf(8.f));
    put32(task + 0x7c, floatBitsOf(9.f));
    put32(task + 0x80, floatBitsOf(2.f));
    put32(task + 0x84, floatBitsOf(3.f));
    put32(task + 0x88, floatBitsOf(4.f));
    env.prepare();
    invoke<&C02359>(env, guest, entry[GA2_DISC], gptr<void>(task), 0.5f);
    GA2T_CHECK(get32(task + 0x68) == floatBitsOf(7.f));
    GA2T_CHECK(get32(task + 0x6c) == floatBitsOf(8.f));
    GA2T_CHECK(get32(task + 0x70) == floatBitsOf(9.f));
    GA2T_CHECK(get32(task + 0x74) == floatBitsOf(8.f));
    GA2T_CHECK(get32(task + 0x78) == floatBitsOf(9.5f));
    GA2T_CHECK(get32(task + 0x7c) == floatBitsOf(11.f));
    GA2T_CHECK(get32(task + 0x8c) == floatBitsOf(alternate ? 6.f : 4.f));
    GA2T_CHECK(get32(kStack - 0xf0) == floatBitsOf(1.f));
    GA2T_CHECK(get32(kStack - 0xec) == floatBitsOf(1.5f));
    GA2T_CHECK(get32(kStack - 0xe8) == floatBitsOf(2.f));
    GA2T_CHECK(env.preserved());
}
}
int runW430C02359()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        noHit(guest, false);
        noHit(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW430C02359);
}
GA2_END_DISC_NS
#endif
