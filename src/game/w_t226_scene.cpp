// Wave t226, game: model and sprite drawing, the "now loading" scene destructor and a release function. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    inline uint64_t sx226(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The deleting destructor behind the object at `object`: halfword adjustment and function word at table+8, a1 = 3.
    void virtualDelete226(uint32_t object, uint32_t tableAt)
    {
        const uint32_t slot = load<uint32_t>(object + tableAt) + 8u;
        const uint32_t self = object + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
        ::ga2::call<void(uint32_t, uint32_t)>(load<uint32_t>(slot + 4u), self, 3u);
    }

    // The unsigned word as a float, the way the compiler converts it (halved and doubled when bit 31 is set).
    float unsignedToFloat226(uint32_t value)
    {
        if (static_cast<int32_t>(value) >= 0)
            return static_cast<float>(static_cast<int32_t>(value));
        const float half = static_cast<float>(static_cast<int32_t>((value >> 1) | (value & 1u)));
        return half + half;
    }

    // The part the two model draws share after their first state calls.
    void drawStates226()
    {
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(sx226(load<uint32_t>(kData_Ptr_RenderParam_t226)));
        Axl_SetFlag(4);
    }
    // EffectModelClumpUpdateFrame of the clump of the set at self+0x64, with the matrix at set+0x10.
    void updateSet226(uint32_t setWord)
    {
        const uint32_t set = load<uint32_t>(setWord);
        (void)EffectModelClumpUpdateFrame(sx226(load<uint32_t>(set)), gptr<float>(set + 0x10u));
    }
}

