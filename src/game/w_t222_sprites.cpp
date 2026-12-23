// t222: the two draws of an effect's sprite list (C02985 sizes every sprite, C02984 has one size for the list).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t222.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
    uint64_t sx222s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // vsub vf4 = vf0 - vf0; vadd.w vf4 += vf0; three vmr32: the identity matrix at `to`
    void identity222(uint32_t to)
    {
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = _mm_shuffle_ps(vf4, vf4, _MM_SHUFFLE(0, 3, 2, 1));
        const vu::Vec vf6 = _mm_shuffle_ps(vf5, vf5, _MM_SHUFFLE(0, 3, 2, 1));
        const vu::Vec vf7 = _mm_shuffle_ps(vf6, vf6, _MM_SHUFFLE(0, 3, 2, 1));
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
        vu::sqc2(to + 0x30u, vf4);
        vu::sqc2(to + 0x20u, vf5);
        vu::sqc2(to + 0x10u, vf6);
        vu::sqc2(to, vf7);
    }

    // the plug-in object's two parameterless methods (vtable-less table of function words)
    void callObject222(uint32_t slot)
    {
        ::ga2::call<void()>(load<uint32_t>(Axl_GetObjectPtr().addr + slot));
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kImages222 = 0x584u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kImages222 = 0x6f8u, kViewOn222 = 0x4f0u;
#else
    constexpr uint32_t kImages222 = 0x634u, kViewOn222 = 0x450u;
#endif
}

// orig zettai 0x001c0890, mugen-1 0x001c4eb8, mugen-2 0x001c2330, eigou-1 0x001cc458, eigou-2 0x001c5a50; cluster C02985
// Draws the sprite list of the block at self+0x60 (+4 parameter block, +0xc list head, +0x18 mode; a mode of 2 draws
// nothing). Nodes: position +0..+8, alpha factor +0x44, scale +0x48, +0x30..+0x3c the sprite's other values, next +0x74.
// Returns 1. Frame 0xa0: the transform block at +0, the matrix at +0x30, s0 +0x70, s1 +0x78, s2 +0x80, ra +0x88,
// f20 +0x90.
int32_t Game_DrawSpriteList_C02985(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xa0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x80u, w114::kS2);
    w114::save(frame, 0x78u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS0);
    w114::save(frame, 0x88u, w114::kRa);
    store<float>(sp + 0x90u, ::ga2::g_env.ctx->f[20]);
    const uint32_t block = self.addr + 0x60u;
    const uint32_t gameWord = kData_Ptr_Game_t222;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (Game_GetWord448(gptr<void>(load<uint32_t>(gameWord))) == 0u)
        return 1;
#else
    if (load<uint32_t>(load<uint32_t>(gameWord) + kViewOn222) == 0u)
        return 1;
#endif
    if (load<uint32_t>(block + 0x18u) == 2u)
        return 1;
    uint32_t node = load<uint32_t>(block + 0xcu);
    if (node == 0u)
        return 1;

    AxlPlgSetPlugInID(0x1000u);
    callObject222(0x1cu);
    callObject222(0x30u);

    uint32_t params = load<uint32_t>(block + 4u);
    store<float>(sp, load<float>(params + 0x14u));
    store<uint32_t>(sp + 0x24u, 0x80u);
    store<uint32_t>(sp + 0x18u, 0x80u);
    store<float>(sp + 4u, load<float>(params + 0x18u));
    store<uint32_t>(sp + 0x1cu, 0x80u);
    store<float>(sp + 0x14u, 1.0f);
    store<float>(sp + 0xcu, 1.0f);
    store<uint32_t>(sp + 0x20u, 0x80u);
    store<uint32_t>(sp + 8u, 0u);
    store<uint32_t>(sp + 0x10u, 0u);
    identity222(sp + 0x30u);
    const float full = 128.0f;
    AxlAddMatrix(1u, gptr<float>(sp + 0x30u));
    (void)Axl_SetRenderParam8_C04748(kData_Obj_SpriteParam_t222);
    {
        const uint32_t game = load<uint32_t>(gameWord);
        params = load<uint32_t>(block + 4u);
        const uint32_t entry = load<uint32_t>(game + kImages222) + (load<uint32_t>(params + 0x10u) << 2u);
        (void)Axl_SetRasterTextureState_C04711(sx222s(load<uint32_t>(entry)), 0);
    }
    Axl_SetFlag(1);
    Axl_SetFlag(2);
    Axl_ClearFlag(3);
    Axl_SetFlag(4);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    (void)Gs_SetAlphaPreset(0u, load<uint32_t>(load<uint32_t>(block + 4u) + 0x1cu));
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);

    do
    {
        params = load<uint32_t>(block + 4u);
        {
            const float scale = load<float>(node + 0x48u);
            store<float>(sp, load<float>(params + 0x14u) * scale);
            const float second = load<float>(params + 0x18u);
            const float height = second * load<float>(node + 0x48u);
            store<float>(sp + 4u, height);
        }
        (void)Axl_SubmitTransformPacket_C04555(sp);
        Axl_BeginObjectPacket_C04556();
        const float alpha = load<float>(node + 0x44u);
        const float x = load<float>(node);
        const float y = load<float>(node + 4u);
        const float z = load<float>(node + 8u);
        const float u0 = load<float>(node + 0x30u);
        const float v0 = load<float>(node + 0x38u);
        const uint32_t word = static_cast<uint32_t>(::ga2::cvtWS(alpha * full));
        const float u1 = load<float>(node + 0x34u);
        const float v1 = load<float>(node + 0x3cu);
        Axl_AddBatchSprite_C04553(word, x, y, z, u0, v0, u1, v1);
        Axl_CloseSpriteBatch_C04551();
        node = load<uint32_t>(node + 0x74u);
    } while (node != 0u);

    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    return 1;
}
// orig zettai 0x001c0670, mugen-1 0x001c4c98, mugen-2 0x001c2110, eigou-1 0x001cc238, eigou-2 0x001c5830; cluster C02984
// The same list as C02985, but the transform block is sent once with the parameters' size and all sprites go into one batch.
// Returns 1. Same frame.
int32_t Game_DrawSpriteBatch_C02984(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xa0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x80u, w114::kS2);
    w114::save(frame, 0x78u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS0);
    w114::save(frame, 0x88u, w114::kRa);
    store<float>(sp + 0x90u, ::ga2::g_env.ctx->f[20]);
    const uint32_t block = self.addr + 0x60u;
    const uint32_t gameWord = kData_Ptr_Game_t222;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    if (Game_GetWord448(gptr<void>(load<uint32_t>(gameWord))) == 0u)
        return 1;
