// t224: the draw of an effect task with a model clump and a list of atomics (C03124, mugen-1 and eigou only). The name is
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t224.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001d77e0, eigou-1 0x001df0b0, eigou-2 0x001d8378; cluster C03124
// Nothing (returns 1) while the owner word is 0 or the word +0x50 of the object at record +0x5c is set (the record is at
// self +0x60). Else sets additive drawing, updates the clump of the record's model (+4) from the matrix at its +0x10,
// renders the atomics of its list and restores the states. Returns 1. Frame 0x60: the identity at +0, s0..s2 +0x40, ra
// +0x58.
int32_t Game_DrawModelAtomics_C03124(gptr<void> self)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t record = self.addr + 0x60u;
    const uint32_t owner = load<uint32_t>(kData_Ptr_EffectOwner_t224);
#if GA2_DISC_IS(EIGOU_1)
    if (load<uint32_t>(owner + 0x4f0u) == 0u)
#else
    if (load<uint32_t>(owner + 0x450u) == 0u)
#endif
        return 1;
    if (load<uint32_t>(load<uint32_t>(record + 0x5cu) + 0x50u) != 0u)
        return 1;
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);

    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::sqc2(sp + 0x30u, vf4);
    vu::sqc2(sp + 0x20u, vf5);
    vu::sqc2(sp + 0x10u, vf6);
    vu::sqc2(sp, vf7);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    AxlAddMatrix(1u, gptr<float>(sp));

    const uint32_t parameter = load<uint32_t>(kData_Word_DrawParam_t224);
    (void)Axl_SetRenderParam7_C04746(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(parameter))));
    Axl_SetFlag(1);
    Axl_ClearFlag(3);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    Axl_SetFlag(2);
    Axl_SetFlag(4);

    const uint32_t model = load<uint32_t>(record + 4u);
    (void)EffectModelClumpUpdateFrame(load<uint32_t>(model), gptr<float>(model + 0x10u));
    const uint32_t current = load<uint32_t>(record + 4u);
    const uint32_t clump = load<uint32_t>(current);
    uint32_t node = load<uint32_t>(current + 8u);
    const int32_t count = load<int32_t>(clump + 0x1cu);
    for (int32_t i = 0; i < count; ++i)
    {
        (void)AxlAtomicRender(static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(node))));
        node = load<uint32_t>(node + 0x18u);
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif
GA2_END_DISC_NS
