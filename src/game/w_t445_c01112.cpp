#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kFrameworkSlot = 0x002fe2e4u;
constexpr uint32_t kSelectorTable = 0x003084c0u;

uint32_t framework445()
{
    uint32_t framework = load<uint32_t>(kFrameworkSlot);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot, framework);
    }
    return framework;
}
}

// orig eigou-1 0x1431d0; cluster C01112
// Dispatch gallery-top input, refresh a valid selector, and route the play/close actions while the Cg flag is set.
void COmakeGalleryTopPage_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);

    const uint32_t s = self.addr;
    if (load<uint32_t>(s + 8u) == 0u)
        return;

    const uint32_t input = Common_ElementAddr50(gptr<void>(framework445()), 0).addr;
    int32_t selected = -1;
    if (Common_DispatchKeyToObjects_C00361(gptr<void>(input), 1) != 0)
        selected = 0;
    else if (Common_DispatchKeyToObjects_C00361(gptr<void>(input), 2) != 0)
        selected = 2;
    else if (Common_DispatchKeyToObjects_C00361(gptr<void>(input), 4) != 0)
        selected = 1;
    else if (Common_DispatchKeyToObjects_C00361(gptr<void>(input), 3) != 0)
        selected = 3;

    if (selected != -1)
    {
        const uint32_t page = load<uint32_t>(s + 0x9cu);
        const uint32_t entry = load<uint32_t>(kSelectorTable + (page * 4u + static_cast<uint32_t>(selected)) * 4u);
        if (static_cast<int32_t>(entry) >= 0)
        {
            (void)Common_C00842(0);
            store<uint32_t>(s + 0x9cu, entry);
            (void)Game_RefreshObjectReferences_C01113(self);
        }
    }

    if (Cg_TestFlag4(gptr<void>(load<uint32_t>(s + 4u)), gptr<void>(load<uint32_t>(s + 0x14u))) == 0u)
        return;

    if (Common_DispatchKeyToObjects_C00361(gptr<void>(input), 5) == 0)
    {
        if (Common_DispatchKeyToObjects_C00361(gptr<void>(input), 6) != 0)
        {
            (void)Common_C00842(5);
            Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(s)), 2u, 6u, 0u);
        }
    }
    else
    {
        (void)Common_C00842(1);
        const uint32_t page = load<uint32_t>(s + 0x9cu);
        if (page < 8u)
            Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(s)), 1u, 3u, page);
    }
}
#endif
GA2_END_DISC_NS
