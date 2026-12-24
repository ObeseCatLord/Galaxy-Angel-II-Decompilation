// Scene initialization routines for t382.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x14dab8; cluster C01258
// Initialize the scene fields and apply the saved sound settings.
void C01258(::ga2::gptr<void> self)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    uint32_t settings;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame, 0, 16);
        w114::save(frame, 8, 17);
        w114::save(frame, 0x10, 31);
        uint32_t scene = load<uint32_t>(0x2fe2e8u);
        store<uint32_t>(self.addr + 0x18, 0);
        store<uint32_t>(self.addr + 4, 0x2ff060u);
        store<uint32_t>(self.addr + 0x14, 0);
        store<uint32_t>(self.addr + 8, 0);
        store<uint32_t>(0x2e759cu, 0);
        if (!scene) {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(0x2fe2e8u, scene);
        }
        settings = load<uint32_t>(scene + 0x1c) + 0xae98u;
    }
    Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
}
#endif
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1ef768, eigou-1 0x1f9830, eigou-2 0x1f0348; cluster C03420
// Select an effect slot and update its ordering.
void C03420(::ga2::gptr<void> self, int64_t index, uint64_t type, uint64_t key, uint64_t flags, int32_t order)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x60);
    for (unsigned i = 0; i < 8; ++i) w114::save(frame, 0x10 + 8 * i, 16 + i);
    w114::save(frame, 0x50, 30); w114::save(frame, 0x58, 31);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(frame.addr(), static_cast<uint32_t>(type));
    store<uint32_t>(frame.addr() + 4, static_cast<uint32_t>(order));
    constexpr uint32_t database = 0x2ff000u, pool = 0x2f8138u;
    constexpr int32_t lastSlot = 5;
#else
    store<uint32_t>(frame.addr(), static_cast<uint32_t>(order));
    constexpr uint32_t database = GA2_DISC_IS(MUGEN_1) ? 0x2f0e70u : 0x2f1f30u;
    constexpr uint32_t pool = GA2_DISC_IS(MUGEN_1) ? 0x2ea038u : 0x2eb0e8u;
    constexpr int32_t lastSlot = 3;
#endif
    if (Game_GetBit0OfWord48(self)) return;
    uint32_t db = load<uint32_t>(database);
    if (!db) {
        db = C00059(0x154u).addr;
        Game_InitAdvModeResourceDB_C03221(gptr<void>(db));
        store<uint32_t>(database, db);
    }
    if (!Game_FindIntMapValue3236(gptr<void>(db), static_cast<int32_t>(type))) return;
    const int32_t previous = Game_FindSlotIndexByWord8(self, static_cast<int32_t>(type));
    const uint32_t slot = self.addr + 0x50u + static_cast<uint32_t>(index) * 8u;
    const auto reorder = [&] {
#if GA2_DISC_IS(EIGOU_1)
        const int32_t currentOrder = load<int32_t>(frame.addr() + 4);
#else
        const int32_t currentOrder = load<int32_t>(frame.addr());
#endif
        if (currentOrder == 50) return;
        if (static_cast<uint32_t>(currentOrder) - 10u < 10u) {
            (void)Game_RekeyCgSlotsBySortedWord_C03426(self, static_cast<uint64_t>(index));
        } else {
            const uint32_t rank = static_cast<uint32_t>(currentOrder < 0 ? 0 : currentOrder > 29 ? 29 : currentOrder);
            const uint32_t effect = load<uint32_t>(slot);
            (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(effect + 4)),
                gptr<void>(load<uint32_t>(effect + 0x18)), 0x4b0u + rank, 0);
        }
    };
    if (previous >= 0 && static_cast<int64_t>(previous) == index) {
        const uint32_t effect = load<uint32_t>(slot);
        if (static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(effect + 0xc))) == key) return;
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(frame.addr() + 0xc, static_cast<uint32_t>(previous) * 8u);
        const uint32_t oldOrder = Cg_GetWord0C(gptr<void>(load<uint32_t>(effect + 4)),
                                                gptr<void>(load<uint32_t>(effect + 0x18)));
        store<uint32_t>(frame.addr() + 8, oldOrder);
        C03412(gptr<void>(effect), key, flags == 0 ? 1 : 0);
