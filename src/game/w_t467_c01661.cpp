// Wave t467: C01661's seven-way interface/state dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t managerSlot467[] = {0x002b6640u, 0x002d2b40u, 0x002b8140u, 0x002e0bc0u, 0x002d3bc0u};
constexpr uint32_t sceneSlot467[] = {0x002d3be8u, 0x002f01e8u, 0x002d56e8u, 0x002fe2e8u, 0x002f12a8u};
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneGate467 = 0x8b4cu;
constexpr uint32_t managerField467 = 0x53cu;
constexpr uint32_t managerGlobal467 = 0x002cca6cu;
constexpr uint32_t cgGate467 = 0x1e8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneGate467 = 0x9d9cu;
constexpr uint32_t managerField467 = 0x54cu;
constexpr uint32_t managerGlobal467 = 0x002e8fbcu;
constexpr uint32_t cgGate467 = 0x1ecu;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sceneGate467 = 0x8b54u;
constexpr uint32_t managerField467 = 0x53cu;
constexpr uint32_t managerGlobal467 = 0x002ce58cu;
constexpr uint32_t cgGate467 = 0x1e8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneGate467 = 0xaeb0u;
constexpr uint32_t managerField467 = 0x5ecu;
constexpr uint32_t managerGlobal467 = 0x002f7070u;
constexpr uint32_t cgGate467 = 0x24cu;
#else
constexpr uint32_t sceneGate467 = 0x9da0u;
constexpr uint32_t managerField467 = 0x54cu;
constexpr uint32_t managerGlobal467 = 0x002ea06cu;
constexpr uint32_t cgGate467 = 0x1ecu;
#endif

void callInterface467()
{
    const uint32_t root = load<uint32_t>(managerSlot467[GA2_DISC]);
    const uint32_t object = load<uint32_t>(root);
    const uint32_t entry = load<uint32_t>(object + 0x34u) + 0x20u;
    const int32_t adjustment = load<int16_t>(entry);
    const uint32_t target = load<uint32_t>(entry + 4u);
    (void)::ga2::call<uint32_t(gptr<void>, uint64_t, uint64_t, uint64_t)>(target,
        gptr<void>(object + static_cast<uint32_t>(adjustment)), 5u, 0u, static_cast<uint64_t>(object));
}

uint32_t ensureScene467()
{
    const uint32_t slot = sceneSlot467[GA2_DISC];
    uint32_t scene = load<uint32_t>(slot);
    if (!scene) {
        scene = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot, scene);
    }
    return scene;
}
}

// orig zettai 0x163580, mugen-1 0x16d948, mugen-2 0x165020, eigou-1 0x170758, eigou-2 0x16e468; cluster C01661
// Dispatch selectors 0, 1 and 2..6 to the state, flag-clear and empty epilogue paths.
void Game_DispatchInterfaceState_C01661(gptr<void> self, uint64_t selector)
{
    uint32_t slot;
    int32_t index;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);

        if (selector == 1u) {
            (void)Game_ClearFlag2AndRunHandlers_C01714(gptr<void>(load<uint32_t>(managerGlobal467)));
            return;
        }
        if (selector != 0u)
            return;
        const int32_t state = Game_GetWord_C01522(self);
        if (state == 2) {
            callInterface467();
            return;
        }
        if (state != 3)
            return;
        const uint32_t child = load<uint32_t>(ensureScene467() + 0x1cu);
        index = load<uint32_t>(child + sceneGate467) != 0u ? 0x1d : 0x1c;
        slot = load<uint32_t>(load<uint32_t>(managerGlobal467) + managerField467);
    }
    Game_BeginCgSlotChange_C01530(gptr<void>(slot), index, 1, 0u);
}
GA2_END_DISC_NS