// orig zettai 0x0019dac0, mugen-1 0x001ab828, mugen-2 0x0019f560, eigou-1 0x001b0dc8, eigou-2 0x001ac3b0; cluster C02496
// Draws the atomics of the object's model set when the game object's flag word is set (C06822 on zettai and mugen-2,
// +0x450 / +0x4f0 read in line elsewhere); atomics whose object's word +4 is 20000 are drawn with alpha preset 1.
int32_t Game_DrawMarkedModelAtomics_C02496(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t setWord = self.addr + 0x64u;
    const uint32_t owner = load<uint32_t>(kData_Ptr_GameObject_t226);
#if GA2_FAMILY_IS(A)
    const uint32_t shown = Game_GetWord448(gptr<void>(owner));
#elif GA2_FAMILY_IS(B)
    const uint32_t shown = load<uint32_t>(owner + 0x450u);
#else
    const uint32_t shown = load<uint32_t>(owner + 0x4f0u);
#endif
    if (shown == 0u)
        return 1;
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    drawStates226();
    updateSet226(setWord);
    const uint32_t set = load<uint32_t>(setWord);
    int32_t count = static_cast<int32_t>(load<uint32_t>(load<uint32_t>(set) + 0x1cu));
    uint32_t node = load<uint32_t>(set + 8u);
    if (count > 0)
    {
        do
        {
            const uint32_t kind = load<uint32_t>(load<uint32_t>(load<uint32_t>(node) + 0x10u) + 4u);
            (void)Gs_SetAlphaPreset(0u, kind == 20000u ? 1u : 0u);
            (void)AxlAtomicRender(sx226(load<uint32_t>(node)));
            --count;
            node = load<uint32_t>(node + 0x18u);
        } while (count != 0);
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001e1ed8, eigou-1 0x001ebe18, eigou-2 0x001e2ab8; cluster C03203
// Draws every atomic of the object's model set, then loads back a copy of the register block (C04639, 0xc0 bytes) taken
// before the loop. Frame 0xe0: the copy at +0, s0 +0xc0, s1 +0xc8, ra +0xd0.
int32_t Game_DrawModelAtomicsRestoring_C03203(gptr<void> self)
{
    ::ga2::GuestFrame frame(0xe0u);
    w114::save(frame, 0xc0, w114::kS0);
    w114::save(frame, 0xc8, w114::kS1);
    w114::save(frame, 0xd0, w114::kRa);
    const uint32_t setWord = self.addr + 0x64u;
    (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
    (void)Gs_SetAlphaPreset(0u, 1u);
    AxlPlgSetPlugInID(1u);
    drawStates226();
    updateSet226(setWord);
    const uint32_t set = load<uint32_t>(setWord);
    const uint32_t clump = load<uint32_t>(set);
    uint32_t node = load<uint32_t>(set + 8u);
    int32_t count = static_cast<int32_t>(load<uint32_t>(clump + 0x1cu));
    const uint32_t block = Axl_AddrOf_7f8e10().addr;
    for (uint32_t at = 0u; at < 0xc0u; at += 0x20u)
    {
        uint64_t words[4];
        for (uint32_t i = 0u; i < 4u; ++i)
            words[i] = load<uint64_t>(block + at + 8u * i);
        for (uint32_t i = 0u; i < 4u; ++i)
            store<uint64_t>(frame.addr() + at + 8u * i, words[i]);
    }
    if (count > 0)
    {
        do
        {
            (void)AxlAtomicRender(sx226(load<uint32_t>(node)));
            --count;
            node = load<uint32_t>(node + 0x18u);
        } while (count != 0);
    }
    Gs_LoadRegisterBlock(gptr<void>(frame.addr()));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x0019b260, mugen-2 0x0019cd00; cluster C07008
// The sibling of C02496 without the marked atomics. Drawn while the game object's +0x448 is set; the Z test is off (0)
// when that word is 2 and the object's word +0x84 is the game object's +0x544. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_DrawModelAtomics_C07008(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t setWord = self.addr + 0x64u;
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_GameObject_t226))) == 0u)
        return 1;
    uint32_t testEnable = 1u;
    if (Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_GameObject_t226))) == 2u)
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_GameObject_t226);
        if (load<uint32_t>(self.addr + 0x84u) == load<uint32_t>(game + 0x544u))
            testEnable = 0u;
    }
    (void)Gs_SetZStateContext(0u, testEnable, 2u, 0u);
    (void)Gs_SetAlphaPreset(0u, 1u);
    AxlPlgSetPlugInID(1u);
    drawStates226();
    updateSet226(setWord);
    const uint32_t set = load<uint32_t>(setWord);
    int32_t count = static_cast<int32_t>(load<uint32_t>(load<uint32_t>(set) + 0x1cu));
    uint32_t node = load<uint32_t>(set + 8u);
    if (count > 0)
    {
        do
        {
            (void)AxlAtomicRender(sx226(load<uint32_t>(node)));
            --count;
            node = load<uint32_t>(node + 0x18u);
        } while (count != 0);
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    return 1;
}
#else
// orig mugen-1 0x0015d320, eigou-1 0x0015f380, eigou-2 0x0015dd50; cluster C01478
// A draw callback: the alpha byte +0x13 of the sprite follows the time word `clock` points to (up to 0.75, then 1.5 - t),
// as 64 * t / 0.75 + 0x40; nothing is drawn unless that ratio is above 0. The first entry of the cluster's range; the
// others are not part of this function. Frame 0x10: ra +0.
void Game_DrawFadingSprite_C01478(uint32_t unused_a0, uint32_t unused_a1, uint32_t unused_a2, gptr<void> sprite,
                                  gptr<float> clock)
{
    (void)unused_a0, (void)unused_a1, (void)unused_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    float time = load<float>(clock.addr);
    if (0.75f < time)
        time = 1.5f - time;
    const float ratio = time / 0.75f;
    if (!(0.0f < ratio))
        return;
    const float scaled = ratio * 64.0f;
    uint32_t level;
    if (2147483648.0f <= scaled)
        level = static_cast<uint32_t>(::ga2::cvtWS(scaled - 2147483648.0f)) | 0x80000000u;
    else
        level = static_cast<uint32_t>(::ga2::cvtWS(scaled));
    store<uint8_t>(sprite.addr + 0x13u, static_cast<uint8_t>(level + 0x40u));
    Common_DrawSpriteObject_C00527(sprite);
}
#endif

// orig zettai 0x00147a68, mugen-1 0x0014a810, mugen-2 0x00148310, eigou-1 0x0014bb40, eigou-2 0x0014b3d8; cluster C01221
// Draws the whole texture of the object (+0x34, +0x4c from mugen-1 on) at (x, y) in its own size with `alpha`, upside
// down when `flipped` (tested as a 64-bit value) is not zero. Frame 0x50: the ninth float argument +0, s0 +0x10,
// s1 +0x18, ra +0x20, f20..f24 +0x28..+0x48.
void Game_DrawTextureAt_C01221(gptr<void> self, uint64_t flipped, float x, float y, float alpha)
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    R5900Context *ctx = ::ga2::g_env.ctx;
    w114::save(frame, 0x18, w114::kS1);
    store<float>(sp + 0x48u, ctx->f[24]);
    store<float>(sp + 0x40u, ctx->f[23]);
    store<float>(sp + 0x38u, ctx->f[22]);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kRa);
    store<float>(sp + 0x30u, ctx->f[21]);
    store<float>(sp + 0x28u, ctx->f[20]);
