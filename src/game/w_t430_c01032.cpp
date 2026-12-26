#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t frameworkGlobal[]{0x2D3BE4u, 0x2F01E4u, 0x2D56E4u, 0x2FE2E4u, 0x2F12A4u};
constexpr uint32_t sceneGlobal[]{0x2D3BE8u, 0x2F01E8u, 0x2D56E8u, 0x2FE2E8u, 0x2F12A8u};

uint32_t ensureFramework()
{
    uint32_t framework = load<uint32_t>(frameworkGlobal[GA2_DISC]);
    if (framework == 0u) {
        framework = C00059(0xC8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(frameworkGlobal[GA2_DISC], framework);
    }
    return framework;
}
uint32_t ensureScene()
{
    uint32_t scene = load<uint32_t>(sceneGlobal[GA2_DISC]);
    if (scene == 0u) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneGlobal[GA2_DISC], scene);
    }
    return scene;
}
int32_t callVfn20(gptr<void> self)
{
    const uint32_t table = load<uint32_t>(self.addr + 0x18u) + 0x20u;
    const int32_t adjustment = load<int16_t>(table);
    const uint32_t target = load<uint32_t>(table + 4u);
    return ::ga2::call<int32_t(gptr<void>)>(target, gptr<void>(self.addr + static_cast<uint32_t>(adjustment)));
}
int32_t callVfn18(gptr<void> self)
{
    const uint32_t table = load<uint32_t>(self.addr + 0x18u) + 0x18u;
    const int32_t adjustment = load<int16_t>(table);
    const uint32_t target = load<uint32_t>(table + 4u);
    return ::ga2::call<int32_t(gptr<void>, int32_t)>(target,
        gptr<void>(self.addr + static_cast<uint32_t>(adjustment)), 0);
}
void notifyClip(int64_t clip) { Common_C00842(clip); }
}

// orig zettai 0x13d260, mugen-1 0x13e4b0, mugen-2 0x13de10, eigou-1 0x13e0c0, eigou-2 0x13f2e0; cluster C01032
// Dispatches the configuration window's active control, updates its selected state, and notifies the scene on transitions.
void C01032(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSceneTextOffset = 0x8B3Cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSceneTextOffset = 0x9D85u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSceneTextOffset = 0x8B44u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSceneTextOffset = 0xAE98u;
#else
    constexpr uint32_t kSceneTextOffset = 0x9D89u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);

    if (callVfn20(self) == 0 || load<uint32_t>(self.addr + 0x0Cu) != 0u ||
        load<uint32_t>(self.addr + 0x08u) != 0u)
        return;

    const uint32_t framework = ensureFramework();
    const gptr<void> element = Common_ElementAddr50(gptr<void>(framework), 0);
    if (Common_DispatchKeyToObjects_C00361(element, 5) != 0) {
        (void)callVfn18(self);
        store<uint32_t>(self.addr + 0x0Cu, 1u);
        notifyClip(1);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(element, 6) != 0) {
        const uint32_t currentName = load<uint32_t>(self.addr);
        if (currentName != 0u) {
            const uint32_t scene = ensureScene();
            const uint32_t sceneString = load<uint32_t>(scene + 0x1Cu);
            if (Game_C01570(gptr<const char>(sceneString + kSceneTextOffset), gptr<const char>(load<uint32_t>(self.addr))) != 0u) {
                Game_BeginCgSlotChange_C01530(gptr<void>(load<uint32_t>(self.addr + 4u)), 0x1E, 1, 1u);
                store<uint32_t>(self.addr + 0x08u, 1u);
                return;
            }
        }
        (void)callVfn18(self);
        store<uint32_t>(self.addr + 0x0Cu, 2u);
        notifyClip(5);
        return;
    }

    // The two directional branches join at the signed remainder instruction.
    // ADDIU wraps at 32 bits before DIV interprets the result as signed.
    const uint32_t step = Common_AnyChildVfn20ByIndex_C00363(element, 3) != 0 ? 2u :
                          Common_AnyChildVfn20ByIndex_C00363(element, 4) != 0 ? 1u : 0u;
    if (step != 0u) {
        const uint32_t next = load<uint32_t>(self.addr + 0x3Cu) + step;
        store<int32_t>(self.addr + 0x3Cu, static_cast<int32_t>(next) % 3);
        ReturnImmediately_C01065();
        Game_ReplaceThreeReferences_C01066(self);
        notifyClip(0);
        return;
    }

    if (Common_DispatchKeyToObjects_C00361(element, 0x0D) != 0) {
        store<uint32_t>(self.addr + 0x3Cu, 0u);
        ReturnImmediately_C01065();
        Game_ReplaceThreeReferences_C01066(self);
        notifyClip(4);
        return;
    }
    if (load<uint32_t>(self.addr + 0x10u) == 0u)
        return;
    if (Common_DispatchKeyToObjects_C00361(element, 0x0C) == 0)
        return;
    store<uint32_t>(self.addr + 0x14u, 0xFFFFFFFFu);
    notifyClip(3);
}
GA2_END_DISC_NS
