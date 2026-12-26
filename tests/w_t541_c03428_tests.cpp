// Direct and guest-entry tests for C03428's real fixed-pool creation call.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t171.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t framework=0x00a00000u, poolMemory=0x00c00000u, allocatorContext=0x00a10000u;
constexpr uint32_t frameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t effectPools[]{0x2cda08u,0x2ea038u,0x2cf528u,0x2f8138u,0x2eb0e8u};
constexpr int32_t blockSizes[]{0x6c,0x6c,0x6c,0x74,0x6c};
constexpr int32_t blockCount=3;

void pool(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    const uint32_t size=static_cast<uint32_t>(blockSizes[GA2_DISC]);
    const uint32_t bytes=size*static_cast<uint32_t>(blockCount);
    std::memset(mem(poolMemory),0,bytes);
    put32(frameworkSlots[GA2_DISC],framework);
    put32(framework+0x2cu,allocatorContext);
    put32(framework+0x30u,stubAddress(0));
    stubs().results[0].push_back(poolMemory);

    invoke<&C03428>(env,guest,kAddr_C03428,blockCount);
    const uint32_t target=effectPools[GA2_DISC];
    GA2T_CHECK(stubs().seen.size()==1u);
    if (!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].stub==0u);
        GA2T_CHECK(stubs().seen[0].a0==allocatorContext);
        GA2T_CHECK(stubs().seen[0].a1==bytes);
        GA2T_CHECK(stubs().seen[0].a2==0x10u);
        GA2T_CHECK(stubs().seen[0].a3==kData_Str_PoolName_t171);
    }
    GA2T_CHECK(get32(target)==poolMemory);
    GA2T_CHECK(get32(target+4u)==size);
    GA2T_CHECK(get32(target+8u)==static_cast<uint32_t>(blockCount));
    GA2T_CHECK(get32(target+0x0cu)==static_cast<uint32_t>(blockCount));
    GA2T_CHECK(get32(target+0x10u)==poolMemory+2u*size);
    GA2T_CHECK(get32(target+0x14u)==framework+0x2cu);
    GA2T_CHECK(get32(poolMemory)==0u);
    GA2T_CHECK(get32(poolMemory+size)==poolMemory);
    GA2T_CHECK(get32(poolMemory+2u*size)==poolMemory+size);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW541C03428()
{
    const int before=::ga2test::counters().failures;
    pool(false);
    pool(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW541C03428);
}
GA2_END_DISC_NS
