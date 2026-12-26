#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kFrameworkSlot1419[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kSceneSlot1419[]{0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t kTypeTable1419[]{0x2deb80u, 0x2fb6d0u, 0x2e0730u, 0x309ac0u, 0x2fcaf0u};
constexpr int32_t kLastIndex1419[]{4, 14, 4, 6, 14};
constexpr uint32_t kVtableOffset1419[]{0x8b48u, 0x9d94u, 0x8b50u, 0xaea8u, 0x9d98u};

#if GA2_FAMILY_IS(A)
constexpr uint32_t kFrameworkTextureSize1419 = 0xacu;
#else
constexpr uint32_t kFrameworkTextureSize1419 = 0xb0u;
#endif

uint64_t signExtend1419(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

uint32_t ensureFramework1419()
{
    uint32_t framework = load<uint32_t>(kFrameworkSlot1419[GA2_DISC]);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot1419[GA2_DISC], framework);
    }
    return framework;
}
}

// orig zettai 0x155ca0, mugen-1 0x159c10, mugen-2 0x156598, eigou-1 0x15bbd8, eigou-2 0x15aa80; cluster C01419
// Ensure the loading scene's framework and scene objects, then select and install its texture heap size.
void CScene_SlgNowLoading_vfn_6()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x00u, 16u); w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u); w114::save(frame, 0x18u, 19u);
    w114::save(frame, 0x20u, 20u); w114::save(frame, 0x28u, 21u);
    w114::save(frame, 0x30u, 31u);

    uint32_t framework = ensureFramework1419();
    if (load<uint32_t>(framework + kFrameworkTextureSize1419) != 0u)
        return;

    // The listing repeats this allocation guard after the first field check. It matters if the allocator returned null.
    if (framework == 0u)
        framework = ensureFramework1419();

    uint64_t selectedSize = signExtend1419(Common_GetConst600000());
    int32_t index = 0;
    const uint32_t table = kTypeTable1419[GA2_DISC];
    do
    {
        uint32_t scene = load<uint32_t>(kSceneSlot1419[GA2_DISC]);
        if (scene == 0u)
        {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(kSceneSlot1419[GA2_DISC], scene);
        }

        const uint32_t vtable = load<uint32_t>(scene + 0x1cu);
        const uint32_t slotValue = load<uint32_t>(vtable + kVtableOffset1419[GA2_DISC]);
        if (load<uint32_t>(table + static_cast<uint32_t>(index) * 8u) == slotValue)
            selectedSize = signExtend1419(load<uint32_t>(table + static_cast<uint32_t>(index) * 8u + 4u));
        ++index;
    } while (index <= kLastIndex1419[GA2_DISC]);

    framework = load<uint32_t>(kFrameworkSlot1419[GA2_DISC]);
    if (framework == 0u)
        framework = ensureFramework1419();
    (void)Common_ResizeTextureHeap_C00298(gptr<void>(framework), selectedSize);
}
GA2_END_DISC_NS
