// Native translation of the CConfigWin2 update entry and its per-disc selector state machines.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t41.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t frameworkSlot01035[]{
    0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u
};
constexpr uint32_t sceneSlot01035[]{
    0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u
};
constexpr uint32_t selectionOffset01035[]{0x8b3cu, 0x9d85u, 0x8b44u, 0xae98u, 0x9d89u};
constexpr uint32_t selectionStoreOffset01035[]{0x8b44u, 0x9d8du, 0x8b4cu, 0xaea0u, 0x9d91u};

uint32_t scene01035()
{
    uint32_t scene = load<uint32_t>(sceneSlot01035[GA2_DISC]);
    if (scene == 0) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot01035[GA2_DISC], scene);
    }
    return scene;
}
}

// orig zettai 0x13d5e8, mugen-1 0x13e9b0, mugen-2 0x13e198, eigou-1 0x13e5c0, eigou-2 0x13f7e0; cluster C01035
// Run the update callback and stop when the callback or the two entry guards reject work.
void C01035(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame, 0x00, 16);
    w114::save(frame, 0x08, 17);
    w114::save(frame, 0x10, 18);
    w114::save(frame, 0x18, 31);

    const uint32_t vtable = load<uint32_t>(self.addr + 0x18u);
    const uint32_t firstSlot = vtable + 0x20u;
    const int32_t firstAdjust = load<int16_t>(firstSlot);
    const uint32_t firstFunction = load<uint32_t>(firstSlot + 4u);
    const gptr<void> firstThis(self.addr + static_cast<uint32_t>(firstAdjust));
    if (::ga2::call<uint64_t(gptr<void>)>(firstFunction, firstThis) == 0) return;

    if (load<uint32_t>(self.addr + 0x0cu) != 0) return;
    if (load<uint32_t>(self.addr + 0x08u) != 0) return;

    uint32_t framework = load<uint32_t>(frameworkSlot01035[GA2_DISC]);
    if (framework == 0) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot01035[GA2_DISC], framework);
    }
    const gptr<void> firstElement = Common_ElementAddr50(gptr<void>(framework), 0);
    const int32_t firstDispatch = Common_DispatchKeyToObjects_C00361(firstElement, 5);

    const auto closeWindow = [&](uint32_t result, int64_t clip) {
        // The input handler can replace the window's callback table.
        const uint32_t slot = load<uint32_t>(self.addr + 0x18u) + 0x18u;
        const int32_t adjust = load<int16_t>(slot);
        ::ga2::call<void(gptr<void>, int32_t)>(load<uint32_t>(slot + 4u),
            gptr<void>(self.addr + static_cast<uint32_t>(adjust)), 0);
        store<uint32_t>(self.addr + 0x0cu, result);
        (void)Common_C00842(clip);
    };
    if (firstDispatch != 0) {
        closeWindow(1, 1);
        return;
    }
    if (Common_DispatchKeyToObjects_C00361(firstElement, 6) != 0) {
        if (load<uint32_t>(self.addr) != 0) {
            const uint32_t scene = scene01035();
            const uint32_t sceneName = load<uint32_t>(scene + 0x1cu) + selectionOffset01035[GA2_DISC];
            if (Game_C01570(gptr<const char>(sceneName), gptr<const char>(load<uint32_t>(self.addr))) != 0) {
                Game_BeginCgSlotChange_C01530(gptr<void>(load<uint32_t>(self.addr + 4u)), 0x1e, 1, 1);
                store<uint32_t>(self.addr + 8u, 1);
                return;
            }
        }
        closeWindow(2, 5);
        return;
    }

