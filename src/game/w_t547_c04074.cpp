#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kFrameworkSlot[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
}

// orig zettai 0x1ff180, mugen-1 0x218820, mugen-2 0x200c28, eigou-1 0x225420, eigou-2 0x219890; cluster C04074
// Initialize the simulation framework when requested, dispatch key six, start the selected object if handled, then clear the request.
void AdvMode_CSimViewer_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kRa);

    if(load<uint32_t>(self.addr+0x50u)==0u) return;
    uint32_t framework=load<uint32_t>(kFrameworkSlot[GA2_DISC]);
    if(framework==0u) {
        // UNVERIFIED: framework construction runs the full display, audio, controller and clock initialization graph.
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot[GA2_DISC],framework);
    }
    const gptr<void> element=Common_ElementAddr50(gptr<void>(framework),0);
    if(Common_DispatchKeyToObjects_C00361(element,6)!=0) {
        (void)Cg_Start(0.0f,gptr<void>(load<uint32_t>(self.addr+0x48u)),
                       gptr<void>(load<uint32_t>(self.addr+0x4cu)),2);
        store<uint32_t>(self.addr+0x50u,0u);
    }
}
#endif
GA2_END_DISC_NS
