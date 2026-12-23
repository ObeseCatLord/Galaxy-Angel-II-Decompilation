// t214: the draw of one atomic with its owner's render state. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t214.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"

#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t wide214(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // the constant blend factor: the low byte of the unsigned integer part of `value` (c.le.s with 2^31 splits it)
    uint32_t blendFix214(float value)
    {
        const float limit = std::bit_cast<float>(0x4f000000u);
        if (limit <= value)
            return (static_cast<uint32_t>(::ga2::cvtWS(value - limit)) | 0x80000000u) & 0xffu;
        return static_cast<uint32_t>(::ga2::cvtWS(value)) & 0xffu;
    }
}

// orig zettai 0x001182f0, mugen-1 0x00118408, mugen-2 0x00118370, eigou-1 0x00118408, eigou-2 0x00118408; cluster C00436
// descriptive name: draws the atomic at self+0x20 with the state of the block at self+0x24: its light set (+0x64) and,
// when self+0x2c is set, view 0; frame mask (+0xf8), depth test (+0xe0, +0xe4, +0xe8) and fog (+0xec, colour +0xf0, depth
// (1 - +0xf4) * 255). With self+0x10: the colour alpha is multiplied by +0xd4, or (+0xfc set) a constant blend by the
// mode self+0x30 (0: 128 * +0xd4; 1, 2: 128 * alpha * +0xd4). Without it: opaque, or (+0xfc set) alpha tested by bit 0 of
// the word at (atomic+0x1c)+8 (clear when there is no such object). mugen-1 and both eigou discs stop the depth write
// around the mode 2 blend. Ends with the model system's frame mask. Frame 0x30.
int32_t Game_DrawStateAtomic_C00436(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    const uint32_t s1 = self.addr;
    const auto block = [s1]() { return load<uint32_t>(s1 + 0x24u); };
    const auto atomic = [s1]() { return load<uint32_t>(s1 + 0x20u); };
    const auto render = [&atomic]() { (void)AxlAtomicRender(wide214(atomic())); };

    {
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
        const uint32_t set = load<uint32_t>(block() + 0x64u);
        Common_SelectLightSet_C00457(gptr<void>(load<uint32_t>(system + 8u)), static_cast<int32_t>(set));
    }
    if (load<uint32_t>(s1 + 0x2cu) != 0u)
        Common_SelectViewObject_C00463(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu)), 0);
    (void)Gs_SetFrameMask(0u, load<uint32_t>(block() + 0xf8u));
    {
        const uint32_t p = block();
        const uint32_t write = load<uint32_t>(p + 0xe4u);
        (void)Gs_SetZStateContext(0u, load<uint32_t>(p + 0xe0u), 2u, write);
    }
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 1u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, load<uint32_t>(block() + 0xe8u));
    (void)Axl_SetRenderParam7_C04746(wide214(load<uint32_t>(kData_Ptr_RenderParam_t214)));
    if (load<uint32_t>(block() + 0xecu) != 0u)
    {
        const uint32_t p = block();
        const float nearness = load<float>(p + 0xf4u);
        const uint32_t colour = load<uint32_t>(p + 0xf0u);
        const float depth = (1.0f - nearness) * 255.0f;
        (void)Gs_SetZState(3u, 1u);
        (void)Axl_SetDepthParams_C04745(depth, depth, 0.0f, std::bit_cast<float>(0x4b7fffffu));
        (void)Gs_SetFogColour_C04637((colour >> 16) & 0xffu, (colour >> 8) & 0xffu, colour & 0xffu);
    }

    const uint32_t scaled = load<uint32_t>(s1 + 0x10u);
    const uint32_t blended = load<uint32_t>(block() + 0xfcu);
    if (scaled != 0u && blended == 0u)
    {
        const bool additive = load<uint32_t>(s1 + 0x30u) == 2u;
        if (additive)
            (void)Gs_SetAlphaPreset(0u, 1u);
        const uint32_t colour = Axl_AddrOf_10(gptr<void>(load<uint32_t>(atomic() + 0x14u))).addr;
        const uint32_t drawn = atomic();
        const float alpha = load<float>(colour + 0xcu);
        store<float>(colour + 0xcu, alpha * load<float>(block() + 0xd4u));
        (void)AxlAtomicRender(wide214(drawn));
        store<float>(colour + 0xcu, alpha);
        if (load<uint32_t>(s1 + 0x30u) == 2u)
            (void)Gs_SetAlphaPreset(0u, 0u);
    }
    else if (scaled != 0u)
    {
        const uint32_t colour = Axl_AddrOf_10(gptr<void>(load<uint32_t>(atomic() + 0x14u))).addr;
        const int32_t mode = load<int32_t>(s1 + 0x30u);
        const float unit = std::bit_cast<float>(0x43000000u);
        if (mode == 0 || mode == 1)
        {
            const float level = mode == 0 ? unit : load<float>(colour + 0xcu) * unit;
            const uint32_t fix = blendFix214(level * load<float>(block() + 0xd4u));
            (void)Gs_SetAlphaBlend(0u, 0u, 1u, 2u, 1u, fix);
        }
        else if (mode == 2)
        {
            const float level = load<float>(colour + 0xcu) * unit;
            const uint32_t fix = blendFix214(level * load<float>(block() + 0xd4u));
            (void)Gs_SetAlphaBlend(0u, 0u, 2u, 2u, 1u, fix);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
#endif
        }
        render();
        (void)Gs_SetAlphaPreset(0u, 0u);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        if (load<uint32_t>(s1 + 0x30u) == 2u)
            (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
#endif
    }
    else if (blended == 0u)
    {
        render();
    }
    else
    {
        const uint32_t owner = load<uint32_t>(atomic() + 0x1cu);
        const uint32_t bits = owner != 0u ? load<uint32_t>(owner + 8u) : 0x80000000u;
        if ((bits & 1u) == 0u)
        {
            (void)Gs_SetAlphaTest(0u, 1u, 2u, 0x80u, 0u);
            (void)Gs_SetAlphaBlend(0u, 0u, 1u, 2u, 1u, 0x80u);
        }
        else
        {
            (void)Gs_SetAlphaTest(0u, 1u, 6u, 0x80u, 0u);
            (void)Gs_SetAlphaBlend(0u, 2u, 2u, 2u, 0u, 0x80u);
        }
        render();
        (void)Gs_SetAlphaTest(0u, 0u, 4u, 0u, 0u);
        (void)Gs_SetAlphaPreset(0u, 0u);
    }
    if (load<uint32_t>(block() + 0xecu) != 0u)
        (void)Gs_SetZState(3u, 0u);
    const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
    (void)Gs_SetFrameMask(0u, load<uint32_t>(load<uint32_t>(system + 4u) + 0x40u));
    return 1;
}
GA2_END_DISC_NS
