#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

constexpr uint32_t kFrameworkSlot[5] = {0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
constexpr unsigned kDisc = GA2_DISC;
}

// orig zettai 0x154468, mugen-1 0x158380, mugen-2 0x154d60, eigou-1 0x15a348, eigou-2 0x1591f0; cluster C01397
// Dispatch effect key 5, creating, advancing, or releasing the scene's effect model according to its current state.
// UNVERIFIED: successful model cloning and lazy framework construction are not covered by these isolated fixtures.
void CScene_3DEffectTest_vfn_2(gptr<void> self, float dt)
{
    uint32_t createdAnimation = 0u;
    uint32_t createdSetter = 0u;
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x00u, 16u);
        w114::save(frame, 0x08u, 17u);
        w114::save(frame, 0x10u, 18u);
        w114::save(frame, 0x18u, 31u);
        ::ga2::store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);

        uint32_t framework = load<uint32_t>(kFrameworkSlot[kDisc]);
        if (framework == 0u) {
            framework = C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(kFrameworkSlot[kDisc], framework);
        }
        const uint32_t controls = Common_ElementAddr50(gptr<void>(framework), 0).addr;
        const uint32_t oldModel = load<uint32_t>(self.addr + 0x38u);
        const int32_t dispatch = Common_DispatchKeyToObjects_C00361(gptr<void>(controls), 5);

        if (oldModel == 0u) {
            if (dispatch != 0) {
                const uint32_t clone = Common_CloneModel_C00641(gptr<void>(self.addr + 8u),
                                                                 gptr<void>(load<uint32_t>(self.addr + 0x44u))).addr;
                const uint32_t animation = load<uint32_t>(clone + 4u);
                store<uint32_t>(self.addr + 0x38u, clone);
                Axl_SetFloat_4(gptr<void>(animation), 0.0f);
                createdAnimation = load<uint32_t>(load<uint32_t>(self.addr + 0x38u) + 4u);
                createdSetter = 1u;
            }
        } else if (dispatch != 0) {
            Common_ReleaseClumpParts_C00646(gptr<void>(self.addr + 8u),
                                             gptr<void>(load<uint32_t>(self.addr + 0x38u)));
            store<uint32_t>(self.addr + 0x38u, 0u);
        } else {
            const uint32_t model = load<uint32_t>(self.addr + 0x38u);
            sceVu0UnitMatrix(gptr<float>(model + 0x10u));
            EffectModelAnimUpdate(gptr<void>(load<uint32_t>(self.addr + 0x38u)), dt);
            Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(self.addr + 0x38u)));
        }
    }

    if (createdSetter != 0u)
        Axl_SetWord_0(gptr<void>(createdAnimation), 3u);
}
#endif
GA2_END_DISC_NS
