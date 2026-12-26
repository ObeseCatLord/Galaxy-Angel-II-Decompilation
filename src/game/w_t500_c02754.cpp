// orig zettai 0x1ace90, mugen-1 0x1bc5c8, mugen-2 0x1ae930, eigou-1 0x1c2030, eigou-2 0x1bd160; cluster C02754
// Lazily initialize the hyper-weapon camera framework and dispatch its key-7 event.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
constexpr uint32_t kRootSlot754[]{0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kFrameworkSlot754[]{0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kActivity754 = 0x0b90u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kActivity754 = 0x0a84u;
#else
constexpr uint32_t kActivity754 = 0x05f8u;
#endif
}

void CSLGHyperWeaponCameraManager_vfn_4(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);

    // bnel's load of saved s0 is the delay slot; no other body instruction runs
    // when this manager already has a non-null owner at +4.
    if (load<uint32_t>(self.addr + 4u) != 0u)
        return;

    uint32_t framework = load<uint32_t>(kFrameworkSlot754[GA2_DISC]);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(kFrameworkSlot754[GA2_DISC], framework);
    }

    const gptr<void> firstElement = Common_ElementAddr50(gptr<void>(framework), 0);
    const uint32_t rootForKey = load<uint32_t>(kRootSlot754[GA2_DISC]);
    const int32_t keyIndex = Game_GetIndexIfWord71C(gptr<void>(rootForKey), 7);
    // The child dispatcher saves these live registers under the camera frame.
    auto *ctx = ::ga2::g_env.ctx;
    const auto s0 = ctx->r[16], s1 = ctx->r[17], ra = ctx->r[31];
    ::ga2::abi::setScalarReg(ctx->r[16], firstElement.addr);
    ::ga2::abi::setScalarReg(ctx->r[17], kRootSlot754[GA2_DISC]);
    ::ga2::abi::setScalarReg(ctx->r[31], kAddr_CSLGHyperWeaponCameraManager_vfn_4 + 0x78u);
    const auto dispatched = Common_DispatchKeyToObjects_C00361(firstElement, keyIndex);
    ctx->r[16] = s0;
    ctx->r[17] = s1;
    ctx->r[31] = ra;
    if (dispatched != 0)
    {
        // The original reloads the global root pointer after the child callbacks.
        const uint32_t root = load<uint32_t>(kRootSlot754[GA2_DISC]);
        if (load<uint32_t>(root + kActivity754) == 0u)
            (void)Game_SetFlag4AndRunHandlers_C01711(gptr<void>(root));
        else
            (void)Game_ClearFlag4AndRunHandlers_C01712(gptr<void>(root));
    }
}
GA2_END_DISC_NS
