// t260: scene draw callbacks, flag and audio forwarding, and a pool release.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t148.h"
#include "ga2/data_addr_wave_t195.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig zettai 0x0014df40, mugen-1 0x00151490, mugen-2 0x0014e7a8, eigou-1 0x00152da8, eigou-2 0x001520a8; cluster C01313
// Draws the sprite list at +0xc when the word at +8 is set.

void CScene_GameOver_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if (load<uint32_t>(self.addr + 8u) != 0u)
        Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(self.addr + 0xcu)));
}

// orig zettai 0x00147140, mugen-1 0x00149f78, mugen-2 0x001479e8, eigou-1 0x0014b420, eigou-2 0x0014ab40; cluster C01199
// Draws the crossfade object at +0x10c (eigou-1: +0x120).

void Game_DrawOmakeCrossFade_C01199(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kObject = 0x120u;
#else
    constexpr uint32_t kObject = 0x10cu;
#endif
    Common_DrawCrossFade_C01120(gptr<void>(load<uint32_t>(self.addr + kObject)));
}

// orig zettai 0x00147e10, mugen-1 0x0014abb8, mugen-2 0x00148678, eigou-1 0x0014be90, eigou-2 0x0014b740; cluster C01230
// Rotates the selected child of the Omake scene object at +0x10.

void CScene_Omake_vfn_4(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Game_RotateSelectedChild_C01151(gptr<void>(load<uint32_t>(self.addr + 0x10u)));
}

// orig zettai 0x0014fb10, mugen-1 0x00153500, mugen-2 0x00150378, eigou-1 0x00155058, eigou-2 0x00154118; cluster C01333
// Draws the sprite list at +4.

void Game_DrawSpriteListAt4_C01333(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(self.addr + 4u)));
}

// orig zettai 0x0014fb70, mugen-1 0x00153560, mugen-2 0x001503d8, eigou-1 0x001550b8, eigou-2 0x00154178; cluster C01336
// Draws the sprite list at +4 of the object at +8.

void CScene_Result_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t object = load<uint32_t>(self.addr + 8u);
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(object + 4u)));
}

// orig eigou-1 0x00159600, eigou-2 0x001584c0; cluster C01363
// Reorders the event arguments for the BGM fade handler.

#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void Game_FadeBgmReordered_C01363(uint64_t a0, uint64_t a1, uint64_t a2)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Game_FadeBgmOnEvent_C01364(static_cast<uint32_t>(a2), static_cast<uint32_t>(a0), a1);
}
#endif

// orig zettai 0x00155488, mugen-1 0x001593a0, mugen-2 0x00155d80, eigou-1 0x0015b368, eigou-2 0x0015a210; cluster C01414
// Draws the scroll list at +8 of the material test scene.

void CScene_MatTest_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Game_DrawScrollList_C01403(gptr<void>(load<uint32_t>(self.addr + 8u)));
}

// orig zettai 0x00155ea8, mugen-1 0x00159e18, mugen-2 0x001567a0, eigou-1 0x0015bde0, eigou-2 0x0015ac88; cluster C01425
// Draws the sprite in a3 when the word at +0x24 of the object in t0 is zero.

void Game_DrawSpriteIfWord24Zero_C01425(uint64_t a0, uint64_t a1, uint64_t a2, gptr<void> sprite, gptr<void> object)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)a0;
    (void)a1;
    (void)a2;
    if (load<uint32_t>(object.addr + 0x24u) == 0u)
        Common_DrawSpriteObject_C00527(sprite);
}

// orig mugen-1 0x0015bed0, eigou-1 0x0015df38, eigou-2 0x0015c900; cluster C01457
// Draws the sprite list at +8 of the tutorial scene (absent on zettai and mugen-2).

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void CScene_Tutorial_vfn_3(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Common_DrawSpriteList_C00557(gptr<void>(load<uint32_t>(self.addr + 8u)));
}
#endif

// orig zettai 0x0018bbd0, mugen-1 0x00199128, mugen-2 0x0018d670, eigou-1 0x0019e888, eigou-2 0x00199cb0; cluster C02315
// Draws the sprite in a3.

void Game_DrawSpriteFromArg3_C02315(uint64_t a0, uint64_t a1, uint64_t a2, gptr<void> sprite)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)a0;
    (void)a1;
    (void)a2;
    Common_DrawSpriteObject_C00527(sprite);
}

// orig zettai 0x001bd4c0, mugen-1 0x001c07e0, mugen-2 0x001bef60, eigou-1 0x001c7a38, eigou-2 0x001c1378; cluster C02856
// Starts the voice clip selected by byte zero, then returns zero.

uint64_t Game_StartIndexedVoice_C02856(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    const int32_t clip = Common_GetIndexedByte2B(self, 0u);
#else
    const int32_t clip = Common_GetIndexedByte2(self, 0u);
#endif
    (void)Common_C00842(clip);
    return 0u;
}

// orig zettai 0x001bdd50, mugen-1 0x001c0f38, mugen-2 0x001bf7f0, eigou-1 0x001c81b0, eigou-2 0x001c1ad0; cluster C02878
// Sets flag 0x80 on the game holder and returns zero.

uint64_t Game_SetHolderFlag80_C02878()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(load<uint32_t>(kData_Holder_t148)), 0x80u);
    return 0u;
}

// orig zettai 0x001bdd78, mugen-1 0x001c0f60, mugen-2 0x001bf818, eigou-1 0x001c81d8, eigou-2 0x001c1af8; cluster C02879
// Clears flag 0x80 on the game holder and returns zero.

uint64_t Game_ClearHolderFlag80_C02879()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)Game_ClearFlagAndRunHandlers_C01665(gptr<void>(load<uint32_t>(kData_Holder_t148)), 0x80u);
    return 0u;
}

// orig zettai 0x001d7bf0, mugen-1 0x001f0228, mugen-2 0x001d9698, eigou-1 0x001fa3b8, eigou-2 0x001f0e08; cluster C03429
// Destroys the fixed memory pool at D00495.

void Game_DestroyPanelPool_C03429()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Axl_FixedMemPoolDestroy(gptr<void>(kData_Pool_Panels_t195));
}

GA2_END_DISC_NS
