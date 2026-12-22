// Wave t191, adventure mode: the thumbnail maker and two releases.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // the handle table of the program, built on first use
    uint32_t handleTable191()
    {
        uint32_t table = load<uint32_t>(kData_Word_HandleTable_t191);
        if (table == 0u)
        {
            table = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(kData_Word_HandleTable_t191, table);
        }
        return table;
    }
}

// orig zettai 0x00204040, mugen-1 0x0021d770, mugen-2 0x00205ae8, eigou-1 0x0022a428, eigou-2 0x0021e7e0; cluster C04170
// AdvMode::CThumbnailMaker constructor (vtable symbol): task base, the three vtables, +0x4c = `source`, +0x48 = 0,
// a 0xe100-byte buffer at +0x54 and a sorted node on the list of `source` at +0x50. v0 is that node.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint32_t AdvMode_CThumbnailMaker_Construct_C04170(gptr<void> self, uint32_t group, uint32_t source)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t object = self.addr;
    (void)Common_ConstructTaskBase_C00086(self, group, 0u);
    store<uint32_t>(object + 0x8u, kData_Vtbl_ThumbA_t191);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_ThumbC_t191);
    store<uint32_t>(object + 0x4cu, source);
    store<uint32_t>(object + 0x24u, kData_Vtbl_ThumbB_t191);
    store<uint32_t>(object + 0x48u, 0u);
    const uint32_t buffer = C00022(gptr<void>(kData_Heap_Default_t191), 0xe100u, 0x40u,
                                   gptr<const char>(kData_Str_ThumbName_t191),
                                   gptr<const char>(kData_Str_ThumbFile_t191), 0xabu).addr;
    const uint32_t list = load<uint32_t>(object + 0x4cu);
    store<uint32_t>(object + 0x54u, buffer);
    const uint32_t node = Common_AllocSortedNode(gptr<void>(list), kAddr_Game_CallStaticDelegate_C06639, object, 0u, 0u).addr;
    store<uint32_t>(object + 0x50u, node);
    return node;
}

// orig zettai 0x001e6c00, mugen-1 0x001ff2e0, mugen-2 0x001e86a8, eigou-1 0x00209bf8, eigou-2 0x001ffee0; cluster C03707
// Releases the event-mode scene: queues the handle at +0xc and the seven at +0x14 (those that are not "none"), releases
// the nodes +0x38 and +0x3c from the list +0x34, the two owned sub-objects, the script VM at +8 and the block at +0x10.
// v0 is the last heap release's. Frame 0x40: s0 +0, s1 +8 ... s6 +0x30, ra +0x38.
uint64_t Game_ReleaseEventModeScene_C03707(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, w114::kRa);
    const uint32_t object = self.addr;
    const auto release = [](uint32_t field) {
        const uint32_t handle = load<uint32_t>(field);
        if (handle == load<uint32_t>(kData_Word_HandleNone_C03707_t191))
            return;
        const uint32_t table = handleTable191();
        (void)Common_QueueHandleObjectNode_C00098(gptr<void>(table), load<uint32_t>(field)); // reread after a build
        store<uint32_t>(field, load<uint32_t>(kData_Word_HandleNone_C03707_t191));
    };
    release(object + 0xcu);
    for (uint32_t i = 0; i < 7u; ++i)
        release(object + 0x14u + 4u * i);
    {
        const uint32_t list = load<uint32_t>(object + 0x34u);
        Common_ReleaseCgNode_C00549(gptr<void>(list), gptr<void>(load<uint32_t>(object + 0x38u)));
    }
    {
        const uint32_t list = load<uint32_t>(object + 0x34u);
        Common_ReleaseCgNode_C00549(gptr<void>(list), gptr<void>(load<uint32_t>(object + 0x3cu)));
    }
    store<uint32_t>(object + 0x34u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t owned = 0x7cu, ownedIf = 0x8cu, firstLine = 0xe8u, secondLine = 0xebu;
#else
    constexpr uint32_t owned = 0x78u, ownedIf = 0x88u, firstLine = 0xd2u, secondLine = 0xd5u;
#endif
    Game_ReleaseOwnedCgNode_C03735(gptr<void>(object + owned));
    Game_ReleaseOwnedCgNodeIfOwned_C03742(gptr<void>(object + ownedIf));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)Asn_DestroyObject_C07246(gptr<void>(load<uint32_t>(object + 0x8u)));