#if GA2_FAMILY_IS(A)
    const uint32_t texture = load<uint32_t>(self.addr + 0x34u);
#else
    const uint32_t texture = load<uint32_t>(self.addr + 0x4cu);
#endif
    const float width = unsignedToFloat226(Axl_GetU16_54(gptr<void>(texture)));
    const float height = unsignedToFloat226(Axl_GetU16_56(gptr<void>(texture)));
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Axl_SetRasterTextureState_C04711(sx226(texture), 0);
    store<float>(sp, alpha);
    const float top = flipped != 0u ? height : 0.0f;
    const float bottom = flipped != 0u ? 0.0f : height;
    Common_DrawTexturedSprite_C00198(1u, x, y, x + width, y + height, 0.0f, top, width, bottom, alpha);
}

// orig zettai 0x00154588, mugen-1 0x001584a0, mugen-2 0x00154e80, eigou-1 0x0015a468, eigou-2 0x00159310; cluster C01398
// CScene_3DEffectTest's draw (vtable entry 3): with an effect set at +0x38, puts -500 at +8 of the view object +0x48,
// applies it and draws the set's atomics, alpha preset 1 for those whose atomic->+0x10->+4 is 20000 and 0 for the rest.
// The first entry of the cluster's range; the other is a separate function. Frame 0x20: s0..s2 +0..+0x10, ra +0x18.
void CScene_3DEffectTest_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    const uint32_t setWord = self.addr + 0x38u;
    if (load<uint32_t>(setWord) == 0u)
        return;
    store<float>(load<uint32_t>(self.addr + 0x48u) + 8u, -500.0f);
    Common_ApplyViewObject_C00448(gptr<void>(load<uint32_t>(self.addr + 0x48u)));
    (void)Gs_SetZStateContext(0u, 0u, 2u, 0u);
    AxlPlgSetPlugInID(1u);
    (void)Gs_SetZState(6u, 1u);
    (void)Gs_SetZState(5u, 0u);
    (void)Gs_SetZState(4u, 1u);
    (void)Axl_SetRenderParam7_C04746(sx226(load<uint32_t>(kData_Ptr_RenderParam_t226)));
    Axl_SetFlag(4);
    updateSet226(setWord);
    const uint32_t set = load<uint32_t>(setWord);
    int32_t count = static_cast<int32_t>(load<uint32_t>(load<uint32_t>(set) + 0x1cu));
    uint32_t node = load<uint32_t>(set + 8u);
    if (count > 0)
    {
        do
        {
            const uint32_t kind = load<uint32_t>(load<uint32_t>(load<uint32_t>(node) + 0x10u) + 4u);
            (void)Gs_SetAlphaPreset(0u, kind == 20000u ? 1u : 0u);
            (void)AxlAtomicRender(sx226(load<uint32_t>(node)));
            --count;
            node = load<uint32_t>(node + 0x18u);
        } while (count != 0);
    }
    (void)Gs_SetAlphaPreset(0u, 0u);
    (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
}

