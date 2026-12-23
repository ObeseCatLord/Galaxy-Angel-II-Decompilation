// t214: a textured beam of two cross quads between the object's end point and a point 50 units back along its direction,
// widened by 1.5 towards the current model. Name is descriptive.
#include "game/w_t214_common.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

    // lqc2 vf4; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q; cfc2 $t9, Q; mtc1: the length of the quadword at `address`
    float length214b(uint32_t address)
    {
        vu::Vec vf4 = vu::lqc2(address);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vf4);
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<1>(vf4));
        vf4 = vu::add<vu::X>(vf4, vf4, vu::bc<2>(vf4));
        vu::set(4, vf4);
        vu::setQ(vu::sqrt(vu::lane<vu::x>(vf4)));
        t35vu::setGprLow(25, vu::bits(vu::q()));
        return vu::q();
    }

    // lqc2 vf4; qmtc2 $t9 (= factor), vf5; vmulx.xyz vf4, vf4, vf5x; sqc2
    void scale214b(uint32_t source, uint32_t destination, float factor)
    {
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, factor);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<vu::x>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }
}

// orig zettai 0x001c10c8, mugen-1 0x001c56d8, mugen-2 0x001c2b68, eigou-1 0x001ccca0, eigou-2 0x001c6270; cluster C02993
// descriptive name: the beam of the object: end = self+0x74, start = end minus the direction (end - self+0x68) scaled to
// length 50 (zero when the direction is zero), side = (direction x (model position - end)) scaled to 1.5. Corners
// end +/- side and start +/- side as a strip; the first two have alpha 255, the last two 0. Frame 0x120: the unit matrix
// at +0, end +0x40, start +0x50, direction +0x60, scaled +0x70, to-model +0x80, side +0x90, corners +0xa0, texture
// coordinates +0xd0.
int32_t Game_DrawModelBeam_C02993(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x120u);
    w214::save(frame, 0x108u, w114::kS3);
    w214::save(frame, 0xf0u, w114::kS0);
    w214::save(frame, 0xf8u, w114::kS1);
    w214::save(frame, 0x100u, w114::kS2);
    w214::save(frame, 0x110u, w114::kRa);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    w214::saveF(frame, 0x118u, 20u);
#endif
    const uint32_t sp = frame.addr();
    const uint32_t object = self.addr + 0x60u;
    const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (Game_GetWord448(gptr<void>(game)) == 0u)
        return 1;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex = 0x4f0u, kTextureOwner = 0x6f8u;
#else
    constexpr uint32_t kIndex = 0x450u, kTextureOwner = 0x634u;
#endif
    if (load<uint32_t>(game + kIndex) == 0u)
        return 1;
