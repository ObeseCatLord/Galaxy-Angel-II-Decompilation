// t214: effects of the discs that keep the model index in the game object (mugen-1, eigou-1, eigou-2). Names are
// descriptive.
#include "game/w_t214_common.h"

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kIndex214e = 0x4f0u, kTextureOwner214e = 0x6f8u;
#else
    constexpr uint32_t kIndex214e = 0x450u, kTextureOwner214e = 0x634u;
#endif

    uint32_t model214e() { return load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + kIndex214e); }

    // the model of the current index in the model system's table
    uint32_t modelObject214e()
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
        const uint32_t index = load<uint32_t>(game + kIndex214e);
        return load<uint32_t>(load<uint32_t>(system + 0xcu) + index * 4u);
    }

    void stateEnd214e()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }

    // lqc2 vf4; vmul.xyz; vaddy.x; vaddz.x; vsqrt Q; cfc2 $t9, Q; mtc1: the length of the quadword at `address`
    float length214e(uint32_t address)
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
}

// orig mugen-1 0x001a4b00, eigou-1 0x001aa090, eigou-2 0x001a5688; cluster C02399
// descriptive name: fades out the set at self+0x64 by its remaining time. Nothing while self+0xb0 is above 0, nor without a
// model while self+0xbc is 0. When the model (self+0xc0) changed, rebuilds the set's matrix from self+0x68 (kept at
// self+0x70, its position from (self+0x6c)+0x190 at self+0xa0) and runs its animation update; without a model the set is
// scaled by 0.001 instead. Each atomic is drawn with its colour alpha multiplied by self+0xb8 / self+0xb4 (when smaller),
// the alpha preset 1 for material id 20000..29999 group 2 and the frame mask cleared for ids ending in 1000. Frame 0x80:
// a matrix at +0.
int32_t Game_DrawFadingSet_C02399(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x80u);
    w214::save(frame, 0x40u, w114::kS0);
    w214::save(frame, 0x48u, w114::kS1);
    w214::save(frame, 0x50u, w114::kS2);
    w214::save(frame, 0x58u, w114::kS3);
    w214::save(frame, 0x60u, w114::kRa);
    w214::saveF(frame, 0x70u, 21u);
    w214::saveF(frame, 0x68u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t a1 = self.addr;
    const uint32_t s0 = a1 + 0x60u;
    if (load<uint32_t>(s0 + 0x5cu) == 0u && model214e() == 0u)
        return 1;
    if (0.0f < load<float>(s0 + 0x50u))
        return 1;

    const uint32_t previous = load<uint32_t>(a1 + 0xc0u);
    if (previous != model214e())
    {
        t35vu::makeIdentity(load<uint32_t>(s0 + 4u) + 0x10u);
        const uint32_t source = load<uint32_t>(s0 + 8u);
        const uint32_t kept = a1 + 0x70u;
        if (source != 0u)
            w214::copyQuads(kept, source);
        const uint32_t owner = load<uint32_t>(s0 + 0xcu);
        if (owner != 0u)
            ::ga2::store128(a1 + 0xa0u, ::ga2::load128(owner + 0x190u));
        const uint32_t current = model214e();
        store<uint32_t>(s0 + 0x60u, current);
        uint32_t set;
        if (current == 0u)
        {
            const float small = w214::fb(0x3a83126eu);
            set = load<uint32_t>(s0 + 4u);
            store<float>(set + 0x38u, small);
            store<float>(set + 0x10u, small);
            store<float>(set + 0x24u, small);
            w214::copyQuads(sp, kept);
            vu::sqc2(sp + 0x30u, vu::reg(0));
            const uint32_t matrix = load<uint32_t>(s0 + 4u) + 0x10u;
            w214::put(sp + 0x3cu, 1.0f);
            t35vu::multiplyRows(matrix, sp, matrix, 4u);
            const uint32_t row = load<uint32_t>(s0 + 4u) + 0x40u;
            ::ga2::store128(row, ::ga2::load128(a1 + 0xa0u));
            set = load<uint32_t>(s0 + 4u);
            const float x = load<float>(set + 0x40u);
            const float z = load<float>(set + 0x48u);
            const float scaledX = x * small;
            store<uint32_t>(set + 0x44u, 0u);
            const float scaledZ = z * small;
            store<float>(set + 0x40u, scaledX);
            store<float>(set + 0x48u, scaledZ);
        }
        else
        {
            w214::copyQuads(load<uint32_t>(s0 + 4u) + 0x10u, kept);
            set = load<uint32_t>(s0 + 4u);
        }
        EffectModelAnimUpdate(gptr<void>(set), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s0 + 4u)));
    }
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    float ratio = 1.0f;
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
    Axl_SetFlag(4);
    w214::updateClump(load<uint32_t>(s0 + 4u));
    const uint32_t set = load<uint32_t>(s0 + 4u);
    const float total = load<float>(s0 + 0x54u);
    const float left = load<float>(s0 + 0x58u);
    const uint32_t clump = load<uint32_t>(set);
    uint32_t node = load<uint32_t>(set + 8u);
    const int32_t count = load<int32_t>(clump + 0x1cu);
    if (left < total)
        ratio = w214::divS(left, total);
    if (count > 0)
    {
        int32_t remaining = count;
        do
        {
            const uint32_t atomic = load<uint32_t>(node);
            const uint32_t material = load<uint32_t>(atomic + 0x10u);
            --remaining;
            const int32_t id = load<int32_t>(material + 4u);
            const uint32_t group = static_cast<uint32_t>(id / 10000) * 10000u;
            const uint32_t mask = id % 10000 == 1000 ? 0u : 0xff000000u;
            (void)Gs_SetAlphaPreset(0u, group == 20000u ? 1u : 0u);
            (void)Gs_SetFrameMask(0u, mask);
            const uint32_t colour = Axl_AddrOf_10(gptr<void>(load<uint32_t>(load<uint32_t>(node) + 0x14u))).addr;
            const uint32_t drawn = load<uint32_t>(node);
            const float alpha = load<float>(colour + 0xcu);
            store<float>(colour + 0xcu, alpha * ratio);
            (void)AxlAtomicRender(w214::sx(drawn));
            store<float>(colour + 0xcu, alpha);
            node = load<uint32_t>(node + 0x18u);
        } while (remaining != 0);
    }
    stateEnd214e();
    return 1;
}

