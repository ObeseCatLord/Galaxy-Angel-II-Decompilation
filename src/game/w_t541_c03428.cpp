// orig zettai 0x1d7b78, mugen-1 0x1f01b0, mugen-2 0x1d9620, eigou-1 0x1fa340, eigou-2 0x1f0d90; cluster C03428
// Ensure the shared effect pool exists, then build its fixed-size blocks.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t frameworkSlots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t effectPools[]{0x2cda08u,0x2ea038u,0x2cf528u,0x2f8138u,0x2eb0e8u};
constexpr int32_t blockSizes[]{0x6c,0x6c,0x6c,0x74,0x6c};
}

void C03428(int32_t count)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kRa);

    // Delay slot of the cached-framework branch.
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],0xc8u);
    uint32_t framework=load<uint32_t>(frameworkSlots[GA2_DISC]);
    if (framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlots[GA2_DISC],framework);
    }
    Axl_FixedMemPoolCreate(gptr<void>(effectPools[GA2_DISC]),
                           gptr<void>(framework+0x2cu),blockSizes[GA2_DISC],count);
}
GA2_END_DISC_NS
