// t217: three draws of a textured 20 x 20 quad at an object's position, turned by the view matrix of the current screen.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t217.h"
#include "ga2/vu0.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    namespace vu = ::ga2::vu0;
    using vu::Vec;
    using vu::XYZW;

    uint64_t sxq217(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // lqc2 vf4..vf7 (matrix), lqc2 vf8 (vector), vmulax / vmadday / vmaddaz / vmaddw, sqc2 vf9 back over the vector
    void transform217(uint32_t matrix, uint32_t vector)
    {
        const Vec vf4 = vu::lqc2(matrix + 0x00u);
        const Vec vf5 = vu::lqc2(matrix + 0x10u);
        const Vec vf6 = vu::lqc2(matrix + 0x20u);
        const Vec vf7 = vu::lqc2(matrix + 0x30u);
        const Vec vf8 = vu::lqc2(vector);
        Vec acc = vu::acc();
        acc = vu::mula<XYZW>(acc, vf4, vu::bc<vu::x>(vf8));
        acc = vu::madda<XYZW>(acc, vf5, vu::bc<vu::y>(vf8));
        acc = vu::madda<XYZW>(acc, vf6, vu::bc<vu::z>(vf8));
        const Vec vf9 = vu::madd<XYZW>(vu::reg(9), acc, vf7, vu::bc<vu::w>(vf8));
        vu::sqc2(vector, vf9);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::set(8, vf8);
        vu::set(9, vf9);
        vu::setAcc(acc);
    }

    // the identity as vsub / vadd.w / vmr32 build it
    void identity217(uint32_t at)
    {
        for (uint32_t row = 0; row < 4u; ++row)
            for (uint32_t column = 0; column < 4u; ++column)
                store<float>(at + row * 0x10u + column * 4u, row == column ? 1.0f : 0.0f);
    }

    // position: the object's +0x60 + `source` pointer; `whole` copies its quadword (w included), else xyz with w = 1
    int32_t drawQuad217(uint32_t object, uint32_t source, bool whole, uint32_t uvTable)
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kScreen = 0x4f0u, kTexture = 0x6f8u;
#else
        constexpr uint32_t kScreen = 0x450u, kTexture = 0x634u;
#endif
        ::ga2::GuestFrame frame(0x130u);
        const uint32_t sp = frame.addr();
        w114::save(frame, 0xf0u, w114::kS0);
        w114::save(frame, 0x100u, w114::kS2);
        w114::save(frame, 0xf8u, w114::kS1);
        w114::save(frame, 0x108u, w114::kS3);
        w114::save(frame, 0x110u, w114::kRa);
        if (!whole)
            store<float>(sp + 0x128u, ::ga2::g_env.ctx->f[22]);
        store<float>(sp + 0x120u, ::ga2::g_env.ctx->f[21]);
        store<float>(sp + 0x118u, ::ga2::g_env.ctx->f[20]);

        const uint32_t game = kData_Word_QuadGame_t217;
        if (load<uint32_t>(load<uint32_t>(game) + kScreen) == 0u)
            return 1;
        const uint32_t part = object + 0x60u;
        if (load<uint32_t>(load<uint32_t>(part + source) + 0x50u) != 0u)
            return 1;

        (void)Gs_SetAlphaPreset(0u, 1u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        identity217(sp);
        AxlAddMatrix(1u, gptr<float>{sp});
        (void)Axl_SetRenderParam7_C04746(sxq217(load<uint32_t>(kData_Word_QuadDrawParam_t217)));
        Axl_SetFlag(1);
        Axl_ClearFlag(3);
        Axl_ClearFlag(5);
        Axl_ClearFlag(6);
        Axl_ClearFlag(7);
        Axl_ClearFlag(8);
        Axl_SetFlag(2);
        Axl_SetFlag(4);

        const uint32_t position = sp + 0x40u;
        const uint32_t vector = load<uint32_t>(part + source);
        const uint32_t screenObject = load<uint32_t>(game);
        if (whole)
            ::ga2::store128(position, ::ga2::load128(vector));
        const uint32_t table = load<uint32_t>(kData_Word_QuadViews_t217);
        if (!whole)
            store<uint32_t>(position, load<uint32_t>(vector));
        const uint32_t screen = load<uint32_t>(screenObject + kScreen);
        if (!whole)
            store<uint32_t>(position + 4u, load<uint32_t>(vector + 4u));
        const uint32_t slot = load<uint32_t>(table + 0xcu) + (screen << 2);
        uint32_t view;
        if (!whole)
        {
            const uint32_t third = load<uint32_t>(vector + 8u);
            view = load<uint32_t>(slot) + 0x20u;
            store<uint32_t>(position + 8u, third);
            store<float>(position + 0xcu, 1.0f);
        }
        else
            view = load<uint32_t>(slot) + 0x20u;
        transform217(view, position);
        AxlAddMatrix(0u, gptr<float>{sp});

        const uint32_t item = load<uint32_t>(part + 0x50u);
        const uint32_t gameNow = load<uint32_t>(game);
        const float fade = load<float>(item + 0x228u);
        const uint32_t textures = load<uint32_t>(gameNow + kTexture);
        const uint32_t texture = load<uint32_t>(textures + 0x20u);
        const float alpha = fade * 128.0f;
        (void)Axl_SetRasterTextureState_C04711(sxq217(texture), 0);

        const uint32_t corners = sp + 0x50u;
        const float corner[4][2]{{-10.0f, -10.0f}, {10.0f, -10.0f}, {-10.0f, 10.0f}, {10.0f, 10.0f}};
        for (uint32_t i = 0; i < 4u; ++i)
        {
            store<float>(corners + 0x10u * i, corner[i][0]);
            store<float>(corners + 0x10u * i + 4u, corner[i][1]);
            store<float>(corners + 0x10u * i + 8u, 0.0f);
            store<float>(corners + 0x10u * i + 0xcu, 1.0f);
        }
        const uint32_t move = sp + 0x90u;
        identity217(move);
        sceVu0TransMatrix(gptr<float>{move}, gptr<float>{move}, gptr<float>{position});
        for (uint32_t i = 0; i < 4u; ++i)
            transform217(move, corners + 0x10u * i);

        const uint32_t uv = sp + 0xd0u;
        for (uint32_t i = 0; i < 4u; ++i)
            store<uint64_t>(uv + 8u * i, load<uint64_t>(uvTable + 8u * i));
        Axl_BeginPrimitive_C04761(0x13u);
        Axl_SetVec4(128.0f, 128.0f, 128.0f, alpha);
        for (uint32_t i = 0; i < 4u; ++i)
        {
            const float u = load<float>(uv + 8u * i);
            const float v = load<float>(uv + 8u * i + 4u);
            Axl_SetVec2Slot(u, v, 0u);
            const float x = load<float>(corners + 0x10u * i);
            const float y = load<float>(corners + 0x10u * i + 4u);
            const float z = load<float>(corners + 0x10u * i + 8u);
            (void)Axl_AddChunkPoint_C04765(x, y, z);
        }
        (void)Axl_CountAndFlush_C04764();
        AxlAddMatrix(0u, gptr<float>{view});
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
        return 1;
    }
}

