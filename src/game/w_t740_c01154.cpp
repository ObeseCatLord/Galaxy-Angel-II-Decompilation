// C01154 / CScene_Omake::vfn_1. Values below are per-disc listing operands.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
struct C01154Layout
{
    uint32_t frameworkSlot;
    uint32_t taskVtable;
    uint32_t taskPtrA;
    uint32_t taskPtrB;
    uint32_t taskTextA;
    uint32_t taskTextB;
    uint32_t thirdTaskSize;
    uint32_t fadeSlot;
    uint32_t sceneSlot;
};
#if GA2_DISC_IS(ZETTAI)
constexpr C01154Layout kC01154{0x2d3be4u,0x2d45c0u,0x2d4600u,0x2d45e8u,0x2dd988u,0x2dd990u,0x44u,0x2b68f4u,0u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr C01154Layout kC01154{0x2f01e4u,0x2f0c10u,0x2f0c50u,0x2f0c38u,0x2fa438u,0x2fa440u,0x4cu,0x2d2df4u,0u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr C01154Layout kC01154{0x2d56e4u,0x2d60c0u,0x2d6100u,0x2d60e8u,0x2df538u,0x2df540u,0x44u,0x2b83f4u,0u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr C01154Layout kC01154{0x2fe2e4u,0x2fed10u,0x2fed50u,0x2fed38u,0x3087a0u,0x3087a8u,0x58u,0x2e0e74u,0u};
#else
constexpr C01154Layout kC01154{0x2f12a4u,0x2f1cd0u,0x2f1d10u,0x2f1cf8u,0x2fb730u,0x2fb738u,0x48u,0x2d3e74u,0x2f12a8u};
#endif
}

// orig zettai 0x1461e0, mugen-1 0x148f58, mugen-2 0x146a48,
// eigou-1 0x149ff0, eigou-2 0x149a48; CScene_Omake::vfn_1.
void CScene_Omake_vfn_1(gptr<void> self, int64_t mode)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame,0x20u,w114::kS0);
    w114::save(frame,0x28u,w114::kS1);
    w114::save(frame,0x30u,w114::kS2);
    w114::save(frame,0x38u,w114::kS3);
    w114::save(frame,0x40u,w114::kS4);
    w114::save(frame,0x48u,w114::kS5);
    w114::save(frame,0x50u,22u);
    w114::save(frame,0x58u,w114::kRa);

    const uint32_t p=self.addr;
    uint32_t framework=load<uint32_t>(kC01154.frameworkSlot);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kC01154.frameworkSlot,framework);
    }
    store<uint32_t>(p+0x14u,Common_ExchangeWord1C(gptr<void>(framework),1u));
    (void)Common_RefFontTexture_C00275();

    uint32_t task=C00059(0x54u).addr;
    store<uint64_t>(frame.addr()+0u,load<uint64_t>(kC01154.taskTextA));
    (void)Common_ConstructTaskBase_C00086(gptr<void>(task),0u,0u);
    store<uint32_t>(task+0x08u,kC01154.taskVtable);
    store<uint32_t>(task+0x24u,kC01154.taskPtrA);
    store<uint32_t>(task+0x2cu,kC01154.taskPtrB);
    store<uint32_t>(task+0x48u,p);
    store<uint64_t>(task+0x4cu,load<uint64_t>(frame.addr()+0u));
    store<uint32_t>(p+0x08u,load<uint32_t>(task+0x30u));

    task=C00059(0x54u).addr;
    store<uint64_t>(frame.addr()+0x10u,load<uint64_t>(kC01154.taskTextB));
    (void)Common_ConstructTaskBase_C00086(gptr<void>(task),0xffu,0u);
    store<uint32_t>(task+0x08u,kC01154.taskVtable);
    store<uint32_t>(task+0x24u,kC01154.taskPtrA);
    store<uint32_t>(task+0x2cu,kC01154.taskPtrB);
    store<uint32_t>(task+0x48u,p);
    store<uint64_t>(task+0x4cu,load<uint64_t>(frame.addr()+0x10u));
    store<uint32_t>(p+0x0cu,load<uint32_t>(task+0x30u));

    task=C00059(kC01154.thirdTaskSize).addr;
    (void)C01148(gptr<void>(task),mode);
    store<uint32_t>(p+0x10u,task);
    Common_InitFade(gptr<void>(load<uint32_t>(kC01154.fadeSlot)));
#if GA2_DISC_IS(EIGOU_2)
    uint32_t scene=load<uint32_t>(kC01154.sceneSlot);
    if(scene==0u) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(kC01154.sceneSlot,scene);
    }
    store<uint32_t>(load<uint32_t>(scene+0x1cu)+8u,1u);
#endif
}
GA2_END_DISC_NS
