// Direct and guest-entry fixtures for C04100 and its C04092 condition-record effect.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000u, scene=0x910000u, data=0x920000u, records=0x940000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t wordOffsets[]{0x5c54u,0x7324u,0x5c5cu,0x769cu,0x7328u};

void setup(Env& env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(object),0,0x100u);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1cu,data);
}

void pending(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    const uint32_t target=data+wordOffsets[GA2_DISC];
    put32(object+0x58u,records);
    put32(object+0x5cu,records+0x20u);
    put32(records+4u,0u);
    put32(records+0x0cu,3u);
    put32(records+0x10u,0x89abcdefu);
    put32(target+3u*4u,0x11223344u);

    // The zero marker skips C04092 and leaves the target untouched.
    invoke<&C04100>(env,guest,kAddr_C04100,gptr<void>(object));
    GA2T_CHECK(get32(target+3u*4u)==0x11223344u);
    GA2T_CHECK(get32(object+0x48u)==0u);
    GA2T_CHECK(get(env.ctx,2u)==0u);

    // A pending marker runs C04092 over the non-empty record and clears itself.
    put32(object+0x48u,0xfeed1234u);
    invoke<&C04100>(env,guest,kAddr_C04100,gptr<void>(object));
    GA2T_CHECK(get32(target+3u*4u)==0x89abcdefu);
    GA2T_CHECK(get32(object+0x48u)==0u);
    GA2T_CHECK(get(env.ctx,2u)==static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0xfeed1234u))));
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW519C04100()
{
    const int before=::ga2test::counters().failures;
    pending(false);
    pending(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW519C04100);
}
GA2_END_DISC_NS
