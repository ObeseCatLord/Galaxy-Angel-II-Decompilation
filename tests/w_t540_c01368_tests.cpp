// Direct and guest-entry tests for the version gate and real saved-record merges.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t9.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00900000u, root=0x00910000u, node=0x00920000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t sourceOffsets[]{0xa54u,0xb90u,0xa54u,0xdfcu,0xb94u};
constexpr uint32_t destinationBias[]{0u,8u,8u,8u,0xcu};

void setup(Env& env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(self),0,0x6000u);
    std::memset(mem(node),0,0x6000u);
    put32(kData_Word_2bcabc,1u);
    put32(kData_Word_2bce74,2u);
}
void versions(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env);

    // Unequal versions take the early branch and do not create or merge a scene.
    put32(sceneSlots[GA2_DISC],0u);
    put32(self+sourceOffsets[GA2_DISC]+4u,0x12345678u);
    invoke<&C01368>(env,guest,kAddr_C01368,gptr<void>(self));
    GA2T_CHECK(get32(sceneSlots[GA2_DISC])==0u);
    GA2T_CHECK(get32(self+sourceOffsets[GA2_DISC]+4u)==0x12345678u);
    GA2T_CHECK(get(env.ctx,2u)==((sceneSlots[GA2_DISC]+0x8000u)&0xffff0000u));

    // Equal versions use the already initialized scene and merge independently
    // seeded header/record words through the disc's real merge callee.
    put32(kData_Word_2bce74,1u);
    const uint32_t destination=node+0x100u;
    put32(root+0x1cu,destination-destinationBias[GA2_DISC]);
    put32(sceneSlots[GA2_DISC],root);
    const uint32_t source=0x00930000u;
    put32(self+sourceOffsets[GA2_DISC],source);
    put32(destination+4u,0x11u); put32(source+4u,0x22u);
    put32(destination+8u,0x01u); put32(source+8u,0x40u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(destination+0x28u,0x04u); put32(source+0x28u,0x20u);
#else
#if GA2_DISC_IS(EIGOU_1)
    put32(destination+0x88u,0x04u); put32(source+0x88u,0x20u);
#else
    put32(destination+0x48u,0x04u); put32(source+0x48u,0x20u);
#endif
#endif
    invoke<&C01368>(env,guest,kAddr_C01368,gptr<void>(self));
    GA2T_CHECK(get32(destination+4u)==0x33u);
    GA2T_CHECK(get32(destination+8u)==0x41u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(get32(destination+0x28u)==0x24u);
#elif GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(destination+0x88u)==0x24u);
#else
    GA2T_CHECK(get32(destination+0x48u)==0x24u);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW540C01368()
{
    const int before=::ga2test::counters().failures;
    versions(false);
    versions(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW540C01368);
}
GA2_END_DISC_NS