// orig mugen-1 0x001de830, eigou-1 0x001e62d0, eigou-2 0x001df3c8; cluster C03163
// descriptive name: nothing while self+0x78 is 0. When the model (self+0x7c) changed, rebuilds the matrix of the set at
// self+0x64 from the model's matrix at +0x60 scaled by (Game_GetFloatByState16C of self+0x6c) / 224, its position from
// (self+0x6c)+0x190 (scaled by 0.001 without a model), runs its animation update; then draws its atomics with the frame
// mask 0. Frame 0x60: a matrix at +0.
int32_t Game_DrawSizedSet_C03163(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    w214::save(frame, 0x40u, w114::kS0);
    w214::save(frame, 0x48u, w114::kS1);
    w214::save(frame, 0x50u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s0 = self.addr + 0x60u;
    if (load<uint32_t>(s0 + 0x18u) == 0u)
        return 1;
    const float size = Game_GetFloatByState16C(gptr<void>(load<uint32_t>(s0 + 0xcu)));
    const float ratio = w214::divS(size, w214::fb(0x43600000u));
    const uint32_t previous = load<uint32_t>(self.addr + 0x7cu);
    if (previous != model214e())
    {
        t35vu::makeIdentity(load<uint32_t>(s0 + 4u) + 0x10u);
        const uint32_t current = model214e();
        store<uint32_t>(s0 + 0x1cu, current);
        const uint32_t model = modelObject214e();
        if (current == 0u)
        {
            const uint32_t set = load<uint32_t>(s0 + 4u);
            const uint32_t by = model + 0x60u;
            const float small = w214::fb(0x3a83126eu);
            const float d0 = load<float>(set + 0x10u);
            const uint32_t matrix = set + 0x10u;
            const float d1 = load<float>(set + 0x24u);
            const float d2 = load<float>(set + 0x38u);
            const uint32_t position = load<uint32_t>(s0 + 0xcu) + 0x190u;
            store<float>(set + 0x10u, d0 * small);
            store<float>(set + 0x24u, d1 * small);
            store<float>(set + 0x38u, d2 * small);
            const float x = load<float>(position);
            store<uint32_t>(set + 0x44u, 0u);
            store<float>(set + 0x40u, x * small);
            store<float>(set + 0x48u, load<float>(position + 8u) * small);
            t35vu::multiplyRows(by, matrix, matrix, 4u);
        }
        else
        {
            w214::copyQuads(load<uint32_t>(s0 + 4u) + 0x10u, model + 0x60u);
            t35vu::makeIdentity(sp);
            const float d0 = load<float>(sp);
            const float d1 = load<float>(sp + 0x14u);
            const float d2 = load<float>(sp + 0x28u);
            const uint32_t owner = load<uint32_t>(s0 + 0xcu);
            const uint32_t set = load<uint32_t>(s0 + 4u);
            const uint32_t position = owner + 0x190u;
            w214::put(sp, d0 * ratio);
            const uint32_t matrix = set + 0x10u;
            w214::put(sp + 0x14u, d1 * ratio);
            w214::put(sp + 0x28u, d2 * ratio);
            for (uint32_t k = 0; k < 3u; ++k)
                store<float>(set + 0x40u + 4u * k, load<float>(position + 4u * k));
            t35vu::multiplyRows(sp, matrix, matrix, 4u);
        }
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(s0 + 4u)), 0.0f);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(s0 + 4u)));
    }
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    (void)Gs_SetAlphaPreset(0u, 1u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 0u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(w214::sx(load<uint32_t>(kData_Ptr_RenderParam_t214)));
    Axl_SetFlag(4);
    w214::updateClump(load<uint32_t>(s0 + 4u));
    const uint32_t set = load<uint32_t>(s0 + 4u);
    const uint32_t clump = load<uint32_t>(set);
    uint32_t node = load<uint32_t>(set + 8u);
    const int32_t count = load<int32_t>(clump + 0x1cu);
    (void)Gs_SetFrameMask(0u, 0u);
    if (count > 0)
    {
        int32_t remaining = count;
        do
        {
            const uint32_t atomic = load<uint32_t>(node);
            --remaining;
            (void)AxlAtomicRender(w214::sx(atomic));
            node = load<uint32_t>(node + 0x18u);
        } while (remaining != 0);
    }
    (void)Gs_SetFrameMask(0u, 0xff000000u);
    stateEnd214e();
    return 1;
}

