#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t resultVtables[]{0x2d4a08u, 0x2f1058u, 0x2d6508u, 0x2ff1e8u, 0x2f2118u};
constexpr uint32_t frameworkSlots[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t sceneVtables[]{0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u};
}

// orig zettai 0x14f308, mugen-1 0x152e20, mugen-2 0x14fb70, eigou-1 0x154800, eigou-2 0x153a38; cluster C01322
// Release the Result scene's optional object and font reference, restore the base Scene vtable, and optionally delete self.
uint64_t CScene_Result_vfn_7(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x20u, w114::kRa);

        const uint32_t object = self.addr;
        store<uint32_t>(object + 4u, resultVtables[GA2_DISC]);
        const uint32_t state = load<uint32_t>(object + 8u);
        if (state != 0u)
        {
            C01317(gptr<void>(state));
            (void)C00060(gptr<void>(state));
            store<uint32_t>(object + 8u, 0u);
        }
        (void)Common_ReleaseFontTexture_C00287();

        uint32_t framework = load<uint32_t>(frameworkSlots[GA2_DISC]);
        if (framework == 0u)
        {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(frameworkSlots[GA2_DISC], framework);
        }
        (void)Common_ExchangeWord1C(gptr<void>(framework), load<uint32_t>(object + 0x0cu));
        store<uint32_t>(object + 4u, sceneVtables[GA2_DISC]);
    }

    if ((flags & 1u) != 0u)
        return C00060(self);
    return sceneVtables[GA2_DISC];
}
GA2_END_DISC_NS
#endif