#if GA2_FAMILY_IS(A)
    const int32_t firstChild = Common_AnyChildVfn20ByIndex_C00363(firstElement, 1);
    const int32_t secondChild = firstChild == 0
        ? Common_AnyChildVfn20ByIndex_C00363(firstElement, 2) : 0;
    if (firstChild != 0 || secondChild != 0) {
        const int32_t selection = static_cast<int32_t>(load<uint32_t>(self.addr + 0x3cu) + 1u);
        store<uint32_t>(self.addr + 0x3cu, static_cast<uint32_t>(selection % 2));
        const uint32_t scene = scene01035();
        store<uint8_t>(load<uint32_t>(scene + 0x1cu) + selectionStoreOffset01035[GA2_DISC],
                       load<uint8_t>(self.addr + 0x3cu));
        Game_SetPairBits_C06728(self);
        (void)Common_C00842(0);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(firstElement, 0xd) != 0) {
        store<uint32_t>(self.addr + 0x3cu, 0);
        const uint32_t scene = scene01035();
        store<uint8_t>(load<uint32_t>(scene + 0x1cu) + selectionStoreOffset01035[GA2_DISC],
                       load<uint8_t>(self.addr + 0x3cu));
        Game_SetPairBits_C06728(self);
        (void)Common_C00842(4);
        return;
    }

    if (load<uint32_t>(self.addr + 0x10u) == 0) return;
    if (Common_DispatchKeyToObjects_C00361(firstElement, 0xc) == 0) return;
    store<uint32_t>(self.addr + 0x14u, 0xffffffffu);
    (void)Common_C00842(3);
#else
    const int32_t previous = Common_AnyChildVfn20ByIndex_C00363(firstElement, 1);
    const int32_t next = previous == 0
        ? Common_AnyChildVfn20ByIndex_C00363(firstElement, 2) : 0;
    if (previous != 0 || next != 0) {
        const uint32_t adjustment = previous != 0 ? 5u : 1u;
        const int32_t mode = static_cast<int32_t>(load<uint32_t>(self.addr + 0xf8u) + adjustment);
        store<uint32_t>(self.addr + 0xf8u, static_cast<uint32_t>(mode % 6));
        Game_UpdateGroupReferences6_C01037(self);
        (void)Common_C00842(0);
        Game_SwitchSceneBgm_C01080(self);
        return;
    }

    const int32_t decrease = Common_AnyChildVfn20ByIndex_C00363(firstElement, 3);
    if (decrease != 0) {
        const int32_t mode = static_cast<int32_t>(load<uint32_t>(self.addr + 0xf8u));
        const uint32_t countOffset = 0xfcu + static_cast<uint32_t>(mode) * 4u;
        const int32_t count = static_cast<int32_t>(load<uint32_t>(self.addr + countOffset));
        if (count <= 0) return;
        store<uint32_t>(self.addr + countOffset, static_cast<uint32_t>(count - 1));
        C01036(self);
        Game_UpdateGroupReferences6_C01037(self);
        (void)Common_C00842(0);
        return;
    }

    if (Common_AnyChildVfn20ByIndex_C00363(firstElement, 4) != 0) {
        const int32_t mode = static_cast<int32_t>(load<uint32_t>(self.addr + 0xf8u));
        const uint32_t countOffset = 0xfcu + static_cast<uint32_t>(mode) * 4u;
        const int32_t count = static_cast<int32_t>(load<uint32_t>(self.addr + countOffset));
        const int32_t last = static_cast<int32_t>(
            load<uint32_t>(kData_Words_2f9e80 + static_cast<uint32_t>(mode) * 4u) - 1u);
        if (count >= last) return;
        store<uint32_t>(self.addr + countOffset, static_cast<uint32_t>(count + 1));
        C01036(self);
        Game_UpdateGroupReferences6_C01037(self);
        (void)Common_C00842(0);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(firstElement, 0xd) != 0) {
        Game_BeginCgSlotChange_C01530(
            gptr<void>(load<uint32_t>(self.addr + 4u)), 0x1f, 1, 1);
        store<uint32_t>(self.addr + 8u, 1);
        return;
    }
    if (load<uint32_t>(self.addr + 0x10u) == 0) return;
    if (Common_DispatchKeyToObjects_C00361(firstElement, 0xc) == 0) return;
    store<uint32_t>(self.addr + 0x14u, 0xffffffffu);
    (void)Common_C00842(3);
#endif
}

GA2_END_DISC_NS