#else
    Asn_TeardownVm_C04501(gptr<void>(load<uint32_t>(object + 0x8u)));
#endif
    (void)C00024(gptr<void>(kData_Heap_Default_t191), gptr<void>(load<uint32_t>(object + 0x8u)),
                 kData_Str_EventModeFile_t191, firstLine);
    store<uint32_t>(object + 0x8u, 0u);
    return C00024(gptr<void>(kData_Heap_Default_t191), gptr<void>(load<uint32_t>(object + 0x10u)),
                  kData_Str_EventModeFile_t191, secondLine);
}

// orig zettai 0x001f5f48, mugen-1 0x0020f428, mugen-2 0x001f7a00, eigou-1 0x0021ba50, eigou-2 0x00210188; cluster C03931
// When +0x74 is not negative: releases the textures of the scene entry 6 names, resets +0x74 and flag bits 0x1a5 of +4,
// refreshes the display, passes the handle value on, queues the +0x68 handles at +0x28 and deletes the sub-object at
// +0x7c (+0x80 on mugen-1 and eigou). The interface manager is built on first use. Frame 0x40.
void Game_ReleaseSceneInterfaceHandles_C03931(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, w114::kRa);
    const uint32_t object = self.addr;
    if (load<int32_t>(object + 0x74u) < 0)
        return;
    const uint32_t first = handleTable191();
    uint32_t manager = load<uint32_t>(kData_Word_InterfaceMgr_t191);
    if (manager == 0u)
    {
#if GA2_DISC_IS(EIGOU_1)
        manager = C00059(0x4cu).addr;
#else
        manager = C00059(0x48u).addr;
#endif
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(kData_Word_InterfaceMgr_t191, manager);
    }
    const uint32_t handle = Game_GetTableWord4OrDefault(gptr<void>(manager), 6u);
    const uint32_t scene = HandleTable_GetValue(gptr<void>(first), handle);
    Game_ReleaseSceneTextures_C01473(gptr<void>(scene));
    const uint32_t flags = load<uint32_t>(object + 4u);
    store<uint32_t>(object + 0x74u, 0xffffffffu);
    store<uint32_t>(object + 4u, flags & 0xfffffe5au);
    Game_SetRaHandleIndexedBitsAndVisible_C03959(self, 1u);
    Game_UpdateCgDisplayFromFlags_C03936(self);
    (void)Game_StoreReturnValue_C04183(gptr<void>(load<uint32_t>(object + 0x18u)));
    const uint32_t value = Game_GetRaHandleValue_C03966(self);
    Game_StoreWord88_C03862(gptr<void>(value), load<uint32_t>(kData_Word_HandleNone_C03931_t191));
    Game_ReleaseAnimRecords_C03918(gptr<void>(load<uint32_t>(object + 0x10u)));
    int32_t count = load<int32_t>(object + 0x68u);
    for (int32_t i = 0; count > 0;)
    {
        const uint32_t field = object + 0x28u + 4u * static_cast<uint32_t>(i);
        const uint32_t queued = load<uint32_t>(field);
        ++i;
        if (queued != load<uint32_t>(kData_Word_HandleNone_C03931_t191))
        {
            const uint32_t table = handleTable191();
            (void)Common_QueueHandleObjectNode_C00098(gptr<void>(table), load<uint32_t>(field));
            store<uint32_t>(field, load<uint32_t>(kData_Word_HandleNone_C03931_t191));
            count = load<int32_t>(object + 0x68u);
        }
        if (!(i < count))
            break;
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t owned = object + 0x7cu;
#else
    const uint32_t owned = object + 0x80u;
#endif
    const uint32_t child = load<uint32_t>(owned);
    if (child != 0u)
    {
        (void)Game_DestroyRecordVectorObject_C04104(gptr<void>(child), 3u);
        store<uint32_t>(owned, 0u);
    }
}
GA2_END_DISC_NS
