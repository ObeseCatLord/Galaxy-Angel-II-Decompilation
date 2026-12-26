#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include <bit>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry[5]={0x153218u,0x157080u,0x153b08u,0x159070u,0x157f18u};
constexpr uint32_t kFrameworkSlot[5]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t kManagerSlot[5]={0x2bcf40u,0x2d9444u,0x2bea40u,0x2e74e0u,0x2da4ecu};
constexpr uint32_t kClearSlot[5]={0x2bcf30u,0x2d9434u,0x2bea30u,0x2e74d0u,0x2da4dcu};
constexpr uint32_t kBlendSlot[5]={0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
constexpr uint32_t kSceneSlot[5]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kFlagIndex[5]={0x8b3cu,0x9d90u,0x8b3cu,0xaea4u,0x9d94u};
constexpr uint32_t kStateOffset[5]={0xcf4u,0xe30u,0xcf4u,0x109cu,0xe34u};
constexpr uint32_t kSelf=0x00a20000u,kFramework=0x00a21000u;
constexpr uint32_t kManager=0x00a22000u,kScene=0x00a23000u;
constexpr uint32_t kFlags=0x00a24000u,kBlend=0x00a35000u;
constexpr uint32_t kMode=6u;

void seed()
{
    t44idx::setupLibc();
    t181test::seedDefaultHeap();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    put32(kData_Word_FontRefs_t173,1u);

    put32(kFrameworkSlot[GA2_DISC],kFramework);
    put32(kFramework+0x1cu,0x42u);
    put32(kManagerSlot[GA2_DISC],kManager);
    put32(kClearSlot[GA2_DISC],0xdeadbeefu);
    put32(kBlendSlot[GA2_DISC],kBlend);
    put32(kBlend,1u);
    put32(kBlend+4u,0u);
    put32(kBlend+8u,0x80000000u);
    put32(kBlend+0xcu,std::bit_cast<uint32_t>(1.0f));
    put32(kBlend+0x10u,std::bit_cast<uint32_t>(0.25f));

    put32(kSceneSlot[GA2_DISC],kScene);
    put32(kScene+0x1cu,kFlags);
    put32(kFlags+kFlagIndex[GA2_DISC],0x13579bdfu);
    // C01346 exits immediately for a null object at manager +4.
    put32(kManager+4u,0u);
}

void run(bool guest)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); seed();
    const uint32_t sp=get(e.ctx,29u);
    (void)invoke<&CScene_SaveLoad_vfn_1>(e,guest,kEntry[GA2_DISC],gptr<void>(kSelf),kMode);
    GA2T_CHECK(get(e.ctx,29u)==sp&&get(e.ctx,31u)==kReturn&&e.preserved());

    GA2T_CHECK(load<uint32_t>(kFrameworkSlot[GA2_DISC])==kFramework);
    GA2T_CHECK(load<uint32_t>(kFramework+0x1cu)==1u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x0cu)==0x42u);
    GA2T_CHECK(load<uint32_t>(kSelf+0x08u)==0u);
    GA2T_CHECK(load<uint32_t>(kManagerSlot[GA2_DISC])==kManager);
    GA2T_CHECK(load<uint32_t>(kClearSlot[GA2_DISC])==0u);
    GA2T_CHECK(load<uint32_t>(kManager+kStateOffset[GA2_DISC])==kMode);
    if(GA2_FAMILY_IS(A))
        GA2T_CHECK(load<uint32_t>(kManager+kStateOffset[GA2_DISC]+8u)==0u);
    else
        GA2T_CHECK(load<uint32_t>(kManager+kStateOffset[GA2_DISC]+8u)==0x13579bdfu);
    GA2T_CHECK(load<uint32_t>(kBlend)==1u);
    GA2T_CHECK(load<uint32_t>(kBlend+4u)==1u);
    GA2T_CHECK(load<uint32_t>(kBlend+8u)==0x80000000u);
    GA2T_CHECK(load<uint32_t>(kBlend+0xcu)==std::bit_cast<uint32_t>(0.5f));
    GA2T_CHECK(load<uint32_t>(kBlend+0x10u)==std::bit_cast<uint32_t>(0.125f));
}
}}

namespace tests {
int runW749C01354()
{
    const int before=::ga2test::counters().failures;
    run(false); run(true);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW749C01354);
}
GA2_END_DISC_NS
