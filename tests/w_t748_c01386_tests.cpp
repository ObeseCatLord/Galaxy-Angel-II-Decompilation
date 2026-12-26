#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kSingleton=0x2bcf40u,kFramework=0x2bcf3cu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kSingleton=0x2d9444u,kFramework=0x2d9440u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kSingleton=0x2bea40u,kFramework=0x2bea3cu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kSingleton=0x2e74e0u,kFramework=0x2e74dcu;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kSingleton=0x2da4ecu,kFramework=0x2da4e8u;
#else
#error C01386 is not present on this disc
#endif

constexpr uint32_t kExisting=0x00a40000u;
constexpr uint32_t kFrameworkMarker=0x00a41000u;

void runExistingSingleton(bool guest,uint32_t mode)
{
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    put32(kSingleton,kExisting);
    put32(kFramework,kFrameworkMarker);
    put32(kExisting,0x13579bdfu);
    put32(kExisting+4u,0x2468ace0u);
    put32(kExisting+0x20u,0xdeadbeefu);

    const uint32_t oldSp=get(e.ctx,29u);
    (void)invoke<&C01386>(e,guest,
        GA2_DISC_IS(ZETTAI)?0x153ec0u:
        GA2_DISC_IS(MUGEN_1)?0x157e48u:
        GA2_DISC_IS(MUGEN_2)?0x1547b8u:
        GA2_DISC_IS(EIGOU_1)?0x159df8u:0x158cb8u,mode);

    GA2T_CHECK(get(e.ctx,29u)==oldSp);
    GA2T_CHECK(get(e.ctx,31u)==kReturn);
    GA2T_CHECK(e.preserved());
    const uint32_t frame=oldSp-0x30u;
    GA2T_CHECK(get64(frame+0x00u)==pattern(16u));
    GA2T_CHECK(get64(frame+0x08u)==pattern(17u));
    GA2T_CHECK(get64(frame+0x10u)==pattern(18u));
    GA2T_CHECK(get64(frame+0x18u)==pattern(19u));
    GA2T_CHECK(get64(frame+0x20u)==kReturn);
    GA2T_CHECK(::ga2::load<uint32_t>(kSingleton)==kExisting);
    GA2T_CHECK(::ga2::load<uint32_t>(kFramework)==kFrameworkMarker);
    GA2T_CHECK(::ga2::load<uint32_t>(kExisting)==0x13579bdfu);
    GA2T_CHECK(::ga2::load<uint32_t>(kExisting+4u)==0x2468ace0u);
    GA2T_CHECK(::ga2::load<uint32_t>(kExisting+0x20u)==0xdeadbeefu);
}
}}

namespace tests {
int runW748C01386()
{
    const int before=::ga2test::counters().failures;
    runExistingSingleton(false,0u);
    runExistingSingleton(true,1u);
    runExistingSingleton(false,2u);
    runExistingSingleton(true,0xffffffffu);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW748C01386);
}
GA2_END_DISC_NS
