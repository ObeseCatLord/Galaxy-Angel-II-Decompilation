// CConfigWin0 vfn_7: menu dispatch, eight/five-position mode rotation, and slot transitions.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t51.h"

#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t frameworkSlot01028[]{
    0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u
};
constexpr uint32_t sceneSlot01028[]{
    0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u
};
constexpr uint32_t sceneNameOffset01028[]{0x8b3cu, 0x9d85u, 0x8b44u, 0xae98u, 0x9d89u};

uint32_t scene01028()
{
    uint32_t scene = load<uint32_t>(sceneSlot01028[GA2_DISC]);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot01028[GA2_DISC], scene);
    }
    return scene;
}

void notifyModeChange01028(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    C06727(self);
#else
    C01029(self);
#endif
    Game_UpdateGroupReferences_C01030(self);
    (void)Common_C00842(0);
}

void advanceMode01028(gptr<void> self, int32_t direction)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t modeOffset = 0x12cu;
    constexpr uint32_t count = 8u;
#else
    constexpr uint32_t modeOffset = 0xacu;
    constexpr uint32_t count = 5u;
#endif
    const uint32_t mode = load<uint32_t>(self.addr + modeOffset);
    const uint32_t step = direction < 0 ? count - 1u : 1u;
    const int32_t wrappedMode = std::bit_cast<int32_t>(mode + step);
    store<int32_t>(self.addr + modeOffset, wrappedMode % static_cast<int32_t>(count));
    Game_UpdateGroupReferences_C01030(self);
    (void)Common_C00842(0);
#if GA2_FAMILY_IS(A)
    Game_SwitchSceneBgm_C06729(self);
#else
    ReturnImmediately_C01058();
#endif
}
}

// orig zettai 0x13ca78, mugen-1 0x13dc88, mugen-2 0x13d628, eigou-1 0x13d898, eigou-2 0x13eab8; cluster C01028
// Dispatch CConfigWin0 input and update its per-mode selection state.
void C01028(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 31u);

    const uint32_t queryVtable = load<uint32_t>(self.addr + 0x18u);
    const uint32_t querySlot = queryVtable + 0x20u;
    const int32_t queryAdjust = load<int16_t>(querySlot);
    const uint32_t queryFunction = load<uint32_t>(querySlot + 4u);
    if (::ga2::call<uint64_t(gptr<void>)>(
            queryFunction, gptr<void>(self.addr + static_cast<uint32_t>(queryAdjust))) == 0u)
        return;
    if (load<uint32_t>(self.addr + 0x0cu) != 0u) return;
    if (load<uint32_t>(self.addr + 0x08u) != 0u) return;

    uint32_t framework = load<uint32_t>(frameworkSlot01028[GA2_DISC]);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlot01028[GA2_DISC], framework);
    }
    const gptr<void> elements = Common_ElementAddr50(gptr<void>(framework), 0);

    if (Common_DispatchKeyToObjects_C00361(elements, 5) != 0) {
        const uint32_t slot = load<uint32_t>(self.addr + 0x18u) + 0x18u;
        const int32_t adjust = load<int16_t>(slot);
        ::ga2::call<void(gptr<void>, int32_t)>(
            load<uint32_t>(slot + 4u), gptr<void>(self.addr + static_cast<uint32_t>(adjust)), 0);
        store<uint32_t>(self.addr + 0x0cu, 1u);
        (void)Common_C00842(1);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(elements, 6) != 0) {
        const uint32_t name = load<uint32_t>(self.addr);
        uint8_t differs = 0;
        if (name != 0u) {
            const uint32_t scene = scene01028();
            const uint32_t sceneName = load<uint32_t>(scene + 0x1cu) + sceneNameOffset01028[GA2_DISC];
            differs = Game_C01570(gptr<const char>(sceneName), gptr<const char>(name));
        }
        if (differs == 0u) {
            const uint32_t slot = load<uint32_t>(self.addr + 0x18u) + 0x18u;
            const int32_t adjust = load<int16_t>(slot);
            ::ga2::call<void(gptr<void>, int32_t)>(
                load<uint32_t>(slot + 4u), gptr<void>(self.addr + static_cast<uint32_t>(adjust)), 0);
            store<uint32_t>(self.addr + 0x0cu, 2u);
            (void)Common_C00842(5);
        } else {
            Game_BeginCgSlotChange_C01530(
                gptr<void>(load<uint32_t>(self.addr + 4u)), 0x1e, 1, 1);
            store<uint32_t>(self.addr + 0x08u, 1u);
        }
        return;
    }

    const int32_t previous = Common_AnyChildVfn20ByIndex_C00363(elements, 1);
    const int32_t next = previous == 0
        ? Common_AnyChildVfn20ByIndex_C00363(elements, 2) : 0;
    if (previous != 0 || next != 0) {
        advanceMode01028(self, previous != 0 ? -1 : 1);
        return;
    }

#if GA2_FAMILY_IS(A)
    constexpr uint32_t modeOffset = 0x12cu;
    constexpr uint32_t valuesOffset = 0x130u;
#else
    constexpr uint32_t modeOffset = 0xacu;
    constexpr uint32_t valuesOffset = 0xb0u;
#endif
    if (Common_AnyChildVfn20ByIndex_C00363(elements, 3) != 0) {
        const uint32_t mode = load<uint32_t>(self.addr + modeOffset);
        const uint32_t valueAddress = self.addr + valuesOffset + mode * 4u;
        const int32_t value = load<int32_t>(valueAddress);
        if (value <= 0) return;
        store<int32_t>(valueAddress, value - 1);
        notifyModeChange01028(self);
        return;
    }

    if (Common_AnyChildVfn20ByIndex_C00363(elements, 4) != 0) {
        const uint32_t mode = load<uint32_t>(self.addr + modeOffset);
        const uint32_t valueAddress = self.addr + valuesOffset + mode * 4u;
        const int32_t value = load<int32_t>(valueAddress);
#if GA2_FAMILY_IS(A)
        const int32_t maximum = load<int32_t>(kData_Count8_C01030 + mode * 4u);
#else
        const int32_t maximum = load<int32_t>(kData_Count5_C01030 + mode * 4u);
#endif
        if (value >= maximum - 1) return;
        store<int32_t>(valueAddress, value + 1);
        notifyModeChange01028(self);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(elements, 0xd) != 0) {
        Game_BeginCgSlotChange_C01530(
            gptr<void>(load<uint32_t>(self.addr + 4u)), 0x1f, 1, 1);
        store<uint32_t>(self.addr + 0x08u, 1u);
        return;
    }
    if (load<uint32_t>(self.addr + 0x10u) == 0u) return;
    if (Common_DispatchKeyToObjects_C00361(elements, 0xb) == 0) return;
    store<uint32_t>(self.addr + 0x14u, 1u);
    (void)Common_C00842(3);
}

GA2_END_DISC_NS
