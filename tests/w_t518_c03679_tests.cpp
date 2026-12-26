// C03679 always takes C03675's release path; verify the bit clear and real node releases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry518 = 0x1e5120u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry518 = 0x1fd800u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry518 = 0x1e6bc8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry518 = 0x208038u;
#else
constexpr uint32_t kEntry518 = 0x1fe3e0u;
#endif
constexpr uint32_t scene518=0x900000u, sceneData518=0x910000u, self518=0x920000u;
constexpr uint32_t blocks518=0x930000u, sentinel518=0x940000u;
constexpr uint32_t sceneSlots518[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t bitOffsets518[]{0x134u,0x1804u,0x13cu,0x1b3cu,0x1808u};

void case518(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    put32(sceneSlots518[GA2_DISC],scene518);
    put32(scene518+0x1cu,sceneData518);
    put32(sceneData518+bitOffsets518[GA2_DISC],0xabu);

    const gptr<void> pool(kData_Pool_CgNodes_t173);
    AxlFixedMemPool_Init(pool,blocks518,0x100u,0x40u);
    const uint32_t first=AxlFixedMemPool_Alloc(pool).addr;
    const uint32_t second=AxlFixedMemPool_Alloc(pool).addr;
    put32(first,second); put32(first+4u,sentinel518); put32(first+8u,9u);
    put32(second,sentinel518); put32(second+4u,first); put32(second+8u,9u);
    put32(sentinel518,first); put32(sentinel518+4u,second);
    put32(self518+0x48u,sentinel518); put32(self518+0x4cu,first);
    put32(self518+0x50u,second); put32(self518+0x5cu,2u);

    invoke<&Game_ReleaseEventParticle_C03679>(env,guest,kEntry518,gptr<void>(self518));
    GA2T_CHECK(get32(sceneData518+bitOffsets518[GA2_DISC])==0xa9u);
    GA2T_CHECK(get32(self518+0x4cu)==0u && get32(self518+0x50u)==0u && get32(self518+0x5cu)==0u);
    GA2T_CHECK(get32(sentinel518)==sentinel518 && get32(sentinel518+4u)==sentinel518);
    GA2T_CHECK(get32(kData_Pool_CgNodes_t173+0x10u)==second);
    GA2T_CHECK(env.preserved());
}
}

int runW518C03679()
{
    const int before=counters().failures;
    case518(false);
    case518(true);
    return counters().failures-before;
}
GA2T_REGISTER(runW518C03679);
}
GA2_END_DISC_NS
