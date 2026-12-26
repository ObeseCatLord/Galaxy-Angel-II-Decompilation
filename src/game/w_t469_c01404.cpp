#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t kTempVtable469[]{0x2d4b28u,0x2f1178u,0x2d6628u,0x2ff308u,0x2f2238u};
constexpr uint32_t kSceneVtable469[]{0x2d3c68u,0x2f0268u,0x2d5768u,0x2fe368u,0x2f1328u};
constexpr uint32_t kFrameworkSlot469[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
}

// orig zettai 0x154e48, mugen-1 0x158d60, mugen-2 0x155740, eigou-1 0x15ad28, eigou-2 0x159bd0; cluster C01404
// Release the scene's owned Cg and string resources, restore the base scene vtable, and optionally delete the scene.
void CScene_MatTest_vfn_7(gptr<void> self,uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame,0x00u,16u); w114::save(frame,0x08u,17u);
        w114::save(frame,0x10u,18u); w114::save(frame,0x18u,19u);
        w114::save(frame,0x20u,20u); w114::save(frame,0x28u,31u);
        const uint32_t object=self.addr;
        store<uint32_t>(object+4u,kTempVtable469[GA2_DISC]);
        const uint32_t owned=load<uint32_t>(object+8u);
        if (owned!=0u)
        {
            if (load<uint32_t>(owned+4u)!=0u)
            {
                Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(owned)),gptr<void>(load<uint32_t>(owned+4u)));
                store<uint32_t>(owned+4u,0u);
            }
            store<uint32_t>(owned+0x18u,0u);
            store<uint32_t>(owned+0x14u,0xffffffffu);
            store<uint32_t>(owned+0x1cu,0u);
            const gptr<void> reader(owned+8u);
            Common_StrReadRelease_C00273(reader);
            if (load<uint32_t>(owned)!=0u)
            {
                Common_DeleteCgNodeList_C00578(gptr<void>(load<uint32_t>(owned)),3u);
                store<uint32_t>(owned,0u);
            }
            Common_StrReadDelete_C00272(reader,2u);
            (void)C00060(gptr<void>(owned));
            store<uint32_t>(object+8u,0u);
        }
        (void)Common_ReleaseFontTexture_C00287();
        // UNVERIFIED: cold framework initialization and last-font-reference cleanup need external subsystem fixtures.
        uint32_t framework=load<uint32_t>(kFrameworkSlot469[GA2_DISC]);
        if (framework==0u)
        {
            framework=C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(kFrameworkSlot469[GA2_DISC],framework);
        }
        (void)Common_ExchangeWord1C(gptr<void>(framework),load<uint32_t>(object+0xcu));
        store<uint32_t>(object+4u,kSceneVtable469[GA2_DISC]);
    }
    if ((flags&1u)!=0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
