// t187: drawing of one 3D model object with its own transform, projection and colours.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t187.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

namespace
{
    // lq t0..t3 / sq t0..t3: four quadwords are read before any is written.
    void copyBlock187(uint32_t dst, uint32_t src)
    {
        const __m128i a = ::ga2::load128(src);
        const __m128i b = ::ga2::load128(src + 0x10u);
        const __m128i c = ::ga2::load128(src + 0x20u);
        const __m128i d = ::ga2::load128(src + 0x30u);
        ::ga2::store128(dst, a);
        ::ga2::store128(dst + 0x10u, b);
        ::ga2::store128(dst + 0x20u, c);
        ::ga2::store128(dst + 0x30u, d);
    }

    // lq t9 / sq t9
    void copyQuad187(uint32_t dst, uint32_t src)
    {
        const __m128i q = ::ga2::load128(src);
        ::ga2::setGpr128(25, q);
        ::ga2::store128(dst, q);
    }

    // The table of the frame limits per model kind.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kLimits187 = 0x2da3e8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kLimits187 = 0x2f6bf8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kLimits187 = 0x2dbf68u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLimits187 = 0x304e78u;
#else
    constexpr uint32_t kLimits187 = 0x2f7cf8u;
#endif
}

// orig zettai 0x0011c0e0, mugen-1 0x0011c2f8, mugen-2 0x0011c160, eigou-1 0x0011c2f8, eigou-2 0x0011c2f8; cluster C00524
// Once the object's frame counter has reached the limit of its kind: builds the model matrix from the three angles, the
// two scales and the position, sets the projection around the screen size, the identity view (z 100) and the colour from
// +0x10, runs the callbacks of the frame's clump, restores the default matrices. Frame 0x2e0.
void Common_DrawModelObject_C00524(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x2e0u);
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr;
    const uint32_t info = at<uint32_t>(object);
    const uint32_t kind = at<uint32_t>(info + 0x4u);
    const int32_t index = static_cast<int8_t>(at<uint8_t>(info + 0x18u));
    const int32_t counter = at<int32_t>(info + 0x8u);
    const int32_t limit = at<int32_t>(kLimits187 + (kind << 2));
    const uint32_t clump = at<uint32_t>(info + 0x10u + static_cast<uint32_t>(index * 4));
    if (counter < limit)
        return;
    const uint32_t defaults = kData_Obj_CgDrawDefaults_t187;
    copyBlock187(sp + 0x50u, defaults);
    copyBlock187(sp + 0x90u, defaults + 0x40u);
    copyBlock187(sp + 0xd0u, defaults + 0x80u);
    copyQuad187(sp + 0x110u, defaults + 0x190u);
    copyQuad187(sp + 0x120u, defaults + 0x180u);

    const float angleX = Axl_WrapAngle(at<float>(object + 0x2cu));
    const float angleY = Axl_WrapAngle(at<float>(object + 0x30u));
    const float angleZ = Axl_WrapAngle(at<float>(object + 0x34u));
    const gptr<float> model(sp + 0x10u);
    sceVu0UnitMatrix(model);
    const uint32_t scaleX = at<uint32_t>(object + 0x38u);
    const uint32_t scaleY = at<uint32_t>(object + 0x3cu);
    at<uint32_t>(sp + 0x10u) = scaleX;
    at<uint32_t>(sp + 0x24u) = scaleY;
    sceVu0RotMatrixZ(model, model, angleZ);
    sceVu0RotMatrixX(model, model, angleX);
    sceVu0RotMatrixY(model, model, angleY);
    const uint32_t posX = at<uint32_t>(object + 0x14u);
    const uint32_t posY = at<uint32_t>(object + 0x18u);
    at<uint32_t>(sp + 0x40u) = posX;
    at<uint32_t>(sp + 0x44u) = posY;

    const uint32_t screen = Axl_GetStateMember().addr;
    const uint32_t halfHeight = at<uint32_t>(screen + 0xcu) >> 1;
    const uint32_t halfWidth = at<uint32_t>(screen + 0x8u) >> 1;
    const int32_t top = static_cast<int32_t>(0x800u - halfHeight);
    const int32_t left = static_cast<int32_t>(0x800u - halfWidth);
    Axl_SetTablePair(static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(left) - 1u)),
                     static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(top) - 1u)));

    const float one = ::ga2::floatFromBits(0x3f800000u);
    const float farZ = ::ga2::floatFromBits(0x47c35000u);
    at<float>(sp) = farZ;
    Axl_SetupProjectionMatrices(gptr<void>(sp + 0x130u), one, one, one, static_cast<float>(left), static_cast<float>(top),
                                one, ::ga2::floatFromBits(0x477ffa00u), one, farZ);
    Axl_SetTableBlock(gptr<const void>(sp + 0x130u));

    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::sqc2(sp + 0x230u, vf4);
    vu::sqc2(sp + 0x220u, vf5);
    vu::sqc2(sp + 0x210u, vf6);
    vu::sqc2(sp + 0x200u, vf7);
    at<uint32_t>(sp + 0x238u) = 0x42c80000u;
    AxlAddMatrix(0u, gptr<float>(sp + 0x200u));

    const uint32_t colors = at<uint32_t>(kData_Ptr_CgDrawColors_t187);
    for (uint32_t i = 0; i < 0x40u; i += 8u)
        at<uint64_t>(sp + 0x240u + i) = at<uint64_t>(colors + i);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    const uint32_t color = at<uint32_t>(object + 0x10u);
    const float unit = ::ga2::floatFromBits(0x3b808080u);
    at<float>(sp + 0x240u) = static_cast<float>((color >> 16) & 0xffu) * unit;
    at<float>(sp + 0x244u) = static_cast<float>((color >> 8) & 0xffu) * unit;
    at<float>(sp + 0x248u) = static_cast<float>(color & 0xffu) * unit;
    at<float>(sp + 0x24cu) = static_cast<float>(color >> 24) * unit;
    (void)Axl_SetRenderParam7_C04746(sp + 0x240u);
    AxlAddMatrix(1u, model);
    Axl_RunObjectCallbacks_C04840(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(clump))), 0u);
    copyQuad187(defaults + 0x180u, sp + 0x120u);
    Axl_SetTableBlock(gptr<const void>(sp + 0x50u));
    const uint32_t context = at<uint32_t>(kData_Ptr_CgDrawContext_t187);
    at<uint32_t>(at<uint32_t>(context + 0xcu) + 0x18u) = 0xffffffffu;
}
GA2_END_DISC_NS
