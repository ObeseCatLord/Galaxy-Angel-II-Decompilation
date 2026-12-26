// Direct and guest-entry fixtures for C04099 and its C04091 condition-record effect.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000u, scene=0x910000u, data=0x920000u;
constexpr uint32_t records=0x940000u, list=0x950000u;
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
    const uint32_t words=data+wordOffsets[GA2_DISC];
    put32(words+2u*4u,77u);
    put32(words+3u*4u,55u);

    // One direct record resolves key 3; one table record maps key 2's value
    // to the first matching entry at index 1 (the later duplicate is ignored).
    put32(object+0x58u,records);
    put32(object+0x5cu,records+2u*0x20u);
    put32(records+4u,0u);
    put32(records+0x0cu,3u);
    put32(records+0x10u,0xaaaaaaaaU);
    const uint32_t mapped=records+0x20u;
    put32(mapped+4u,1u);
    put32(mapped+0x0cu,2u);
    put32(mapped+0x10u,0xbbbbbbbbU);
    put32(mapped+0x1cu,list);
    put32(list+4u,list+0x40u);
    put32(list+8u,list+0x58u);
    put32(list+0x40u,5u);
    put32(list+0x48u,77u);
    put32(list+0x50u,77u);

    // Zero marker invokes C04091 and then sets the marker to one.
    invoke<&C04099>(env,guest,kAddr_C04099,gptr<void>(object));
    GA2T_CHECK(get32(records+0x10u)==55u);
    GA2T_CHECK(get32(mapped+0x10u)==1u);
    GA2T_CHECK(get32(object+0x48u)==1u);
    GA2T_CHECK(get(env.ctx,2u)==1u);

    // A nonzero marker skips C04091, preserving these sentinels.
    put32(records+0x10u,0x13579bdfu);
    put32(mapped+0x10u,0x2468ace0u);
    put32(object+0x48u,0x87654321u);
    invoke<&C04099>(env,guest,kAddr_C04099,gptr<void>(object));
    GA2T_CHECK(get32(records+0x10u)==0x13579bdfu);
    GA2T_CHECK(get32(mapped+0x10u)==0x2468ace0u);
    GA2T_CHECK(get32(object+0x48u)==0x87654321u);
    GA2T_CHECK(get(env.ctx,2u)==static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0x87654321u))));
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW520C04099()
{
    const int before=::ga2test::counters().failures;
    pending(false);
    pending(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW520C04099);
}
GA2_END_DISC_NS
