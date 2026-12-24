#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t117.h"
#include "ga2/data_addr_wave_t148.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/data_addr_wave_t254.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;


// orig zettai 0x001470f8, mugen-1 0x00149f30, mugen-2 0x001479a0, eigou-1 0x0014b3d8, eigou-2 0x0014aaf8; cluster C01198
// Sets the sprite colour when the word at +0x100 (eigou-1: +0x114) differs from a3 - 2, then draws it.

void Game_DrawOmakeSprite_C01198(gptr<void> self, uint64_t a1, uint64_t a2, int32_t a3, gptr<void> sprite)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)a1;
    (void)a2;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWord = 0x114u;
#else
    constexpr uint32_t kWord = 0x100u;
#endif
    if (load<int32_t>(self.addr + kWord) != static_cast<int32_t>(static_cast<uint32_t>(a3) - 2u))
    {
        store<uint8_t>(sprite.addr + 0x10u, 0xa0u);
        store<uint8_t>(sprite.addr + 0x11u, 0xc0u);
        store<uint8_t>(sprite.addr + 0x12u, 0xffu);
    }
    Common_DrawSpriteObject_C00527(sprite);
}

#if GA2_DISC_IS(EIGOU_1)
namespace { constexpr uint32_t kFade = 0x48u; }
#elif GA2_DISC_IS(EIGOU_2)
namespace { constexpr uint32_t kFade = 0x38u; }
#else
namespace { constexpr uint32_t kFade = 0x3cu; }
#endif

// orig zettai 0x00147c58, mugen-1 0x0014aa00, mugen-2 0x001484c0, eigou-1 0x0014bcf0, eigou-2 0x0014b588; cluster C01223
// Draws the fade textures and sprite list when bit 3 of the scene word is set.

void Game_DrawOmakeLayers_C01223(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    if ((load<uint32_t>(self.addr) & 8u) == 0u)
        return;
    Common_DrawFadeTextures_C01101(gptr<void>(load<uint32_t>(self.addr + kFade)));
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(self.addr + 4u)));
}

// orig zettai 0x00147dc8, mugen-1 0x0014ab70, mugen-2 0x00148630, eigou-1 0x0014be48, eigou-2 0x0014b6f8; cluster C01229
// Draws the layers of the Omake scene object held at +0x10.

void CScene_Omake_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t scene = load<uint32_t>(self.addr + 0x10u);
    if ((load<uint32_t>(scene) & 8u) == 0u)
        return;
    Common_DrawFadeTextures_C01101(gptr<void>(load<uint32_t>(scene + kFade)));
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(scene + 4u)));
}

// orig zettai 0x0014fb90, mugen-1 0x00153580, mugen-2 0x001503f8, eigou-1 0x001550d8, eigou-2 0x00154198; cluster C01337
// Sets the word reached through +8 to 7 and fades the background music for 0.5 seconds.

void CScene_Result_vfn_4(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    store<uint32_t>(load<uint32_t>(self.addr + 8u), 7u);
#if GA2_DISC_IS(ZETTAI)
    Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(kData_Ptr_Bgm_t232)), 0.5f);
#else
    Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(kData_Ptr_Bgm_t232)), 0.5f);
#endif
}

// orig zettai 0x00153bd8, mugen-1 0x00157b58, mugen-2 0x001544d0, eigou-1 0x00159b08, eigou-2 0x001589c8; cluster C01374
// Sets the Z state context to (0, 0, 1, 0), then returns.

void Game_SetSceneZState_C01374()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    (void)Gs_SetZStateContext(0u, 0u, 1u, 0u);
    ReturnImmediately_C01381();
}

// orig zettai 0x0016b4a8, mugen-1 0x00175ec8, mugen-2 0x0016cf48, eigou-1 0x00179b88, eigou-2 0x001769e8; cluster C01843
// Ramps from 0.125 to 1 below 255; otherwise returns 2.

float Game_RampModelValue_C01843(int64_t x)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    if (x < 0xff)
        return Common_RampAboveByte(static_cast<int32_t>(x), 0, 0x10, 0.125f, 1.0f);
    return 2.0f;
}

// orig zettai 0x001a5190, mugen-1 0x001b2b68, mugen-2 0x001a6c30, eigou-1 0x001b8620, eigou-2 0x001b3700; cluster C02636
// As C01843, with the same ramp and upper return value.

float Game_RampModelValue_C02636(int64_t x)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    if (x < 0xff)
        return Common_RampAboveByte(static_cast<int32_t>(x), 0, 0x10, 0.125f, 1.0f);
    return 2.0f;
}

// orig zettai 0x001a7140, mugen-1 0x001b4a78, mugen-2 0x001a8be0, eigou-1 0x001ba530, eigou-2 0x001b5610; cluster C02658
// Ramps from the float with bits 0x3ccccccc to 0.125 below 255; otherwise returns 0.25.