#else
    if (load<uint32_t>(load<uint32_t>(gameWord) + kViewOn222) == 0u)
        return 1;
#endif
    if (load<uint32_t>(block + 0x18u) == 2u)
        return 1;
    uint32_t node = load<uint32_t>(block + 0xcu);
    if (node == 0u)
        return 1;

    AxlPlgSetPlugInID(0x1000u);
    callObject222(0x1cu);
    callObject222(0x30u);

    uint32_t params = load<uint32_t>(block + 4u);
    store<float>(sp, load<float>(params + 0x14u));
    store<uint32_t>(sp + 0x24u, 0x80u);
    store<uint32_t>(sp + 0x18u, 0x80u);
    store<float>(sp + 4u, load<float>(params + 0x18u));
    store<uint32_t>(sp + 0x1cu, 0x80u);
    store<float>(sp + 0x14u, 1.0f);
    store<float>(sp + 0xcu, 1.0f);
    store<uint32_t>(sp + 0x20u, 0x80u);
    store<uint32_t>(sp + 8u, 0u);
    store<uint32_t>(sp + 0x10u, 0u);
    (void)Axl_SubmitTransformPacket_C04555(sp);
    identity222(sp + 0x30u);
    const float full = 128.0f;
    AxlAddMatrix(1u, gptr<float>(sp + 0x30u));
    (void)Axl_SetRenderParam8_C04748(kData_Obj_SpriteParam_t222);
    {
        const uint32_t game = load<uint32_t>(gameWord);
        params = load<uint32_t>(block + 4u);
        const uint32_t entry = load<uint32_t>(game + kImages222) + (load<uint32_t>(params + 0x10u) << 2u);
        (void)Axl_SetRasterTextureState_C04711(sx222s(load<uint32_t>(entry)), 0);
    }
    Axl_SetFlag(1);
    Axl_SetFlag(2);
    Axl_ClearFlag(3);
    Axl_SetFlag(4);
    Axl_ClearFlag(5);
    Axl_ClearFlag(6);
    Axl_ClearFlag(7);
    Axl_ClearFlag(8);
    (void)Gs_SetAlphaPreset(0u, load<uint32_t>(load<uint32_t>(block + 4u) + 0x1cu));
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);

    Axl_BeginObjectPacket_C04556();
    do
    {
        const float alpha = load<float>(node + 0x44u);
        const float x = load<float>(node);
        const float y = load<float>(node + 4u);
        const float z = load<float>(node + 8u);
        const float u0 = load<float>(node + 0x30u);
        const float v0 = load<float>(node + 0x38u);
        const uint32_t word = static_cast<uint32_t>(::ga2::cvtWS(alpha * full));
        const float u1 = load<float>(node + 0x34u);
        const float v1 = load<float>(node + 0x3cu);
        Axl_AddBatchSprite_C04553(word, x, y, z, u0, v0, u1, v1);
        node = load<uint32_t>(node + 0x74u);
    } while (node != 0u);
    Axl_CloseSpriteBatch_C04551();

    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    (void)Gs_SetAlphaPreset(0u, 0u);
    return 1;
}
GA2_END_DISC_NS
