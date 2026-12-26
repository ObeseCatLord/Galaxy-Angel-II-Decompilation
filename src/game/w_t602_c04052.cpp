#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kSceneCache = 0x2d3be8u, kOwnerSlot = 0x2b6640u, kRecordOffset = 0x134u;
constexpr uint32_t kEntry = 0x1fe658u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kSceneCache = 0x2f01e8u, kOwnerSlot = 0x2d2b40u, kRecordOffset = 0x1804u;
constexpr uint32_t kEntry = 0x217ca0u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kSceneCache = 0x2d56e8u, kOwnerSlot = 0x2b8140u, kRecordOffset = 0x13cu;
constexpr uint32_t kEntry = 0x200100u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kSceneCache = 0x2fe2e8u, kOwnerSlot = 0x2e0bc0u, kRecordOffset = 0x1b3cu;
constexpr uint32_t kEntry = 0x224850u;
#else
constexpr uint32_t kSceneCache = 0x2f12a8u, kOwnerSlot = 0x2d3bc0u, kRecordOffset = 0x1808u;
constexpr uint32_t kEntry = 0x218c78u;
#endif

uint64_t signWord(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

// orig zettai 0x1fe658, mugen-1 0x217ca0, mugen-2 0x200100, eigou-1 0x224850, eigou-2 0x218c78; cluster C04052
// Ensure the cached scene exists, repack its selected record, set the manager state, and invoke its virtual method.
void C04052(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);

    uint32_t sceneObject = load<uint32_t>(kSceneCache);
    if (sceneObject == 0u)
    {
        sceneObject = C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(sceneObject));
        store<uint32_t>(kSceneCache, sceneObject);
    }
    const uint32_t scene = load<uint32_t>(sceneObject + 0x1cu);
    C01582(gptr<void>(scene + kRecordOffset));
    store<uint32_t>(self.addr + 0xa0u, 3u);

    const uint32_t ownerTable = load<uint32_t>(kOwnerSlot);
    const uint32_t owner = load<uint32_t>(ownerTable);
    const uint32_t methodBase = load<uint32_t>(owner + 0x34u) + 0x20u;
    const int32_t adjust = static_cast<int16_t>(load<uint16_t>(methodBase));
    const uint32_t function = load<uint32_t>(methodBase + 4u);
    const uint32_t thisWord = owner + static_cast<uint32_t>(adjust);
    ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(function, signWord(thisWord), 9u, 0u);
}
GA2_END_DISC_NS
#endif
