#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry[]{0x2208a0u,0x23a2c0u,0x222350u,0x246fc0u,0x23b330u};
constexpr uint32_t object=0x900000u;

void check(bool guest, int32_t count, int32_t pos, int32_t mode, int32_t start, int32_t end)
{
    Env env;
    if (!env.ok) return;
    clearArena();
    env.prepare();
    put32(object+0x6cu,static_cast<uint32_t>(count));
    put32(object+0x70u,static_cast<uint32_t>(pos));
    put32(object+0x30u,static_cast<uint32_t>(mode));
    put32(object+4u,static_cast<uint32_t>(start));
    put32(object+0xcu,static_cast<uint32_t>(end));
    const int32_t adjusted=pos+31;
    const int32_t rounded=adjusted<0?pos+62:adjusted;
    const int32_t expected=(count+(rounded>>5))*4+(mode?end-start:0)+20;
    const int32_t got=invoke<&C04507>(env,guest,entry[GA2_DISC],gptr<void>(object));
    GA2T_CHECK(got==expected);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW430C04507()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        check(guest,7,19,0,13,61);
        check(guest,0xffff,0xffff,1,61,13);
        check(guest,7,-64,0,0,0);
        check(guest,7,-50,1,23,91);
        check(guest,0x10000,0x10000,1,7,43);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW430C04507);
}
GA2_END_DISC_NS