#else
        C07314(gptr<void>(effect), key, flags == 0 ? 1 : 0);
#endif
        reorder();
        return;
    }
#if GA2_DISC_IS(EIGOU_1)
    uint32_t oldOrder = 0;
    if (previous >= 0) {
        const uint32_t old = load<uint32_t>(self.addr + 0x50u + 8u * static_cast<uint32_t>(previous));
        store<uint32_t>(frame.addr() + 0xc, 8u * static_cast<uint32_t>(previous));
        oldOrder = Cg_GetWord0C(gptr<void>(load<uint32_t>(old + 4)), gptr<void>(load<uint32_t>(old + 0x18)));
        store<uint32_t>(frame.addr() + 8, oldOrder);
    }
#endif
    if (previous < 0) {
        Game_RetirePanelSlot_C03421(self, static_cast<uint32_t>(index), flags ? 1u : 0u);
    } else if (!flags) {
        Game_RetirePanelSlot_C03421(self, static_cast<uint32_t>(index), 0);
        Game_RetirePanelSlot_C03421(self, static_cast<uint32_t>(previous), 0);
    } else {
        Game_RetirePanelSlot_C03421(self, static_cast<uint32_t>(index), 1);
        const uint32_t oldSlot = self.addr + 0x50u + 8u * static_cast<uint32_t>(previous);
        if (flags == 2 && previous != lastSlot) {
            const uint32_t effect = load<uint32_t>(oldSlot);
#if GA2_DISC_IS(EIGOU_1)
            C03411(gptr<void>(effect), index, static_cast<int64_t>(key));
#else
            C07313(gptr<void>(effect), static_cast<uint64_t>(index), key);
#endif
            store<uint32_t>(slot, load<uint32_t>(oldSlot));
            store<uint32_t>(oldSlot, 0);
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t moved = load<uint32_t>(slot);
            (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(moved + 4)),
                gptr<void>(load<uint32_t>(moved + 0x18)), load<uint32_t>(frame.addr() + 8), 0);
#endif
            reorder();
            return;
        }
        Game_RetirePanelSlot_C03421(self, static_cast<uint32_t>(previous), 1);
    }
    const uint32_t effect = AxlFixedMemPool_Alloc(gptr<void>(pool)).addr;
#if GA2_DISC_IS(EIGOU_1)
    const uint64_t resourceType = static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(frame.addr())));
#else
    const uint64_t resourceType = type;
#endif
    C03409(gptr<void>(effect), load<uint32_t>(self.addr + 0x4c), index, resourceType, key, flags);
    store<uint32_t>(slot, effect);
    if (previous >= 0) {
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t offset = flags ? load<uint32_t>(frame.addr() + 0xc) : 8u * static_cast<uint32_t>(previous);
        store<uint32_t>(self.addr + 0x50u + offset, 0);
#else
        store<uint32_t>(self.addr + 0x50u + 8u * static_cast<uint32_t>(previous), 0);
#endif
    }
#if GA2_DISC_IS(EIGOU_1)
    if (previous >= 0 && previous != lastSlot) {
        const uint32_t current = load<uint32_t>(slot);
        (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(current + 4)),
            gptr<void>(load<uint32_t>(current + 0x18)), load<uint32_t>(frame.addr() + 8), 0);
    }