// orig mugen-1 0x00193580, eigou-1 0x00198c20, eigou-2 0x001940e0; cluster C02237
// descriptive name: the beam of an object. Without a model: a white line in the ground plane from self+0x64 to self+0x70
// (both scaled by 0.001). With one: two cross quads from self+0x70 back along (self+0x70 - self+0x64), half width =
// ((self+0x90)+0x38) / 2 towards the model, unless the model is farther than 1000 from the end; the colour comes from
// (self+0x90)+0x3c.., its alpha from +0x48 at the near end and +0x4c at the far end. Frame 0x160: unit matrix +0 (line) or
// +0x40, end +0x80, start +0x90, direction +0xa0, to-model +0xb0, side +0xc0, corners +0xd0, texture coordinates +0x100.
int32_t Game_DrawBeam_C02237(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x160u);
    w214::save(frame, 0x120u, w114::kS0);
    w214::save(frame, 0x138u, w114::kS3);
    w214::save(frame, 0x128u, w114::kS1);
    w214::save(frame, 0x130u, w114::kS2);
    w214::save(frame, 0x140u, w114::kRa);
    w214::saveF(frame, 0x150u, 21u);
    w214::saveF(frame, 0x148u, 20u);
    const uint32_t sp = frame.addr();
    const uint32_t s3 = self.addr + 0x60u;
    if (model214e() == 0u)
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
        const float x0 = load<float>(s3 + 4u);
        const float z0 = load<float>(s3 + 0xcu);
        (void)Axl_AddChunkPoint_C04765(x0 * small, 0.0f, z0 * small);
        const float x1 = load<float>(s3 + 0x10u);
        const float z1 = load<float>(s3 + 0x18u);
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

    const uint32_t end = sp + 0x80u, start = sp + 0x90u, direction = sp + 0xa0u, toModel = sp + 0xb0u, side = sp + 0xc0u;
    float width;
    {
        const uint32_t style = load<uint32_t>(s3 + 0x30u);
        const float ex = load<float>(s3 + 0x10u);
        width = load<float>(style + 0x38u);
        w214::put(end, ex);
        const float ey = load<float>(s3 + 0x14u);
        w214::put(end + 4u, ey);
        const float ez = load<float>(s3 + 0x18u);
        const uint32_t system = load<uint32_t>(kData_Ptr_ModelSystem_t214);
        const uint32_t index = load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t214) + kIndex214e);
        w214::put(end + 8u, ez);
        const float fx = load<float>(s3 + 4u);
        const uint32_t model = load<uint32_t>(load<uint32_t>(system + 0xcu) + index * 4u);
        const float dx = ex - fx;
        w214::put(direction, dx);
        const float nearX = ex - dx;
        const float fy = load<float>(s3 + 8u);
        const float dy = ey - fy;
        w214::put(direction + 4u, dy);
        const float nearY = ey - dy;
        const float fz = load<float>(s3 + 0xcu);
        w214::put(start, nearX);
        const float dz = ez - fz;
        w214::put(start + 4u, nearY);
        w214::putWord(direction + 0xcu, 0u);
        const float nearZ = ez - dz;
        w214::put(direction + 8u, dz);
        w214::put(start + 8u, nearZ);
        w214::put(toModel, load<float>(model) - ex);
        w214::put(toModel + 4u, load<float>(model + 4u) - ey);
        const float mz = load<float>(model + 8u);
        w214::putWord(toModel + 0xcu, 0u);
        w214::put(toModel + 8u, mz - ez);
    }
    if (w214::fb(0x447a0000u) < length214e(toModel))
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
    const float length = length214e(side);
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
    const uint32_t corners = sp + 0xd0u;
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
    const uint32_t uv = sp + 0x100u;
    w214::copy32(uv, kData_Table_BeamUv_C02237_t214);
    const uint32_t game = load<uint32_t>(kData_Ptr_ObjMgr_t214);
    const uint32_t texture = load<uint32_t>(load<uint32_t>(game + kTextureOwner214e) + 0x6cu);
    (void)Axl_SetRasterTextureState_C04711(w214::sx(texture), 0);
    Axl_BeginPrimitive_C04761(0x13u);
    for (int32_t i = 0; i < 4; ++i)
    {
        const uint32_t t = uv + 8u * static_cast<uint32_t>(i);
        Axl_SetVec2Slot(load<float>(t), load<float>(t + 4u), 0u);
        const uint32_t style = load<uint32_t>(s3 + 0x30u);
        const float r = load<float>(style + 0x3cu);
        const float g = load<float>(style + 0x40u);
        const float b = load<float>(style + 0x44u);
        const float a = load<float>(style + (i < 2 ? 0x48u : 0x4cu));
        Axl_SetVec4(r, g, b, a);
        const uint32_t v = corners + 0xcu * static_cast<uint32_t>(i);
        (void)Axl_AddChunkPoint_C04765(load<float>(v), load<float>(v + 4u), load<float>(v + 8u));
    }
    (void)Axl_CountAndFlush_C04764();
    stateEnd214e();
    return 1;
}
GA2_END_DISC_NS
#endif
