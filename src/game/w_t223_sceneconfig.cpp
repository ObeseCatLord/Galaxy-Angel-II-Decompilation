// t223: the destructor of the configuration scene (CScene_Config, vtable slot 7).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t223.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The resource handle tables, made on the first use.
    uint32_t handleTables223()
    {
        uint32_t tables = load<uint32_t>(kData_Ptr_RaHandleTables_t223);
        if (tables == 0u)
        {
            tables = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            store<uint32_t>(kData_Ptr_RaHandleTables_t223, tables);
        }
        return tables;
    }
}

// orig zettai 0x0013dd70, mugen-1 0x0013fd18, mugen-2 0x0013e920, eigou-1 0x0013f928, eigou-2 0x00140b48; cluster C01045
// Hides the scene's Cg object; releases the omake record (flag 2 of +8) or clears the two words the shared object points
// at; queues the two resource handles at +0xc for release and drains the queue; clears the pool (flag 1); and deletes
// the object when bit 0 of `flags` is set (tail call). Returns the base vtable otherwise, as v0 is left. Frame 0x50.
uint64_t Game_DestroySceneConfig_C01045(gptr<void> self, uint32_t flags)
{
    const uint32_t scene = self.addr;
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x28u, w114::kS5);
        w114::save(frame, 0x38u, 23u);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x30u, 22u);
        w114::save(frame, 0x40u, w114::kRa);
        const uint32_t owner = load<uint32_t>(kData_Ptr_CgOwner_t223);
        store<uint32_t>(scene + 4u, kData_Vtbl_SceneConfig_t223);
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(owner)), gptr<void>(load<uint32_t>(owner + 4u)), 0);
        if ((load<uint32_t>(scene + 8u) & 2u) != 0u)
        {
            Game_ReleaseOmakeRecord_C01044();
        }
        else
        {
            uint32_t slot = load<uint32_t>(kData_Ptr_CgOwner_t223) + 8u;
            for (int32_t i = 1; i >= 0; --i, slot += 4u)
            {
                const uint32_t target = load<uint32_t>(slot);
                if (target != 0u)
                    store<uint32_t>(target, 0u);
            }
        }
        uint32_t handle = scene + 0xcu;
        for (int32_t i = 1; i >= 0; --i, handle += 4u)
        {
            if (load<uint32_t>(handle) == load<uint32_t>(kData_Word_NoHandle_t223))
                continue;
            const uint32_t tables = handleTables223();
            (void)Common_QueueHandleObjectNode_C00098(gptr<void>(tables), load<uint32_t>(handle));
            store<uint32_t>(handle, load<uint32_t>(kData_Word_NoHandle_t223));
        }
        Common_DrainPendingList_C00085(gptr<void>(handleTables223()));
        if ((load<uint32_t>(scene + 8u) & 1u) != 0u)
            (void)C00662(gptr<void>(load<uint32_t>(kData_Ptr_ConfigPool_t223)));
        store<uint32_t>(scene + 4u, kData_Vtbl_SceneConfigBase_t223);
        if ((flags & 1u) == 0u)
            return kData_Vtbl_SceneConfigBase_t223;
    }
    return C00060(self);
}
GA2_END_DISC_NS
