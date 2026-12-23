// t214: the fading beam of an effect. Names are descriptive.
#include "game/w_t214_common.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

    // lqc2 vf4; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q; cfc2 $t9, Q: the length of the quadword at `address`
    float length214f(uint32_t address)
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

    // `value` while `age` is above the life less 0.1, scaled by the part of the fade that is left; below 0.1 of age scaled
    // by age / 0.1
    float fade214f(float value, float life, float age)
    {
        const float span = w214::fb(0x3dccccccu);
        const float start = life - span;
        if (start < age)
            return value * w214::divS(age - start, span);
        if (age < span)
            return value * w214::divS(age, span);
        return value;
    }
}

// orig zettai 0x001c5c38, mugen-1 0x001ca2e8, mugen-2 0x001c76d8, eigou-1 0x001d1948, eigou-2 0x001cae80; cluster C03033
// descriptive name: the beam of an effect, faded at its start and end (age self+0x84, life +0x10 of the record at
// *(self+0x64)+8). Without a current model: a blue-green line in the ground plane from self+0x68 to self+0x74 (scaled by
// 0.001). With one: a textured strip between the two points, half width 5 (zettai, mugen-2) or half of the record's +0x1c
// (the others) towards the model, the frame mask 0 while it is drawn. Frame 0x160 (0x150 on mugen-1 and eigou): unit
// matrix +0 (line) or +0x40, direction +0x80, to-model +0x90 and +0xa0, side +0xb0, corners +0xc0, texture coordinates
// +0xf0.
int32_t Game_DrawFadingBeam_C03033(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::GuestFrame frame(0x160u);
    w214::save(frame, 0x110u, w114::kS0);
    w214::save(frame, 0x120u, w114::kS2);
    w214::save(frame, 0x128u, w114::kS3);
    w214::save(frame, 0x138u, w114::kS5);
    w214::save(frame, 0x118u, w114::kS1);
    w214::save(frame, 0x130u, w114::kS4);
    w214::save(frame, 0x140u, w114::kRa);
    w214::saveF(frame, 0x150u, 21u);
    w214::saveF(frame, 0x148u, 20u);
#else
    ::ga2::GuestFrame frame(0x150u);
    w214::save(frame, 0x110u, w114::kS0);
    w214::save(frame, 0x118u, w114::kS1);
    w214::save(frame, 0x120u, w114::kS2);
    w214::save(frame, 0x130u, w114::kS4);
    w214::save(frame, 0x128u, w114::kS3);
    w214::save(frame, 0x138u, w114::kRa);
    w214::saveF(frame, 0x148u, 21u);
    w214::saveF(frame, 0x140u, 20u);
#endif
    const uint32_t sp = frame.addr();
    const uint32_t s2 = self.addr + 0x60u;
    const uint32_t record = load<uint32_t>(s2 + 4u) + 8u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t current = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t214)));
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t current = load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + 0x4f0u);
#else
    const uint32_t current = load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + 0x450u);