// orig zettai 0x00189840, mugen-1 0x00196e70, mugen-2 0x0018b2e0, eigou-1 0x0019c520, eigou-2 0x001979d0; cluster C02287
// A textured sprite through a register list of six (value, register) pairs: PRIM 0x196 (0x1d6 when `translucent`, as a
// 64-bit value, is not zero), RGBAQ (grey 0x80, `alpha` * 128, q 1.0), then UV and XYZ2 of both corners; coordinates
// are in sixteenths and `z` is the depth of both. Frame 0x80: the list +0, s0 +0x60, s1 +0x68, ra +0x70; alpha is the
// ninth float argument, at the caller's stack pointer.
void Game_DrawSpriteRegisters_C02287(uint64_t translucent, uint32_t z, float x0, float y0, float x1, float y1, float u0,
                                     float v0, float u1, float v1, float alpha)
{
    ::ga2::GuestFrame frame(0x80u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x68, w114::kS1);
    w114::save(frame, 0x60, w114::kS0);
    w114::save(frame, 0x70, w114::kRa);
    const auto fixed = [](float value) { return sx226(static_cast<uint32_t>(::ga2::cvtWS(value * 16.0f))); };
    const uint64_t depth = static_cast<uint64_t>(z) << 32u;
    const uint64_t colour = (sx226(static_cast<uint32_t>(::ga2::cvtWS(alpha * 128.0f))) << 24u) | 0x3f80000000808080ull;
    const uint64_t list[12] = {
        translucent == 0u ? 0x196u : 0x1d6u, 0u,
        colour, 1u,
        fixed(u0) | (fixed(v0) << 16u), 3u,
        fixed(x0) | (fixed(y0) << 16u) | depth, 5u,
        fixed(u1) | (fixed(v1) << 16u), 3u,
        fixed(x1) | (fixed(y1) << 16u) | depth, 5u,
    };
    for (uint32_t i = 0; i < 12u; ++i)
        store<uint64_t>(sp + i * 8u, list[i]);
    Gs_WriteRegisterList(gptr<void>(sp), 6);
}

// orig zettai 0x00178218, mugen-1 0x00182ee0, mugen-2 0x00179cb8, eigou-1 0x00186e00, eigou-2 0x00183a00; cluster C02020
// Flies the object towards the point of C02040 (copied from its +0x30 to self+0xb0). Nearer than the arrival distance to
// the position +0xa0: state +0x48 = 1 and word +0xd0 of the object +0x58 = 0. Otherwise steers with speeds taken from the
// object +0x54 and turns the basis at +0xc0. Frame 0x20: s0 +0, s1 +8, ra +0x10, f20 +0x18.
void Game_ApproachTargetPoint_C02020(gptr<void> self, float dt)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    store<float>(frame.addr() + 0x18u, ::ga2::g_env.ctx->f[20]);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kRa);
    const uint32_t unit = self.addr;
    const uint32_t part = Game_GetUserIdFramePart_C02040(self).addr;
    const uint32_t target = unit + 0xb0u;
    ::ga2::store128(target, ::ga2::load128(part + 0x30u));
    const vu::Vec vf4 = vu::lqc2(target);
    vu::Vec vf5 = vu::lqc2(unit + 0xa0u);
    vf5 = vu::sub<vu::XYZ>(vf5, vf4, vf5);
    vf5 = vu::mul<vu::XYZ>(vf5, vf5, vf5);
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<1>(vf5));
    vf5 = vu::add<vu::X>(vf5, vf5, vu::bc<2>(vf5));
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vf5)));
    const float distance = vu::q();
    if (distance < load<float>(kData_Float_ApproachArrive_t226))
    {
        const uint32_t other = load<uint32_t>(unit + 0x58u);
        store<uint32_t>(unit + 0x48u, 1u);
        store<uint32_t>(other + 0xd0u, 0u);
        return;
    }
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSpeed = 0x20cu, kHighest = 0x214u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kSpeed = 0x248u, kHighest = 0x250u;
#else
    constexpr uint32_t kSpeed = 0x254u, kHighest = 0x25cu;
#endif
    const uint32_t values = load<uint32_t>(unit + 0x54u);
    const float cruise = std::max(load<float>(values + kSpeed) * load<float>(kData_Float_ApproachSpeedScale_t226),
                                  load<float>(kData_Float_ApproachSpeedFloor_t226));
    const float highest = std::max(load<float>(values + kHighest) * load<float>(kData_Float_ApproachHighScale_t226),
                                   load<float>(kData_Float_ApproachHighFloor_t226));
    const float rate = cruise * (distance * load<float>(kData_Float_ApproachRate_t226)) * load<float>(unit + 0xf4u);
    const float brake = load<float>(kData_Float_ApproachBrake_t226);
    const float turn = load<float>(kData_Float_ApproachTurn_t226);
    Game_SteerToPoint_C02036(self, gptr<float>(target), dt, load<float>(kData_Float_ApproachLowest_t226), highest, rate,
                             brake, brake, turn);
    Game_TurnBasisTowards_C02038(self, gptr<float>(unit + 0xc0u), dt,
                                 load<float>(kData_Float_ApproachTurn_t226) * ::ga2::floatFromBits(0x3f999999u));
}

