#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;



namespace {
struct C01354Layout {
    uint32_t frameworkSlot;
    uint32_t managerSlot;
    uint32_t clearSlot;
    uint32_t blendSlot;
};
constexpr C01354Layout kC01354Layout[5] = {
    {0x2d3be4u,0x2bcf40u,0x2bcf30u,0x2b68f4u},
    {0x2f01e4u,0x2d9444u,0x2d9434u,0x2d2df4u},
    {0x2d56e4u,0x2bea40u,0x2bea30u,0x2b83f4u},
    {0x2fe2e4u,0x2e74e0u,0x2e74d0u,0x2e0e74u},
    {0x2f12a4u,0x2da4ecu,0x2da4dcu,0x2d3e74u},
};
}

// orig zettai 0x153218, mugen-1 0x157080, mugen-2 0x153b08,
// eigou-1 0x159070, eigou-2 0x157f18; cluster C01354
// Acquire the shared framework, initialize the save/load manager when absent,
// then initialize its scene state and default blend.
void CScene_SaveLoad_vfn_1(gptr<void> self,uint32_t mode)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u);
    w114::save(frame,0x08u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,31u);

    const auto &d=kC01354Layout[GA2_DISC];
    const uint32_t p=self.addr;
    uint32_t framework=load<uint32_t>(d.frameworkSlot);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(d.frameworkSlot,framework);
    }
    store<uint32_t>(p+0x0cu,Common_ExchangeWord1C(gptr<void>(framework),1u));

    if(load<uint32_t>(d.managerSlot)==0u) {
        C01386(mode);
        store<uint32_t>(p+0x08u,1u);
    } else {
        store<uint32_t>(p+0x08u,0u);
    }

    // The clear is the jal delay-slot store and therefore occurs on both paths.
    const uint32_t manager=load<uint32_t>(d.managerSlot);
    store<uint32_t>(d.clearSlot,0u);
    C01341(gptr<void>(manager),static_cast<uint64_t>(mode));
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(d.blendSlot)),1,0u);
}

GA2_END_DISC_NS
