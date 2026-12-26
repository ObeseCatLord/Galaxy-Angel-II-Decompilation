#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
struct SaveLoadLayout449
{
    uint32_t stateGlobal, frameworkGlobal, firstVtable, finalVtable;
    uint32_t texture, firstFlag, secondFlag, clearA, clearB, clearC, clearByteA, clearByteB, child, nodes;
};
#if GA2_DISC_IS(ZETTAI)
constexpr SaveLoadLayout449 kSaveLoad449{0x2bcf40u,0x2d3be4u,0x2d4a50u,0x2d3c68u,0xcecu,0xd14u,0xd10u,0xd2cu,0xd18u,0xd1cu,0xe34u,0xd34u,0x148u,0x130u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr SaveLoadLayout449 kSaveLoad449{0x2d9444u,0x2f01e4u,0x2f10a0u,0x2f0268u,0xe28u,0xe50u,0xe4cu,0xe68u,0xe54u,0xe58u,0xf70u,0xe70u,0x1e4u,0x1b8u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr SaveLoadLayout449 kSaveLoad449{0x2bea40u,0x2d56e4u,0x2d6550u,0x2d5768u,0xcecu,0xd14u,0xd10u,0xd2cu,0xd18u,0xd1cu,0xe34u,0xd34u,0x148u,0x130u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr SaveLoadLayout449 kSaveLoad449{0x2e74e0u,0x2fe2e4u,0x2ff230u,0x2fe368u,0x1094u,0x10c0u,0x10bcu,0x10d8u,0x10c4u,0x10c8u,0x11e0u,0x10e0u,0x1b0u,0x180u};
#else
constexpr SaveLoadLayout449 kSaveLoad449{0x2da4ecu,0x2f12a4u,0x2f2160u,0x2f1328u,0xe2cu,0xe54u,0xe50u,0xe6cu,0xe58u,0xe5cu,0xf74u,0xe74u,0x1e8u,0x1b8u};
#endif
}

// orig zettai 0x001530b0, mugen-1 0x00156f18, mugen-2 0x001539a0, eigou-1 0x00158f08, eigou-2 0x00157db0; cluster C01353
// Tear down SaveLoad's transient CG slots and six pool nodes, connect the framework, then optionally release the scene.
void CScene_SaveLoad_vfn_7_C01353(::ga2::gptr<void> self, uint64_t flags)
{
  {
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u); w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u); w114::save(frame,0x20u,20u); w114::save(frame,0x28u,31u);
    const uint32_t s = self.addr;
    store<uint32_t>(s+4u,kSaveLoad449.firstVtable);
    const uint32_t owner = load<uint32_t>(kSaveLoad449.stateGlobal);
    if (load<uint32_t>(owner+kSaveLoad449.texture) != 0u)
        (void)Common_ReleaseFontTexture_C00287();
    Game_EndCgSlotChange_C01531(gptr<void>(load<uint32_t>(owner+kSaveLoad449.child)));
    store<uint32_t>(owner+kSaveLoad449.firstFlag,4u);
    store<uint32_t>(owner+kSaveLoad449.clearA,0xffffffffu);
    store<uint32_t>(owner+kSaveLoad449.secondFlag,4u);
    store<uint32_t>(owner+kSaveLoad449.clearB,0xffffffffu);
    store<uint32_t>(owner+kSaveLoad449.clearC,0xffffffffu);
    store<uint8_t>(owner+kSaveLoad449.clearByteA,0u);
    store<uint8_t>(owner+kSaveLoad449.clearByteB,0u);
    (void)Common_ClearTwoWords();
    const uint32_t cg = load<uint32_t>(owner+4u);
    if (cg != 0u)
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(owner)),gptr<void>(cg),0);
    for (uint32_t i=0;i<6u;++i)
    {
        const uint32_t slot=owner+kSaveLoad449.nodes+4u*i;
        const uint32_t node=load<uint32_t>(slot);
        if (node!=0u)
        {
            Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node))));
            store<uint32_t>(slot,0u);
        }
    }
    store<uint32_t>(owner+kSaveLoad449.texture,0u);
    if (load<uint32_t>(s+8u)!=0u)
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_ReleaseSaveLoadGlobals_C06773();
#else
        Game_ReleaseSaveLoadToScene_C01356();
#endif
    uint32_t framework=load<uint32_t>(kSaveLoad449.frameworkGlobal);
    if (framework==0u)
    {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kSaveLoad449.frameworkGlobal,framework);
    }
    (void)Common_ExchangeWord1C(gptr<void>(framework),load<uint32_t>(s+0xcu));
    store<uint32_t>(s+4u,kSaveLoad449.finalVtable);
    if ((flags&1u)==0u)
        return;
  }
    (void)C00060(self);
}
#endif
GA2_END_DISC_NS