#endif
    (void)Gs_SetAlphaPreset(0u, 1u);
    w214::stateBlock(0u, 0u, 0u, 0u);
    t35vu::makeIdentity(sp);
    AxlAddMatrix(1u, gptr<float>(sp));
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
    w214::flags();

    const uint32_t end = sp + 0x40u, start = sp + 0x50u, direction = sp + 0x60u;
    const float ex = load<float>(object + 0x14u);
    w214::put(end, ex);
    const float ey = load<float>(object + 0x18u);
    w214::put(end + 4u, ey);
    const float ez = load<float>(object + 0x1cu);
    w214::put(end + 8u, ez);
    w214::put(direction, ex - load<float>(object + 8u));
    w214::put(direction + 4u, ey - load<float>(object + 0xcu));
    const float fromZ = load<float>(object + 0x10u);
    w214::putWord(direction + 0xcu, 0u);
    w214::put(direction + 8u, ez - fromZ);
    float length = length214b(direction);
    const float zero = load<float>(direction + 0xcu);
    const uint32_t back = sp + 0x70u;
    for (uint32_t i = 0; i < 4u; ++i)
        w214::put(back + 4u * i, zero);
    if (!(length == zero))
        scale214b(direction, back, w214::divS(w214::fb(0x42480000u), length));

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    {
        const float x = load<float>(end) - load<float>(back);
        const float y = load<float>(end + 4u) - load<float>(back + 4u);
        const float z = load<float>(end + 8u) - load<float>(back + 8u);
        const uint32_t gameAgain = load<uint32_t>(kData_Ptr_ObjMgr_t214);
        w214::put(start, x);
        const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
        w214::put(start + 4u, y);
        w214::put(start + 8u, z); // stored in the delay slot of the call
        const uint32_t index = Game_GetWord448(gptr<void>(gameAgain));
        const uint32_t model = load<uint32_t>(models + index * 4u);
#else
    {
        const float x = load<float>(end) - load<float>(back);
        const float y = load<float>(end + 4u) - load<float>(back + 4u);
        const float z = load<float>(end + 8u) - load<float>(back + 8u);
        const uint32_t gameAgain = load<uint32_t>(kData_Ptr_ObjMgr_t214);
        const uint32_t models = load<uint32_t>(load<uint32_t>(kData_Ptr_ModelSystem_t214) + 0xcu);
        const uint32_t index = load<uint32_t>(gameAgain + kIndex);
        w214::put(start, x);
        w214::put(start + 4u, y);
        w214::put(start + 8u, z);
        const uint32_t model = load<uint32_t>(models + index * 4u);
#endif
        const uint32_t toModel = sp + 0x80u;
        w214::put(toModel, load<float>(model) - load<float>(end));
        w214::put(toModel + 4u, load<float>(model + 4u) - load<float>(end + 4u));
        const float modelZ = load<float>(model + 8u);
        w214::put(toModel + 0xcu, zero);
        w214::put(toModel + 8u, modelZ - load<float>(end + 8u));
    }

    const uint32_t side = sp + 0x90u;
    {
        vu::Vec vf4 = vu::lqc2(direction);
        const vu::Vec vf5 = vu::lqc2(sp + 0x80u);
        const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
        vf4 = vu::opmsub(vf4, acc, vf5, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setAcc(acc);
        vu::sqc2(side, vf4);
    }
    length = length214b(side);
    if (!(length == zero))
        scale214b(side, side, w214::divS(w214::fb(0x3fc00000u), length));

    // corners: end + side, end - side, start + side, start - side
    const uint32_t corners = sp + 0xa0u;
    {
        float n[3], p[3], q[3];
        for (uint32_t k = 0; k < 3u; ++k)
            n[k] = load<float>(side + 4u * k);
        for (uint32_t k = 0; k < 3u; ++k)
        {
            p[k] = load<float>(end + 4u * k);
            q[k] = load<float>(start + 4u * k);
        }
        for (uint32_t k = 0; k < 3u; ++k)
        {
            w214::put(corners + 4u * k, p[k] + n[k]);
            w214::put(corners + 0xcu + 4u * k, p[k] - n[k]);
            w214::put(corners + 0x18u + 4u * k, q[k] + n[k]);
            w214::put(corners + 0x24u + 4u * k, q[k] - n[k]);
        }
    }
    const uint32_t uv = sp + 0xd0u;
    w214::copy32(uv, kData_Table_BeamUv_C02993_t214);
    const uint32_t gameLast = load<uint32_t>(kData_Ptr_ObjMgr_t214);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t texture = load<uint32_t>(load<uint32_t>(gameLast + 0x584u) + 0x2cu);
#else
    const uint32_t texture = load<uint32_t>(load<uint32_t>(gameLast + kTextureOwner) + 0x18u);
#endif
    (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);
    Axl_BeginPrimitive_C04761(0x13u);
    for (int32_t i = 0; i < 4; ++i)
    {
        const uint32_t t = uv + 8u * static_cast<uint32_t>(i);
        Axl_SetVec2Slot(load<float>(t), load<float>(t + 4u), 0u);
        const float alpha = i < 2 ? w214::fb(0x437f0000u) : 0.0f;
        Axl_SetVec4(w214::fb(0x437f0000u), w214::fb(0x43480000u), w214::fb(0x40800000u), alpha);
        const uint32_t v = corners + 0xcu * static_cast<uint32_t>(i);
        (void)Axl_AddChunkPoint_C04765(load<float>(v), load<float>(v + 4u), load<float>(v + 8u));
    }
    (void)Axl_CountAndFlush_C04764();
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
GA2_END_DISC_NS
