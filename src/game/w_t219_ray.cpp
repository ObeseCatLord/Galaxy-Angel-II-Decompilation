// t219: the line a placed task of eigou-1 draws from its point along its direction.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t219.h"
#include "game/w_t219_vu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu0 = ::ga2::vu0;

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001b1e78; cluster C02519
// descriptive name: keeps the placement matrix (+0x70) while the mode is unchanged, else copies it again from +0x64.
// Draws a red line from the point at +0xa0 along the matrix's third row times 100000; mode 0 scales the ends' x and z
// to a thousandth and puts them at y 0. Returns 1. Frame 0x80: the unit matrix at +0, the two ends at +0x40 and +0x50,
// the direction at +0x60.
int32_t Game_DrawAimLine_C02519(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x70u, w114::kS0);
    w114::save(frame, 0x78u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    const uint32_t task = object + 0x60u;
    const uint32_t modeObject = kData_Word_ModeObject_t219;
    if (load<uint32_t>(object + 0xb0u) != load<uint32_t>(load<uint32_t>(modeObject) + 0x4f0u))
    {
        const uint32_t source = load<uint32_t>(task + 4u);
        if (source != 0u)
            w219::copyQuads4(object + 0x70u, source);
        store<uint32_t>(task + 0x50u, load<uint32_t>(load<uint32_t>(modeObject) + 0x4f0u));
    }
    (void)Gs_SetAlphaPreset(0u, 1u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    w219::identity(sp);
    AxlAddMatrix(1u, gptr<float>(sp));
    (void)Axl_SetRenderParam7_C04746(w219::sx(load<uint32_t>(kData_Word_DrawParam_t201)));
    Axl_SetFlag(1);
    constexpr int32_t kCleared[]{3, 5, 6, 7, 8, 2};
    for (const int32_t flag : kCleared)
        Axl_ClearFlag(flag);
    Axl_SetFlag(4);
    {
        const float x = load<float>(task + 0x40u);
        const float y = load<float>(task + 0x44u);
        const float z = load<float>(task + 0x48u);
        const uint32_t rows = task + 0x10u;
        store<float>(sp + 0x40u, x);
        store<float>(sp + 0x44u, y);
        store<float>(sp + 0x48u, z);
        store<float>(sp + 0x68u, 1.0f);
        store<uint32_t>(sp + 0x60u, 0u);
        store<uint32_t>(sp + 0x64u, 0u);
        store<uint32_t>(sp + 0x6cu, 0u);
        const vu0::Vec vf4 = vu0::lqc2(rows), vf5 = vu0::lqc2(rows + 0x10u), vf6 = vu0::lqc2(rows + 0x20u),
                       vf7 = vu0::lqc2(rows + 0x30u);
        const vu0::Vec vf8 = vu0::lqc2(sp + 0x60u);
        vu0::Vec acc = vu0::acc();
        acc = vu0::mula<w219::kXyzw>(acc, vf4, vu0::bc<vu0::x>(vf8));
        acc = vu0::madda<w219::kXyzw>(acc, vf5, vu0::bc<vu0::y>(vf8));
        acc = vu0::madda<w219::kXyzw>(acc, vf6, vu0::bc<vu0::z>(vf8));
        const vu0::Vec vf9 = vu0::madd<w219::kXyzw>(vu0::reg(9), acc, vf7, vu0::bc<vu0::w>(vf8));
        vu0::sqc2(sp + 0x60u, vf9);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
    }
    {
        // vmulx.xyz by 100000: w stays
        const vu0::Vec direction = vu0::lqc2(sp + 0x60u);
        const vu0::Vec length = vu0::qmtc2AfterMfc1(std::bit_cast<float>(0x47c35000u), 25u);
        const vu0::Vec far = vu0::mul<vu0::X | vu0::Y | vu0::Z>(direction, direction, vu0::bc<vu0::x>(length));
        vu0::sqc2(sp + 0x60u, far);
        vu0::set(4, far);
        vu0::set(5, length);
    }
    const float farX = load<float>(sp + 0x60u);
    float x1 = load<float>(sp + 0x40u);
    const float farY = load<float>(sp + 0x64u);
    const float y1 = load<float>(sp + 0x44u);
    float x2 = farX + x1;
    const float farZ = load<float>(sp + 0x68u);
    float z1 = load<float>(sp + 0x48u);
    const float y2 = farY + y1;
    const uint32_t mode = load<uint32_t>(task + 0x50u);
    float z2 = farZ + z1;
    store<float>(sp + 0x50u, x2);
    store<float>(sp + 0x54u, y2);
    store<float>(sp + 0x58u, z2);
    if (mode == 0u)
    {
        const float scale = std::bit_cast<float>(0x3a83126eu);
        store<uint32_t>(sp + 0x44u, 0u);
        z2 = z2 * scale;
        store<uint32_t>(sp + 0x54u, 0u);
        x1 = x1 * scale;
        z1 = z1 * scale;
        x2 = x2 * scale;
        store<float>(sp + 0x58u, z2);
        store<float>(sp + 0x40u, x1);
        store<float>(sp + 0x48u, z1);
        store<float>(sp + 0x50u, x2);
    }
    Axl_BeginPrimitive_C04761(2u);
    Axl_SetVec4(255.0f, 0.0f, 0.0f, 128.0f);
    (void)Axl_AddChunkPoint_C04765(load<float>(sp + 0x40u), load<float>(sp + 0x44u), load<float>(sp + 0x48u));
    (void)Axl_AddChunkPoint_C04765(load<float>(sp + 0x50u), load<float>(sp + 0x54u), load<float>(sp + 0x58u));
    (void)Axl_CountAndFlush_C04764();
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif

GA2_END_DISC_NS