// orig zettai 0x001554b0, mugen-1 0x001593c8, mugen-2 0x00155da8, eigou-1 0x0015b390, eigou-2 0x0015a238; cluster C01416
// CScene_SlgNowLoading::vfn_7 (vtable): the deleting destructor. Releases the Cg node list +8, two owned objects
// (+0x10, +0x14: C00235, then their virtual destructor when the word is still set), three textures and the shared one.
// The result is what v0 holds: the base table address, or C00060's when bit 0 of flags releases the object.
uint64_t CScene_SlgNowLoading_vfn_7(gptr<void> self, uint32_t flags)
{
    const uint32_t s = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kRa);
        store<uint32_t>(s + 4u, kData_Vtbl_SlgNowLoading_t226);
        Common_ReleaseUnflaggedCgNodes_C00550(gptr<void>(load<uint32_t>(s + 8u)));
        const uint32_t list = load<uint32_t>(s + 8u);
        if (list != 0u)
            Common_DeleteCgNodeList_C00578(gptr<void>(list), 3u);
        for (uint32_t at = 0x10u; at <= 0x14u; at += 4u)
        {
            const uint32_t owned = load<uint32_t>(s + at);
            if (owned == 0u)
                continue;
            C00235(gptr<void>(owned));
            const uint32_t again = load<uint32_t>(s + at);
            if (again != 0u)
                virtualDelete226(again, 0x10u);
        }
        for (uint32_t at = 0x18u; at <= 0x20u; at += 4u)
        {
            const uint32_t texture = load<uint32_t>(s + at);
            if (texture != 0u)
                (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        }
        Common_DropSharedTexture_C00286();
        store<uint32_t>(s + 4u, kData_Vtbl_Scene_t226);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return sx226(kData_Vtbl_Scene_t226);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001d01c8, eigou-1 0x001d78b0, eigou-2 0x001d0d60; cluster C03072
// Releases what an object of the salvo effect holds: its list key, the object +0x60, the tree of the handle +0x140 (into
// the handle table, created on first use), the bank slot word and the tree of +0x13c. eigou-1 also clears the object's
// bit (1..15, word +0x170 of the object +0x64) in the game object's word +0xb80. Frame 0x30.
void Game_ReleaseSalvo_C03072(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kRa);
    const uint32_t s = self.addr;
    const uint32_t owner = load<uint32_t>(kData_Ptr_SalvoOwner_t226);
    const uint32_t key = load<uint32_t>(s + 0x60u);
    Common_RemoveWordFromList28_C00429(gptr<void>(load<uint32_t>(owner + 4u)), key);
    const uint32_t held = load<uint32_t>(s + 0x60u);
    if (held != 0u)
        virtualDelete226(held, 0x1cu);
    if (load<uint32_t>(s + 0x140u) != load<uint32_t>(kData_Word_HandleNone_t226))
    {
        if (load<uint32_t>(kData_Ptr_RaHandles_t226) == 0u)
        {
            const uint32_t made = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(made));
            store<uint32_t>(kData_Ptr_RaHandles_t226, made);
        }
        Common_QueueTreeOfHandle_C00102(sx226(load<uint32_t>(kData_Ptr_RaHandles_t226)), load<uint32_t>(s + 0x140u));
        store<uint32_t>(s + 0x140u, load<uint32_t>(kData_Word_HandleNone_t226));
    }
    const uint32_t slot = load<uint32_t>(kData_Word_BankSlot_t226);
    if (slot != 0u)
    {
        (void)Common_ReleaseBankSlot_C01875(sx226(slot));
        store<uint32_t>(kData_Word_BankSlot_t226, 0u);
    }
    const uint32_t tree = load<uint32_t>(s + 0x13cu);
    if (tree != 0u)
        Common_QueueTreeOfWord30_C00090(gptr<void>(tree));
#if GA2_FAMILY_IS(C)
    const uint32_t unit = load<uint32_t>(s + 0x64u);
    const uint32_t game = load<uint32_t>(kData_Ptr_GameObject_t226);
    const uint32_t bit = load<uint32_t>(unit + 0x170u);
    if (bit - 1u < 15u)
        store<uint32_t>(game + 0xb80u, load<uint32_t>(game + 0xb80u) & ~(1u << bit));
#endif
}
#endif
GA2_END_DISC_NS
