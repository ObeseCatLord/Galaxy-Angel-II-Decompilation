// t214: the tracer of the discs that ask the game object for the model index (zettai, mugen-2). Names are descriptive.
#include "game/w_t214_common.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

    // lqc2 vf4; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q; cfc2 $t9, Q: the length of the quadword at `address`
    float length214t(uint32_t address)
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

    // the quadword at `source` scaled in xyz by `factor` (mfc1; qmtc2; vmulx.xyz), stored at `destination`
    void scale214t(uint32_t source, uint32_t destination, float factor)
    {
        vu::Vec vf4 = vu::lqc2(source);
        const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, factor);
        vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<vu::x>(vf5));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::sqc2(destination, vf4);
    }
}

// orig zettai 0x001909b0, mugen-2 0x00192450; cluster C06949
// descriptive name: the tracer of a shot. Without a current model: one yellow point in the ground plane at self+0x74
// (x, z scaled by 0.001). With one: two cross quads from the position self+0x74 back 50 units against self+0x74 -
// self+0x68, half width 1.5 towards the model, unless the model is farther than 1000; white, the alpha 255 at the head
// and 0 at the tail. Frame 0x160: unit matrix +0 (point) or +0x40, head +0x80, tail +0x90, direction +0xa0, the 50 units
// +0xb0, to-model +0xc0, side +0xd0, corners +0xe0, texture coordinates +0x110.
int32_t Game_DrawTracer_C06949(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x160u);
    w214::save(frame, 0x148u, w114::kS3);
    w214::save(frame, 0x130u, w114::kS0);
    w214::save(frame, 0x138u, w114::kS1);
    w214::save(frame, 0x140u, w114::kS2);
    w214::save(frame, 0x150u, w114::kRa);
    w214::saveF(frame, 0x158u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t s0 = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214))) == 0u)
    {
        w214::stateBlock(0u, 0u, 0u, 0u);
        t35vu::makeIdentity(sp);
        AxlAddMatrix(1u, gptr<float>(sp));
        (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_ClearFlag(2);
        Axl_ClearFlag(4);
        Axl_BeginPrimitive_C04761(1u);
        const float level = w214::fb(0x437f0000u);
        Axl_SetVec4(level, level, 0.0f, level);
        const float small = w214::fb(0x3a83126eu);
        const float x = load<float>(s0 + 0x14u);
        const float z = load<float>(s0 + 0x1cu);
        (void)Axl_AddChunkPoint_C04765(x * small, 0.0f, z * small);
        (void)Axl_CountAndFlush_C04764();
        return 1;
    }
    (void)Gs_SetAlphaPreset(0u, 1u);
    w214::stateBlock(0u, 0u, 0u, 0u);
    const uint32_t unit = sp + 0x40u;
    t35vu::makeIdentity(unit);
    AxlAddMatrix(1u, gptr<float>(unit));
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
    w214::flags();

    const uint32_t head = sp + 0x80u, tail = sp + 0x90u, direction = sp + 0xa0u, step = sp + 0xb0u,
                   toModel = sp + 0xc0u, side = sp + 0xd0u;
    for (uint32_t k = 0; k < 3u; ++k)
    {
        const float to = load<float>(s0 + 0x14u + 4u * k);
        w214::put(head + 4u * k, to);
        const float from = load<float>(s0 + 8u + 4u * k);
        if (k == 2u)
            w214::putWord(direction + 0xcu, 0u);
        w214::put(direction + 4u * k, to - from);
    }
    {
        const float length = length214t(direction);
        const float zero = load<float>(direction + 0xcu);
        for (uint32_t k = 0; k < 4u; ++k)
            w214::put(step + 4u * k, zero);
        if (!(length == zero))
            scale214t(direction, step, w214::divS(50.0f, length));
    }
    for (uint32_t k = 0; k < 3u; ++k)
        w214::put(tail + 4u * k, load<float>(head + 4u * k) - load<float>(step + 4u * k));
    {
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
        const uint32_t table = load<uint32_t>(system + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(game));
        const uint32_t model = load<uint32_t>(table + index * 4u);
        for (uint32_t k = 0; k < 3u; ++k)
        {
            if (k == 2u)
                w214::putWord(toModel + 0xcu, 0u);
            w214::put(toModel + 4u * k, load<float>(model + 4u * k) - load<float>(head + 4u * k));
        }
    }
    if (w214::fb(0x447a0000u) < length214t(toModel))
        return 1;
    {
        vu::Vec vf4 = vu::lqc2(direction);
        const vu::Vec vf5 = vu::lqc2(toModel);
        const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
        vf4 = vu::opmsub(vf4, acc, vf5, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setAcc(acc);
        vu::sqc2(side, vf4);
    }
    {
        const float length = length214t(side);
        if (!(length == 0.0f))
            scale214t(side, side, w214::divS(1.5f, length));
    }
    const uint32_t corners = sp + 0xe0u;
    {
        float n[3], p[3], q[3];
        for (uint32_t k = 0; k < 3u; ++k)
        {
            n[k] = load<float>(side + 4u * k);
            p[k] = load<float>(head + 4u * k);
            q[k] = load<float>(tail + 4u * k);
        }
        for (uint32_t k = 0; k < 3u; ++k)
        {
            w214::put(corners + 4u * k, p[k] + n[k]);
            w214::put(corners + 0xcu + 4u * k, p[k] - n[k]);
            w214::put(corners + 0x18u + 4u * k, q[k] + n[k]);
            w214::put(corners + 0x24u + 4u * k, q[k] - n[k]);
        }
    }
    const uint32_t uv = sp + 0x110u;
    w214::copy32(uv, kData_Table_TracerUv_C06949_t214);
    const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
    const uint32_t texture = load<uint32_t>(load<uint32_t>(game + 0x584u));
    (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);
    Axl_BeginPrimitive_C04761(0x13u);
    for (int32_t i = 0; i < 4; ++i)
    {
        const uint32_t t = uv + 8u * static_cast<uint32_t>(i);
        Axl_SetVec2Slot(load<float>(t), load<float>(t + 4u), 0u);
        const float level = w214::fb(0x437f0000u);
        Axl_SetVec4(level, level, level, i < 2 ? level : 0.0f);
        const uint32_t v = corners + 0xcu * static_cast<uint32_t>(i);
        (void)Axl_AddChunkPoint_C04765(load<float>(v), load<float>(v + 4u), load<float>(v + 8u));
    }
    (void)Axl_CountAndFlush_C04764();
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

// orig zettai 0x00186840, mugen-2 0x001882e0; cluster C06929
// descriptive name: the beam of a shot. Without a current model: a white line in the ground plane from self+0x64 to
// self+0x70 (scaled by 0.001). With one: two cross quads from self+0x70 back along self+0x70 - self+0x64, half width 1
// towards the model, unless the model is farther than 1000; the colour follows the kind ((self+0x8c)+0x16c, 1 to 5,
// else black), alpha 128 at the head and 0 at the tail. Frame 0x160: unit matrix +0 (line) or +0x40, head +0x80, tail
// +0x90, direction +0xa0, to-model +0xb0, side +0xc0, corners +0xd0, texture coordinates +0x100.
int32_t Game_DrawBeam_C06929(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x160u);
    w214::save(frame, 0x128u, w114::kS1);
    w214::save(frame, 0x130u, w114::kS2);
    w214::save(frame, 0x120u, w114::kS0);
    w214::save(frame, 0x138u, w114::kRa);
    w214::saveF(frame, 0x150u, 22u);
    w214::saveF(frame, 0x148u, 21u);
    w214::saveF(frame, 0x140u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t s1 = self.addr + 0x60u;
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214))) == 0u)
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
        w214::stateBlock(0u, 0u, 0u, 0u);
        t35vu::makeIdentity(sp);
        AxlAddMatrix(1u, gptr<float>(sp));
        const float small = w214::fb(0x3a83126eu);
        (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_ClearFlag(2);
        Axl_SetFlag(4);
        Axl_BeginPrimitive_C04761(2u);
        const float level = w214::fb(0x43000000u);
        Axl_SetVec4(level, level, level, level);
        const float x0 = load<float>(s1 + 4u);
        const float z0 = load<float>(s1 + 0xcu);
        (void)Axl_AddChunkPoint_C04765(x0 * small, 0.0f, z0 * small);
        const float x1 = load<float>(s1 + 0x10u);
        const float z1 = load<float>(s1 + 0x18u);
        (void)Axl_AddChunkPoint_C04765(x1 * small, 0.0f, z1 * small);
        (void)Axl_CountAndFlush_C04764();
        return 1;
    }
    (void)Gs_SetAlphaPreset(0u, 1u);
    w214::stateBlock(0u, 0u, 0u, 1u);
    const uint32_t unit = sp + 0x40u;
    t35vu::makeIdentity(unit);
    AxlAddMatrix(1u, gptr<float>(unit));
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
    w214::flags();

    const uint32_t head = sp + 0x80u, tail = sp + 0x90u, direction = sp + 0xa0u, toModel = sp + 0xb0u,
                   side = sp + 0xc0u;
    {
        float to[3], from[3];
        for (uint32_t k = 0; k < 3u; ++k)
        {
            to[k] = load<float>(s1 + 0x10u + 4u * k);
            w214::put(head + 4u * k, to[k]);
        }
        for (uint32_t k = 0; k < 3u; ++k)
            from[k] = load<float>(s1 + 4u + 4u * k);
        w214::putWord(direction + 0xcu, 0u);
        for (uint32_t k = 0; k < 3u; ++k)
        {
            const float d = to[k] - from[k];
            w214::put(direction + 4u * k, d);
            w214::put(tail + 4u * k, to[k] - d);
        }
    }
    {
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
        const uint32_t table = load<uint32_t>(system + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(game));
        const uint32_t model = load<uint32_t>(table + index * 4u);
        for (uint32_t k = 0; k < 3u; ++k)
        {
            if (k == 2u)
                w214::putWord(toModel + 0xcu, 0u);
            w214::put(toModel + 4u * k, load<float>(model + 4u * k) - load<float>(head + 4u * k));
        }
    }
    if (w214::fb(0x447a0000u) < length214t(toModel))
        return 1;
    {
        vu::Vec vf4 = vu::lqc2(direction);
        const vu::Vec vf5 = vu::lqc2(toModel);
        const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
        vf4 = vu::opmsub(vf4, acc, vf5, vf4);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::setAcc(acc);
        vu::sqc2(side, vf4);
    }
    {
        const float length = length214t(side);
        if (!(length == 0.0f))
            scale214t(side, side, w214::divS(1.0f, length));
    }
    const uint32_t corners = sp + 0xd0u;
    {
        float n[3], p[3], q[3];
        for (uint32_t k = 0; k < 3u; ++k)
        {
            n[k] = load<float>(side + 4u * k);
            p[k] = load<float>(head + 4u * k);
            q[k] = load<float>(tail + 4u * k);
        }
        for (uint32_t k = 0; k < 3u; ++k)
        {
            w214::put(corners + 4u * k, p[k] + n[k]);
            w214::put(corners + 0xcu + 4u * k, p[k] - n[k]);
            w214::put(corners + 0x18u + 4u * k, q[k] + n[k]);
            w214::put(corners + 0x24u + 4u * k, q[k] - n[k]);
        }
    }
    const uint32_t uv = sp + 0x100u;
    w214::copy32(uv, kData_Table_BeamUv_C06929_t214);
    const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
    const uint32_t texture = load<uint32_t>(load<uint32_t>(game + 0x584u) + 8u);
    (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);

    float r = 0.0f, g = 0.0f, b = 0.0f;
    switch (load<uint32_t>(load<uint32_t>(s1 + 0x2cu) + 0x16cu))
    {
    case 1u:
        r = 128.0f, g = 78.5f, b = 42.5f;
        break;
    case 2u:
        r = 61.0f, g = 117.0f, b = 75.0f;
        break;
    case 3u:
        r = 53.5f, g = 96.0f, b = 100.5f;
        break;
    case 4u:
        r = 35.5f, g = 59.0f, b = 128.0f;
        break;
    case 5u:
        r = 117.5f, g = 62.5f, b = 76.5f;
        break;
    default:
        break;
    }
    Axl_BeginPrimitive_C04761(0x13u);
    for (int32_t i = 0; i < 4; ++i)
    {
        const uint32_t t = uv + 8u * static_cast<uint32_t>(i);
        Axl_SetVec2Slot(load<float>(t), load<float>(t + 4u), 0u);
        Axl_SetVec4(r, g, b, i < 2 ? w214::fb(0x43000000u) : 0.0f);
        const uint32_t v = corners + 0xcu * static_cast<uint32_t>(i);
        (void)Axl_AddChunkPoint_C04765(load<float>(v), load<float>(v + 4u), load<float>(v + 8u));
    }
    (void)Axl_CountAndFlush_C04764();
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
GA2_END_DISC_NS
#endif