float Game_RampModelValue_C02658(int64_t x)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    if (x < 0xff)
        return Common_RampAboveByte(static_cast<int32_t>(x), 0, 0x10, ::ga2::floatFromBits(0x3cccccccu), 0.125f);
    return 0.25f;
}

// orig zettai 0x00188930, mugen-1 0x00195f68, mugen-2 0x0018a3d0, eigou-1 0x0019b618, eigou-2 0x00196ac8; cluster C02266
// Releases the word at +0x60 using the owner at global +4, then clears the word.

void Game_ReleaseWord60_C02266(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t object = load<uint32_t>(self.addr + 0x60u);
    if (object != 0u)
    {
        const uint32_t owner = load<uint32_t>(load<uint32_t>(kData_Object_C01021) + 4u);
        Common_RemoveWordAndRelease_C00426(gptr<void>(owner), static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object))));
        store<uint32_t>(self.addr + 0x60u, 0u);
    }
}

// orig mugen-1 0x001bda48, eigou-1 0x001c3570, eigou-2 0x001be5e0; cluster C02779
// Releases storage at +0x60, then calls slot +0xc of the global object with adjustment and argument 3.

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void Game_ReleaseRangeAndCall_C02779(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)Game_ReleaseRangeStorage_C01627(gptr<void>(self.addr + 0x60u));
    const uint32_t object = load<uint32_t>(kData_Ptr_C02779_t254);
    if (object == 0u)
        return;
    const uint32_t slot = load<uint32_t>(object + 0x10u) + 8u;
    const int32_t adjust = load<int16_t>(slot);
    ::ga2::call<void(gptr<void>, int32_t)>(load<uint32_t>(slot + 4u),
        gptr<void>(object + static_cast<uint32_t>(adjust)), 3);
}
#endif

// orig mugen-1 0x001c1870, eigou-1 0x001c8ae8, eigou-2 0x001c2408; cluster C02917
// Starts CG on the object in the game holder, then clears its flag and returns zero.

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
uint64_t Game_StartCgAndResetFlag_C02917()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kObject = 0x5e0u;
#else
    constexpr uint32_t kObject = 0x540u;
#endif
    uint32_t game = load<uint32_t>(kData_Ptr_Game_t232);
    (void)Game_StartCgAndClearFlag_C01486(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(load<uint32_t>(game + kObject)))));
    game = load<uint32_t>(kData_Ptr_Game_t232);
    Game_SetFlagBit1(gptr<void>(load<uint32_t>(game + kObject)), 0);
    return 0u;
}
#endif

// orig zettai 0x001f8708, mugen-1 0x00211cc0, mugen-2 0x001fa1b0, eigou-1 0x0021e358, eigou-2 0x00212a20; cluster C03965
// Sets or clears bit 4 of the word at +4, then refreshes the RA node and interface flags.

void Game_SetFlag16AndRefresh_C03965(gptr<void> self, uint64_t on)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t flags = load<uint32_t>(self.addr + 4u);
    store<uint32_t>(self.addr + 4u, on != 0u ? flags | 0x10u : flags & ~0x10u);
    Game_SetRaNodeAndInterfaceFlags_C03941(self);
}

// orig zettai 0x001feb68, mugen-1 0x002181b0, mugen-2 0x00200610, eigou-1 0x00224e90, eigou-2 0x00219188; cluster C04056
// Waits for the packet slot and GS path, then expires the default pool records with count zero.

void Game_WaitAndExpireRecords_C04056()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)Axl_WaitPacketSlot_C04591(0u);
    (void)sceGsSyncPath(0u);
    (void)Common_ExpireDelayedRecords_C00019(gptr<void>(kData_Pool_2b6490_t148), 0);
}

// orig zettai 0x00204868, mugen-1 0x0021df98, mugen-2 0x00206310, eigou-1 0x0022ac50, eigou-2 0x0021f008; cluster C04180
// Releases and clears the CG node at +0x14 when set, using the owner at +0x10.

void Game_ReleaseCgNode14_C04180(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t node = load<uint32_t>(self.addr + 0x14u);
    if (node != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(self.addr + 0x10u)), gptr<void>(node));
        store<uint32_t>(self.addr + 0x14u, 0u);
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x001859d8, mugen-2 0x00187478; cluster C06919
// Probes the range at +0x650 only when the range kind is 10.

uint32_t Game_ProbeRangeIfKind10_C06919(gptr<void> self, gptr<void> probe)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    if (Game_RangeBaseOfWord168(self) != 10)
        return 0u;
    const uint32_t range = self.addr + 0x650u;
    return Game_ProbeNearestHit_C02335(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(range))), probe);
}

#endif

GA2_END_DISC_NS