#endif
    reorder();
}
#endif
GA2_END_DISC_NS

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace {
uint32_t framework382()
{
    uint32_t framework = ::ga2::load<uint32_t>(0x2fe2e4u);
    if (!framework) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(::ga2::gptr<void>(framework));
        ::ga2::store<uint32_t>(0x2fe2e4u, framework);
    }
    return framework;
}
int32_t key382(int32_t key)
{
    return Common_DispatchKeyToObjects_C00361(
        Common_ElementAddr50(::ga2::gptr<void>(framework382()), 0), key);
}
}
// orig eigou-1 0x2113b0; cluster C03775
// Update an event selection, color its entries and process confirm or cancel.
uint32_t C03775(::ga2::gptr<void> self, uint64_t unused, uint64_t retain, int64_t count,
                ::ga2::gptr<int32_t> args, ::ga2::gptr<int32_t> result)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    (void)unused;
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i = 0; i < 8; ++i) w114::save(frame, 8 * i, 16 + i);
    w114::save(frame, 0x40, 30); w114::save(frame, 0x48, 31);
    if (count < 4) return 4;
    const int32_t last = load<int32_t>(args.addr + 8);
    const int32_t entryIndex = load<int32_t>(args.addr);
    const int32_t first = load<int32_t>(args.addr + 4);
    if (!retain) store<int32_t>(self.addr + 0x11c, first);
    if (key382(1)) {
        const int32_t selected = static_cast<int32_t>(load<uint32_t>(self.addr + 0x11c) - 1u);
        store<int32_t>(self.addr + 0x11c, selected);
        if (selected < first) store<int32_t>(self.addr + 0x11c, last);
        (void)Common_C00842(0);
    } else if (key382(2)) {
        const int32_t selected = static_cast<int32_t>(load<uint32_t>(self.addr + 0x11c) + 1u);
        store<int32_t>(self.addr + 0x11c, selected);
        if (last < selected) store<int32_t>(self.addr + 0x11c, first);
        (void)Common_C00842(0);
    }
    uint32_t handles = load<uint32_t>(0x2e0a40u);
    if (!handles) {
        handles = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(handles));
        store<uint32_t>(0x2e0a40u, handles);
    }
    uint32_t event = load<uint32_t>(0x2feff8u);
    if (!event) {
        event = C00059(0x138u).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(event));
        store<uint32_t>(0x2feff8u, event);
    }
    const uint32_t handle = Game_GetTableWord14(gptr<void>(event), 3);
    const uint32_t owner = HandleTable_GetValue(gptr<void>(handles), handle);
    const uint64_t index = static_cast<uint64_t>(static_cast<int64_t>(entryIndex));
    const uint32_t item = Game_QueryEntry_C04146(gptr<void>(owner), index);
    for (int32_t i = first; i <= last; i = static_cast<int32_t>(static_cast<uint32_t>(i) + 1u)) {
        const auto part = Cg_FindPart(gptr<void>(load<uint32_t>(self.addr + 0x34)), gptr<void>(item), i);
        (void)Cg_SetColor(gptr<void>(load<uint32_t>(self.addr + 0x34)), part, 255, 255, 255, 0);
        if (i == load<int32_t>(self.addr + 0x11c))
            (void)Cg_SetColor(gptr<void>(load<uint32_t>(self.addr + 0x34)), part, 255, 255, 255, 255);
    }
    if (key382(5)) {
        uint32_t scene = load<uint32_t>(0x2fe2e8u);
        if (!scene) {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(0x2fe2e8u, scene);
        }
        const uint32_t selected = load<uint32_t>(self.addr + 0x11c);
        const uint32_t mask = 0x400000u << ((selected - static_cast<uint32_t>(first)) & 31u);
        if (!(load<uint32_t>(load<uint32_t>(scene + 0x1c) + 0xc) & mask)) {
            (void)Common_C00842(2);
            return 1;
        }
        store<uint32_t>(result.addr, selected);
        (void)Common_C00842(1);
        return 0;
    }
    if (key382(6)) {
        store<uint32_t>(result.addr, 0xffffffffu);
        (void)Common_C00842(5);
        return 0;
    }
    return 1;
}
#endif
GA2_END_DISC_NS
