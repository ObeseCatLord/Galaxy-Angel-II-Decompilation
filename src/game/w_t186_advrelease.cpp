// Wave t186, game: the release of the handle table owner of an adventure scene. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // the global handle table object, created on first use
    uint32_t handleTables186()
    {
        uint32_t tables = load<uint32_t>(kData_Ptr_RaHandleTables_t186);
        if (tables == 0u)
        {
            tables = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            store<uint32_t>(kData_Ptr_RaHandleTables_t186, tables);
        }
        return tables;
    }
    // queues the object of a handle slot for release and empties the slot
    void releaseHandle186(uint32_t slot)
    {
        if (load<uint32_t>(slot) == load<uint32_t>(kData_Word_NullHandle_t186))
            return;
        const uint32_t tables = handleTables186();
        (void)Common_QueueHandleObjectNode_C00098(gptr<void>(tables), load<uint32_t>(slot));
        store<uint32_t>(slot, load<uint32_t>(kData_Word_NullHandle_t186));
    }
}

// orig zettai 0x001f53f8, mugen-1 0x0020e838, mugen-2 0x001f6eb0, eigou-1 0x0021ae60, eigou-2 0x0020f598; cluster C03928
// Releases the objects of the scene: the handles +0x24, +0x1c, +0x20 and the count +0x68 handles from +0x28 (queued and
// set to the empty handle), drains the pending list, empties slots 0 and 3 of the slot owner, deletes the objects at +0x7c
// (+0x80), +0x10, +0x14, +0x18 and the two Cg nodes +0x6c, +0x70 of the list +8, then clears +0xc and +8. Frame 0x40.
void Game_ReleaseAdvSceneObjects_C03928(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, w114::kRa);
    const uint32_t s = self.addr;
    releaseHandle186(s + 0x24u);
    releaseHandle186(s + 0x1cu);
    releaseHandle186(s + 0x20u);
    int32_t count = load<int32_t>(s + 0x68u);
    for (int32_t i = 0; i < count;)
    {
        const uint32_t slot = s + 0x28u + 4u * static_cast<uint32_t>(i);
        ++i;
        if (load<uint32_t>(slot) != load<uint32_t>(kData_Word_NullHandle_t186))
        {
            releaseHandle186(slot);
            count = load<int32_t>(s + 0x68u);
        }
    }
    Common_DrainPendingList_C00085(gptr<void>(handleTables186()));
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_AdvSlotOwner_t186) + 0xcu)), 0,
                                    gptr<void>(0u));
    Common_ReplaceSlotObject_C00464(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_AdvSlotOwner_t186) + 0xcu)), 3,
                                    gptr<void>(0u));
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kRecords = 0x7cu;
#else
    constexpr uint32_t kRecords = 0x80u;
#endif
    const auto drop = [](uint32_t slot, auto destroy) {
        const uint32_t object = load<uint32_t>(slot);
        if (object != 0u)
        {
            destroy(gptr<void>(object));
            store<uint32_t>(slot, 0u);
        }
    };
    drop(s + kRecords, [](gptr<void> p) { (void)Game_DestroyRecordVectorObject_C04104(p, 3u); });
    drop(s + 0x10u, [](gptr<void> p) { (void)Game_ReleaseRenderRecords_C03916(p, 3u); });
    drop(s + 0x14u, [](gptr<void> p) { Game_DestroyRecordVector_C03887(p, 3u); });
    drop(s + 0x18u, [](gptr<void> p) { C04178(p, 3u); });
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = s + 0x6cu + 4u * i;
        const uint32_t node = load<uint32_t>(slot);
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(s + 8u)), gptr<void>(node));
        store<uint32_t>(slot, 0u);
    }
    store<uint32_t>(s + 0xcu, 0u);
    store<uint32_t>(s + 8u, 0u);
}
GA2_END_DISC_NS