#endif
    if (current == 0u)
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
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
        Axl_SetFlag(4);
        const float life = load<float>(record + 0x10u);
        const float age = load<float>(s2 + 0x24u);
        const float alpha = fade214f(255.0f, life, age);
        Axl_BeginPrimitive_C04761(2u);
        Axl_SetVec4(0.0f, alpha * 0.5f, alpha, alpha);
        const float small = w214::fb(0x3a83126eu);
        const float x0 = load<float>(s2 + 8u);
        const float z0 = load<float>(s2 + 0x10u);
        (void)Axl_AddChunkPoint_C04765(x0 * small, 0.0f, z0 * small);
        const float x1 = load<float>(s2 + 0x14u);
        const float z1 = load<float>(s2 + 0x1cu);
        (void)Axl_AddChunkPoint_C04765(x1 * small, 0.0f, z1 * small);
        (void)Axl_CountAndFlush_C04764();
    }
    else
    {
        (void)Gs_SetAlphaPreset(0u, 1u);
        w214::stateBlock(0u, 0u, 0u, 1u);
        const uint32_t unit = sp + 0x40u;
        t35vu::makeIdentity(unit);
        AxlAddMatrix(1u, gptr<float>(unit));
        (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
        w214::flags();

        const uint32_t direction = sp + 0x80u, toTail = sp + 0x90u, toHead = sp + 0xa0u, side = sp + 0xb0u;
        for (uint32_t k = 0; k < 3u; ++k)
        {
            const float to = load<float>(s2 + 0x14u + 4u * k);
            const float from = load<float>(s2 + 8u + 4u * k);
            if (k == 2u)
                w214::putWord(direction + 0xcu, 0u);
            w214::put(direction + 4u * k, to - from);
        }
        (void)length214f(direction);
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
            const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
            const uint32_t table = load<uint32_t>(system + 0xcu);
            const uint32_t index = Game_GetWord448(gptr<void>(game));
#else
            const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
            const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
#if GA2_DISC_IS(EIGOU_1)
            const uint32_t index = load<uint32_t>(game + 0x4f0u);
#else
            const uint32_t index = load<uint32_t>(game + 0x450u);
#endif
            const uint32_t table = load<uint32_t>(system + 0xcu);
#endif
            const uint32_t model = load<uint32_t>(table + index * 4u);
            for (uint32_t k = 0; k < 3u; ++k)
            {
                const float m = load<float>(model + 4u * k);
                const float from = load<float>(s2 + 8u + 4u * k);
                if (k == 2u)
                    w214::put(toTail + 0xcu, 1.0f);
                w214::put(toTail + 4u * k, m - from);
            }
            for (uint32_t k = 0; k < 3u; ++k)
            {
                const float m = load<float>(model + 4u * k);
                const float to = load<float>(s2 + 0x14u + 4u * k);
                if (k == 2u)
                    w214::put(toHead + 0xcu, 1.0f);
                w214::put(toHead + 4u * k, m - to);
            }
        }
        {
            vu::Vec vf4 = vu::lqc2(direction);
            const vu::Vec vf5 = vu::lqc2(toTail);
            const vu::Vec acc = vu::opmula(vu::acc(), vf4, vf5);
            vf4 = vu::opmsub(vf4, acc, vf5, vf4);
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::setAcc(acc);
            vu::sqc2(side, vf4);
        }
        const float length = length214f(side);
        const float life = load<float>(record + 0x10u);
        const float age = load<float>(s2 + 0x24u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const float width = fade214f(10.0f, life, age);
#else
        const float width = fade214f(load<float>(record + 0x1cu), life, age);
#endif
        if (!(length == 0.0f))
        {
            const float factor = w214::divS(width * 0.5f, length);
            vu::Vec vf4 = vu::lqc2(side);
            const vu::Vec vf5 = t35vu::mfc1Qmtc2(25u, factor);
            vf4 = vu::mul<vu::XYZ>(vf4, vf4, vu::bc<vu::x>(vf5));
            vu::set(4, vf4);
            vu::set(5, vf5);
            vu::sqc2(side, vf4);
        }
        const uint32_t corners = sp + 0xc0u;
        {
            float a[3], b[3], n[3];
            for (uint32_t k = 0; k < 3u; ++k)
            {
                a[k] = load<float>(s2 + 8u + 4u * k);
                n[k] = load<float>(side + 4u * k);
                b[k] = load<float>(s2 + 0x14u + 4u * k);
            }
            for (uint32_t k = 0; k < 3u; ++k)
            {
                w214::put(corners + 4u * k, a[k] + n[k]);
                w214::put(corners + 0xcu + 4u * k, a[k] - n[k]);
                w214::put(corners + 0x18u + 4u * k, b[k] + n[k]);
                w214::put(corners + 0x24u + 4u * k, b[k] - n[k]);
            }
        }
        const uint32_t uv = sp + 0xf0u;
        w214::copy32(uv, kData_Table_BeamUv_C03033_t214);
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t texture = load<uint32_t>(load<uint32_t>(game + 0x584u) + 0x30u);
#elif GA2_DISC_IS(EIGOU_1)
        const uint32_t texture = load<uint32_t>(load<uint32_t>(game + 0x6f8u) + 0x1cu);
#else
        const uint32_t texture = load<uint32_t>(load<uint32_t>(game + 0x634u) + 0x1cu);
#endif
        (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);
        (void)Gs_SetFrameMask(0u, 0u);
        Axl_BeginPrimitive_C04761(0x13u);
        for (int32_t i = 0; i < 4; ++i)
        {
            const uint32_t t = uv + 8u * static_cast<uint32_t>(i);
            Axl_SetVec2Slot(load<float>(t), load<float>(t + 4u), 0u);
            Axl_SetVec4(255.0f, 255.0f, 255.0f, i < 2 ? 80.0f : 0.0f);
            const uint32_t v = corners + 0xcu * static_cast<uint32_t>(i);
            (void)Axl_AddChunkPoint_C04765(load<float>(v), load<float>(v + 4u), load<float>(v + 8u));
        }
        (void)Axl_CountAndFlush_C04764();
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
        (void)Gs_SetFrameMask(0u, load<uint32_t>(load<uint32_t>(system + 4u) + 0x40u));
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
GA2_END_DISC_NS
