// Scene callbacks and RTTI.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    void save249(const ::ga2::GuestFrame &f, unsigned n)
    {
        for (unsigned i = 0; i < n; ++i) w114::save(f, i * 8u, w114::kS0 + i);
        w114::save(f, n * 8u, w114::kRa);
    }
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x15d2c0, eigou-1 0x15f320, eigou-2 0x15dcf0; cluster C01477
// Draw a sprite with its right edge interpolated by the fifth argument.

void Game_DrawInterpolatedSprite_C01477(uint64_t a0, uint64_t a1, uint64_t a2, gptr<void> sprite, gptr<float> fraction)
{
    (void)a0; (void)a1; (void)a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    constexpr uint32_t limit[]{0u, 0x2fb958u, 0u, 0x309d08u, 0x2fcd70u};
    const float f = load<float>(fraction.addr);
    if (f == load<float>(limit[GA2_DISC])) return;
    const float amount = 1.0f - f;
    if (amount == 1.0f) return;
    const float right = load<float>(sprite.addr + 0x1cu);
    const float left = load<float>(sprite.addr + 0x14u);
    store<float>(sprite.addr + 0x1cu, right - (right - left) * amount);
    Common_DrawSpriteObject_C00527(sprite);
}
#endif

// orig zettai 0x1f83d0, mugen-1 0x211988, mugen-2 0x1f9e78, eigou-1 0x21e020, eigou-2 0x2126e8; cluster C03950
// Set the CRamblingMode vtable, release its scene objects, and delete on flag bit 0.

uint64_t AdvMode_CRamblingMode_vfn_1(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        save249(frame, 2u);
        constexpr uint32_t vt[]{0x2d6308u, 0x2f2b20u, 0x2d7e50u, 0x300d60u, 0x2f3be0u};
        store<uint32_t>(self.addr, vt[GA2_DISC]);
        Game_ReleaseAdvSceneObjects_C03928(self);
    }
    return (flags & 1u) != 0u ? C00060(self) : 0u;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai 0x1fec80, mugen-1 0x2182c8, mugen-2 0x200728, eigou-1 0x224fa8, eigou-2 0x2192a0; cluster C04059
// Set the scene flag and change the background music and blend mode.
void Game_SetSceneBlendAndFadeBgm_C04059(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    save249(frame, 1u);
    Game_SetBit0AndNotifyMgr_C04060(self, 1u);
    store<uint32_t>(self.addr + 0x48u, load<uint32_t>(self.addr + 0x48u) | 2u);
    constexpr uint32_t bgm[]{0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(bgm[GA2_DISC])), 0.5f);
#else
    Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(bgm[GA2_DISC])), 0.5f);
#endif
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(bgm[GA2_DISC] + 4u)), 2, 0u);
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x219300; cluster C07372
// Set the scene flag and change the background music and blend mode.
void Game_SetSceneBlendAndStopBgm_C07372(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    save249(frame, 1u);
    Game_SetBit0AndNotifyMgr_C04060(self, 1u);
    store<uint32_t>(self.addr + 0x48u, load<uint32_t>(self.addr + 0x48u) | 4u);
    Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(0x2d3e70u)), 0.5f);
    Common_SetBlendDefault(gptr<void>(load<uint32_t>(0x2d3e74u)), 2, 0u);
}
#endif

// orig zettai 0x202938, mugen-1 0x21c028, mugen-2 0x2043e0, eigou-1 0x228ce0, eigou-2 0x21d098; cluster C04133
// Check the four byte suffix against the program string after measuring the name.

int32_t Game_HasSceneSuffix_C04133(gptr<const char> name)
{
    ::ga2::GuestFrame frame(0x10u);
    save249(frame, 1u);
    const int32_t length = static_cast<int32_t>(Libc_strlen(name));
    if (length < 5) return 0;
    constexpr uint32_t suffix[]{0x2e6410u, 0x303ba0u, 0x2e80b0u, 0x312400u, 0x305030u};
    return Libc_strcmp(gptr<const char>(name.addr + static_cast<uint32_t>(length) - 4u),
                       gptr<const char>(suffix[GA2_DISC])) == 0 ? 1 : 0;
}

// orig zettai 0x286d70, mugen-1 0x2a2d00, mugen-2 0x288830, eigou-1 0x2afc50, eigou-2 0x2a3d80; cluster C06302
// RTTI symbol __tf20CScene_SlgNowLoading: initialize its static type info once.

gptr<void> __tf20CScene_SlgNowLoading()
{
    ::ga2::GuestFrame frame(0x10u);
    save249(frame, 1u);
    constexpr uint32_t object[]{0x838c88u,0x5567d8u,0x83a908u,0x565078u,0x557c58u};
    constexpr uint32_t name[]{0x2deb68u,0x2fb6b8u,0x2e0718u,0x309aa8u,0x2fcad8u};
    constexpr uint32_t parent[]{0x4e6488u,0x504008u,0x4e8108u,0x512888u,0x505488u};
    const uint32_t p = object[GA2_DISC];
    if (load<uint32_t>(p) == 0u)
    {
        (void)Common_CSceneTypeInfo();
        (void)Abi_SiTypeInfoInitialize(p, name[GA2_DISC], parent[GA2_DISC]);
    }
    return gptr<void>(p);
}
GA2_END_DISC_NS