// orig mugen-1 0x001d10c8, eigou-1 0x001d8828, eigou-2 0x001d1c60; cluster C03087 (no zettai, mugen-2)
// Draws the quad at the point whose pointer is at +0xb4 (alpha: 128 times the float +0x228 of the object at +0xb0).
// Always returns 1; nothing is drawn while the screen index is 0 or the word +0x50 of the point is set.
// Frame 0x130: matrix +0, position +0x40, corners +0x50, move matrix +0x90, uv +0xd0.
int32_t Game_DrawPointQuadB4_C03087(gptr<void> self)
{
    return drawQuad217(self.addr, 0x54u, false, kData_Arr_QuadUvB4_t217);
}

// orig mugen-1 0x001dd540, eigou-1 0x001e4f28, eigou-2 0x001de0d8; cluster C03157 (no zettai, mugen-2)
// The same with the point at +0xbc and its own texture coordinates.
int32_t Game_DrawPointQuadBC_C03157(gptr<void> self)
{
    return drawQuad217(self.addr, 0x5cu, false, kData_Arr_QuadUvBC_t217);
}

// orig mugen-1 0x001dfaf8, eigou-1 0x001e7610, eigou-2 0x001e0690; cluster C03175 (no zettai, mugen-2)
// The same with the point at +0xb8, copied as a whole quadword (its w is used); its frame has no f22.
int32_t Game_DrawPointQuadB8_C03175(gptr<void> self)
{
    return drawQuad217(self.addr, 0x58u, true, kData_Arr_QuadUvB8_t217);
}
GA2_END_DISC_NS
#endif
