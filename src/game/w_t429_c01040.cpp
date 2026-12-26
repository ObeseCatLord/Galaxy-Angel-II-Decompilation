#include "ga2gen.h"
#include "ga2/data_addr_wave_t41.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t frameworkSlots01040[]{0u, 0x002f01e4u, 0u, 0x002fe2e4u, 0x002f12a4u};
constexpr uint32_t sceneSlots01040[]{0u, 0x002f01e8u, 0u, 0x002fe2e8u, 0x002f12a8u};
constexpr uint32_t sceneNameOffsets01040[]{0u, 0x9d85u, 0u, 0xae98u, 0x9d89u};

uint32_t scene01040()
{
    uint32_t scene = load<uint32_t>(sceneSlots01040[GA2_DISC]);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlots01040[GA2_DISC], scene);
    }
    return scene;
}

void invokeSecondary01040(uint32_t self)
{
    const uint32_t slot = load<uint32_t>(self + 0x18u) + 0x18u;
    const int32_t adjust = static_cast<int32_t>(load<int16_t>(slot));
    const uint32_t function = load<uint32_t>(slot + 4u);
    ::ga2::call<void(gptr<void>, int32_t)>(function,
        gptr<void>(self + static_cast<uint32_t>(adjust)), 0);
}
}

// orig mugen-1 0x13f250, eigou-1 0x13ee60, eigou-2 0x140080; cluster C01040
// Drive the scene configuration window's key handlers and update its five group references.
void C01040(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, 16u); w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u); w114::save(frame, 0x18u, 31u);
    const uint32_t s = self.addr;

    const uint32_t firstSlot = load<uint32_t>(s + 0x18u) + 0x20u;
    const int32_t firstAdjust = static_cast<int32_t>(load<int16_t>(firstSlot));
    const uint32_t firstFunction = load<uint32_t>(firstSlot + 4u);
    if (::ga2::call<uint64_t(gptr<void>)>(firstFunction,
            gptr<void>(s + static_cast<uint32_t>(firstAdjust))) == 0u)
        return;
    if (load<uint32_t>(s + 0x0cu) != 0u) return;
    if (load<uint32_t>(s + 0x08u) != 0u) return;

    uint32_t framework = load<uint32_t>(frameworkSlots01040[GA2_DISC]);
    if (framework == 0u) {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkSlots01040[GA2_DISC], framework);
    }
    const gptr<void> element = Common_ElementAddr50(gptr<void>(framework), 0);

    if (Common_DispatchKeyToObjects_C00361(element, 5) != 0) {
        invokeSecondary01040(s);
        store<uint32_t>(s + 0x0cu, 1u);
        (void)Common_C00842(1);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(element, 6) != 0) {
        const uint32_t selectedName = load<uint32_t>(s);
        if (selectedName != 0u) {
            const uint32_t scene = scene01040();
            const uint32_t name = load<uint32_t>(scene + 0x1cu) + sceneNameOffsets01040[GA2_DISC];
            if (Game_C01570(gptr<const char>(name), gptr<const char>(selectedName)) != 0u) {
                Game_BeginCgSlotChange_C01530(gptr<void>(load<uint32_t>(s + 4u)), 0x1e, 1, 1u);
                store<uint32_t>(s + 8u, 1u);
                return;
            }
        }
        invokeSecondary01040(s);
        store<uint32_t>(s + 0x0cu, 2u);
        (void)Common_C00842(5);
        return;
    }

    if (Common_AnyChildVfn20ByIndex_C00363(element, 1) != 0) {
        const int32_t current = static_cast<int32_t>(load<uint32_t>(s + 0xd4u));
        const int32_t wrapped = static_cast<int32_t>(static_cast<uint32_t>(current) + 4u);
        store<uint32_t>(s + 0xd4u, static_cast<uint32_t>(wrapped % 5));
        Game_UpdateGroupReferences5_C01042(self);
        (void)Common_C00842(0);
        Game_SwitchSceneBgm_C01090(self);
        return;
    }
    if (Common_AnyChildVfn20ByIndex_C00363(element, 2) != 0) {
        const int32_t current = static_cast<int32_t>(load<uint32_t>(s + 0xd4u));
        const int32_t wrapped = static_cast<int32_t>(static_cast<uint32_t>(current) + 1u);
        store<uint32_t>(s + 0xd4u, static_cast<uint32_t>(wrapped % 5));
        Game_UpdateGroupReferences5_C01042(self);
        (void)Common_C00842(0);
        Game_SwitchSceneBgm_C01090(self);
        return;
    }

    if (Common_AnyChildVfn20ByIndex_C00363(element, 3) != 0) {
        const uint32_t mode = load<uint32_t>(s + 0xd4u);
        const uint32_t countAddress = s + 0xd8u + mode * 4u;
        const int32_t count = static_cast<int32_t>(load<uint32_t>(countAddress));
        if (count <= 0) return;
        store<uint32_t>(countAddress, static_cast<uint32_t>(count - 1));
        C01041(self);
        Game_UpdateGroupReferences5_C01042(self);
        (void)Common_C00842(0);
        return;
    }

    if (Common_AnyChildVfn20ByIndex_C00363(element, 4) != 0) {
        const uint32_t mode = load<uint32_t>(s + 0xd4u);
        const uint32_t countAddress = s + 0xd8u + mode * 4u;
        const int32_t count = static_cast<int32_t>(load<uint32_t>(countAddress));
        const int32_t last = static_cast<int32_t>(load<uint32_t>(kData_Words_2f9fc0 + mode * 4u) - 1u);
        if (count >= last) return;
        store<uint32_t>(countAddress, static_cast<uint32_t>(count + 1));
        C01041(self);
        Game_UpdateGroupReferences5_C01042(self);
        (void)Common_C00842(0);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(element, 0x0d) != 0) {
        Game_BeginCgSlotChange_C01530(gptr<void>(load<uint32_t>(s + 4u)), 0x1f, 1, 1u);
        store<uint32_t>(s + 8u, 1u);
        return;
    }
    if (load<uint32_t>(s + 0x10u) == 0u) return;
    if (Common_DispatchKeyToObjects_C00361(element, 0x0c) == 0) return;
    store<uint32_t>(s + 0x14u, 0xffffffffu);
    (void)Common_C00842(3);
}
#endif
GA2_END_DISC_NS
