#include "ga2gen.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t232.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kSceneRoot[] = {0x2b6640u, 0x2d2b40u, 0x2b8140u, 0x2e0bc0u, 0x2d3bc0u};
constexpr uint32_t kSceneVtable[] = {0x002d47c8u, 0x002f0e18u, 0x002d62c8u, 0x002fefa8u, 0x002f1ed8u};

gptr<void> sceneHandles1234()
{
    uint32_t table = load<uint32_t>(kData_Word_C00090_HandleTable_t131);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(kData_Word_C00090_HandleTable_t131, table);
    }
    return gptr<void>(table);
}
}

// orig zettai 0x147f68, mugen-1 0x14ad58, mugen-2 0x1487d0, eigou-1 0x14c030, eigou-2 0x14b8e0; cluster C01234
// Releases the SLG scene resources in listing order, restores the base scene vtable, and optionally releases the scene itself.
uint64_t CScene_Slg_vfn_7(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);

        store<uint32_t>(self.addr + 4u, kSceneVtable[GA2_DISC]);
        Game_UpdateSceneComponents_C01643(gptr<void>(load<uint32_t>(load<uint32_t>(self.addr + 8u))));

        Common_QueueNodeListsInRangeWrapper_C00100(sceneHandles1234(), 0x80, 0x83);

        Common_QueueNodeListsInRangeWrapper_C00100(sceneHandles1234(), 0x85, 0xfe);

        Common_DrainPendingList_C00085(sceneHandles1234());

        Common_QueueAllNodeLists_C00099(sceneHandles1234());

        Common_DrainPendingList_C00085(sceneHandles1234());

        Common_DestroyOwnedObjectRing_C00423(gptr<void>(load<uint32_t>(load<uint32_t>(kSceneRoot[GA2_DISC]) + 4u)));
        Common_DropSharedTexture_C00286();
        Common_ReleaseUnflaggedCgNodes_C00550(gptr<void>(load<uint32_t>(load<uint32_t>(self.addr + 8u) + 4u)));
        AxlPlgSetPlugInID(1u);

        const uint32_t component = load<uint32_t>(self.addr + 8u);
        const uint32_t child = load<uint32_t>(component + 4u);
        if (child != 0u)
            Common_DeleteCgNodeList_C00578(gptr<void>(child), 3u);
        (void)C00060(gptr<void>(load<uint32_t>(self.addr + 8u)));

        // This store occupies the branch delay slot in every disc variant.
        store<uint32_t>(self.addr + 4u, kData_Vt_Scene_t232);
    }
    return (flags & 1u) != 0u ? C00060(self) : kData_Vt_Scene_t232;
}
GA2_END_DISC_NS
