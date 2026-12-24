// Scene record claims and event resource dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x17c0b8, eigou-1 0x17ff18, eigou-2 0x17cbd8; cluster C01941
// Claim the selected post effect scene record when the index is nonnegative.
void C01941(gptr<void> self, uint64_t value)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame, 0, 31);
    constexpr uint32_t offset = GA2_DISC_IS(EIGOU_1) ? 0x760u : 0x680u;
    constexpr uint32_t owners[]{0, 0x2e8fbc, 0, 0x2f7070, 0x2ea06c};
    const int32_t index = load<int32_t>(self.addr + offset);
    if (index >= 0)
        Game_ClaimPostEffectSceneRecord_C01722(gptr<void>(load<uint32_t>(owners[GA2_DISC])), index, value);
}
#endif

// orig zettai 0x1e10f8, mugen-1 0x1f9760, mugen-2 0x1e2ba0, eigou-1 0x203ee8, eigou-2 0x1fa340; cluster C03614
// Resolve the event resource through the event and interface handle tables.
void C03614(uint64_t unused, uint64_t key, uint64_t unused2, uint64_t category, uint64_t user)
{
    (void)unused; (void)unused2;
    ::ga2::GuestFrame frame(0x40);
#if GA2_FAMILY_IS(A)
    for (unsigned i = 0; i < 7; ++i) w114::save(frame, 8 * i, 16 + i);
    w114::save(frame, 0x38, 31);
    constexpr uint32_t handles = GA2_DISC_IS(ZETTAI) ? 0x2b64c0u : 0x2b7fc0u;
    constexpr uint32_t event = GA2_DISC_IS(ZETTAI) ? 0x2d4814u : 0x2d6314u;
    constexpr uint32_t iface = GA2_DISC_IS(ZETTAI) ? 0x2d481cu : 0x2d631cu;
#else
    for (unsigned i = 0; i < 6; ++i) w114::save(frame, 8 * i, 16 + i);
    w114::save(frame, 0x30, 31);
    constexpr uint32_t handles = GA2_DISC_IS(MUGEN_1) ? 0x2d29c0u :
                                 GA2_DISC_IS(EIGOU_1) ? 0x2e0a40u : 0x2d3a40u;
    constexpr uint32_t iface = GA2_DISC_IS(MUGEN_1) ? 0x2f0e60u :
                               GA2_DISC_IS(EIGOU_1) ? 0x2feff0u : 0x2f1f20u;
#endif
    uint32_t table = load<uint32_t>(handles);
    if (!table) {
        table = C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(handles, table);
    }
#if GA2_FAMILY_IS(A)
    uint32_t mode = load<uint32_t>(event);
    if (!mode) {
        mode = C00059(0xf8).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(mode));
        store<uint32_t>(event, mode);
    }
    const uint32_t handle = Game_GetTableWord14(gptr<void>(mode), 1);
    const uint32_t object = HandleTable_GetValue(gptr<void>(table), handle);
    if (Game_FindWordInStride8Table(gptr<void>(object), static_cast<int32_t>(key)) >= 0) return;
    table = load<uint32_t>(handles);
    if (!table) {
        table = C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(handles, table);
    }
#endif
    uint32_t manager = load<uint32_t>(iface);
    if (!manager) {
        manager = C00059(GA2_DISC_IS(EIGOU_1) ? 0x4cu : 0x48u).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
        store<uint32_t>(iface, manager);
    }
    const uint32_t selected = Game_GetTableWord4OrDefault(gptr<void>(manager), 2);
    const uint32_t target = HandleTable_GetValue(gptr<void>(table), selected);
#if GA2_FAMILY_IS(A)
    C07209(gptr<void>(target), key, static_cast<int32_t>(category), user);
#else
    Game_SetEventResource_C03578(gptr<void>(target), static_cast<uint32_t>(key),
                                 static_cast<uint32_t>(category), user);
#endif
}
GA2_END_DISC_NS
