// Scalar store-order leaf functions collected from the exact raw instruction bodies.
#include "ga2gen.h"
#include "ga2/leaf_branch.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSceneConfigVtable = 0x002d4528u;
    constexpr uint32_t kSceneGameOverVtable = 0x002d49c0u;
    [[maybe_unused]] constexpr uint32_t kSceneOmakeVtable = 0x002d4738u;
    [[maybe_unused]] constexpr uint32_t kSceneTutorialVtable = 0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSceneConfigVtable = 0x002f0b78u;
    constexpr uint32_t kSceneGameOverVtable = 0x002f1010u;
    [[maybe_unused]] constexpr uint32_t kSceneOmakeVtable = 0x002f0d88u;
    [[maybe_unused]] constexpr uint32_t kSceneTutorialVtable = 0x002f1250u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSceneConfigVtable = 0x002d6028u;
    constexpr uint32_t kSceneGameOverVtable = 0x002d64c0u;
    [[maybe_unused]] constexpr uint32_t kSceneOmakeVtable = 0x002d6238u;
    [[maybe_unused]] constexpr uint32_t kSceneTutorialVtable = 0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSceneConfigVtable = 0x002fec78u;
    constexpr uint32_t kSceneGameOverVtable = 0x002ff1a0u;
    [[maybe_unused]] constexpr uint32_t kSceneOmakeVtable = 0u;
    [[maybe_unused]] constexpr uint32_t kSceneTutorialVtable = 0u;
#else // EIGOU_2
    constexpr uint32_t kSceneConfigVtable = 0x002f1c38u;
    constexpr uint32_t kSceneGameOverVtable = 0x002f20d0u;
    [[maybe_unused]] constexpr uint32_t kSceneOmakeVtable = 0x002f1e48u;
    [[maybe_unused]] constexpr uint32_t kSceneTutorialVtable = 0x002f2310u;
#endif
}

// orig zettai 0x110950, mugen-1 0x1109b8, mugen-2 0x1109d0, eigou-1 0x1109b8, eigou-2 0x1109b8; cluster C00271
// Clears the three words in the instruction order, with the final +4 store in the return delay slot.
void Common_ClearWords_8_0_4_C00271(gptr<void> self)
{
    recordLeafBranch(kAddr_Common_ClearWords_8_0_4_C00271, 0x8u);
    store<uint32_t>(self.addr + 0x08u, 0u);
    store<uint32_t>(self.addr + 0x00u, 0u);
    store<uint32_t>(self.addr + 0x04u, 0u);
}

// orig zettai 0x13f080, mugen-1 0x1412c0, mugen-2 0x13fc30, eigou-1 0x140ed0, eigou-2 0x1420f0; cluster C01091
// Initializes the scene-config fields and leaves the vtable address in v0.
uint32_t Game_InitSceneConfig_C01091(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_InitSceneConfig_C01091, 0x10u);
    store<uint32_t>(self.addr + 0x10u, 0u);
    store<uint32_t>(self.addr + 0x0cu, 0u);
    store<uint32_t>(self.addr + 0x04u, kSceneConfigVtable);
    return kSceneConfigVtable;
}

// orig zettai 0x147ca0, mugen-1 0x14aa48, mugen-2 0x148508, eigou-1 0x14bd38, eigou-2 0x14b5d0; cluster C01224
// Writes a3, a1, then a2 from the JR delay slot; Eigou 1 uses its larger field offsets.
void Game_StoreThreeWords_C01224(gptr<void> self, uint32_t a1, uint32_t a2, uint32_t a3)
{
    recordLeafBranch(kAddr_Game_StoreThreeWords_C01224, 0x8u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr + 0x24u, a3);
    store<uint32_t>(self.addr + 0x1cu, a1);
    store<uint32_t>(self.addr + 0x20u, a2);
#else
    store<uint32_t>(self.addr + 0x20u, a3);
    store<uint32_t>(self.addr + 0x18u, a1);
    store<uint32_t>(self.addr + 0x1cu, a2);
#endif
}

// orig zettai 0x14de68, mugen-1 0x1513b8, mugen-2 0x14e6d0, eigou-1 0x152cd0, eigou-2 0x151fd0; cluster C01311
// Initializes scene-game-over fields and leaves the vtable address in v0.
uint32_t Game_InitSceneGameOver_C01311(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_InitSceneGameOver_C01311, 0x10u);
    store<uint32_t>(self.addr + 0x0cu, 0u);
    store<uint32_t>(self.addr + 0x08u, 0u);
    store<uint32_t>(self.addr + 0x04u, kSceneGameOverVtable);
    return kSceneGameOverVtable;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1601b0, eigou-1 0x162268, eigou-2 0x160be8; cluster C01566
// Writes bytes in instruction order, including the final zero byte in the return delay slot.
int32_t Game_InitByteFields_C01566(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_InitByteFields_C01566, 0x14u);
    store<uint8_t>(self.addr + 0x0au, 0u);
    store<uint8_t>(self.addr + 0x09u, 1u);
    store<uint8_t>(self.addr + 0x00u, 0u);
    store<uint8_t>(self.addr + 0x01u, 1u);
    store<uint8_t>(self.addr + 0x08u, 0u);
    return 1;
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x170608, eigou-1 0x1742d8, eigou-2 0x171128; cluster C01756
// Clears three words in instruction order; the final +0xaa8/+0xbb4 store is in the return delay slot.
void Game_ClearThreeWords_C01756(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_ClearThreeWords_C01756, 0x8u);
    store<uint32_t>(self.addr + 0x164u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr + 0xbb0u, 0u);
    store<uint32_t>(self.addr + 0xbb4u, 0u);
#else
    store<uint32_t>(self.addr + 0xaa4u, 0u);
    store<uint32_t>(self.addr + 0xaa8u, 0u);
#endif
}
#endif

// orig zettai 0x169ef0, mugen-1 0x174920, mugen-2 0x16b990, eigou-1 0x1785e0, eigou-2 0x175440; cluster C01832
// Clears +0x184 before the +0x164 store in the return delay slot.
void Game_ClearWords184And164_C01832(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_ClearWords184And164_C01832, 0x4u);
    store<uint32_t>(self.addr + 0x184u, 0u);
    store<uint32_t>(self.addr + 0x164u, 0u);
}

// orig zettai 0x16f170, mugen-1 0x179a88, mugen-2 0x170c10, eigou-1 0x17d750, eigou-2 0x17a5a8; cluster C01910
// Stores one to the higher field, then to the lower field in the return delay slot.
int32_t Game_SetTwoWordsOne_C01910(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_SetTwoWordsOne_C01910, 0x8u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(self.addr + 0x238u, 1u);
    store<uint32_t>(self.addr + 0x234u, 1u);
#else
    store<uint32_t>(self.addr + 0x264u, 1u);
    store<uint32_t>(self.addr + 0x244u, 1u);
#endif
    return 1;
}

// orig zettai 0x17c9e8, mugen-1 0x187718, mugen-2 0x17e488, eigou-1 0x18b660, eigou-2 0x188238; cluster C02108
// Clears the higher field before setting the lower field in the return delay slot.
int32_t Game_ClearAndSetWords_C02108(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_ClearAndSetWords_C02108, 0x8u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(self.addr + 0x9b4u, 0u);
    store<uint32_t>(self.addr + 0x9b0u, 1u);
#elif GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(self.addr + 0xba4u, 0u);
    store<uint32_t>(self.addr + 0xba0u, 1u);
#else
    store<uint32_t>(self.addr + 0xaa4u, 0u);
    store<uint32_t>(self.addr + 0xaa0u, 1u);
#endif
    return 1;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1e1e18, eigou-1 0x1ebd58, eigou-2 0x1e29f8; cluster C03198
// Stores a1 before the final zero at +0x16a8 in the return delay slot.
void Game_StoreAndClearWords_C03198(gptr<void> self, uint32_t value)
{
    recordLeafBranch(kAddr_Game_StoreAndClearWords_C03198, 0x4u);
    store<uint32_t>(self.addr + 0x16b4u, value);
    store<uint32_t>(self.addr + 0x16a8u, 0u);
}
#endif

// orig zettai 0x1f8458, mugen-1 0x211a10, mugen-2 0x1f9f00, eigou-1 0x21e0a8, eigou-2 0x212770; cluster C03952
// Returns the sign-extended old word with bit 2 set, while storing that value in the JR delay slot.
int32_t Game_SetWordBit2_C03952(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_SetWordBit2_C03952, 0x8u);
    const int32_t oldValue = static_cast<int32_t>(load<uint32_t>(self.addr + 0x04u));
    const int32_t value = static_cast<int32_t>(static_cast<uint32_t>(oldValue) | 0x04u);
    store<uint32_t>(self.addr + 0x04u, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x1f8468, mugen-1 0x211a20, mugen-2 0x1f9f10, eigou-1 0x21e0b8, eigou-2 0x212780; cluster C03953
// Returns the sign-extended old word with bit 8 set, while storing that value in the JR delay slot.
int32_t Game_SetWordBit8_C03953(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_SetWordBit8_C03953, 0x8u);
    const int32_t oldValue = static_cast<int32_t>(load<uint32_t>(self.addr + 0x04u));
    const int32_t value = static_cast<int32_t>(static_cast<uint32_t>(oldValue) | 0x100u);
    store<uint32_t>(self.addr + 0x04u, static_cast<uint32_t>(value));
    return value;
}

// orig zettai 0x221710, mugen-1 0x23b168, mugen-2 0x2231c0, eigou-1 0x247e68, eigou-2 0x23c1d8; cluster C04527
// Stores a2 first, then a1 in the JR delay slot.
void Unknown_StoreTwoWords_C04527(gptr<void> self, uint32_t a1, uint32_t a2)
{
    recordLeafBranch(kAddr_Unknown_StoreTwoWords_C04527, 0x4u);
    store<uint32_t>(self.addr + 0x40u, a2);
    store<uint32_t>(self.addr + 0x3cu, a1);
}

// orig zettai 0x246de0, mugen-1 0x2609e0, mugen-2 0x248890, eigou-1 0x26d720, eigou-2 0x261a50; cluster C05102
// Returns the sign-extended word loaded before the argument store in the JR delay slot.
int32_t Unknown_StoreWord50ReturnOld_C05102(gptr<void> self, uint32_t value)
{
    recordLeafBranch(kAddr_Unknown_StoreWord50ReturnOld_C05102, 0x4u);
    const int32_t oldValue = static_cast<int32_t>(load<uint32_t>(self.addr + 0x50u));
    store<uint32_t>(self.addr + 0x50u, value);
    return oldValue;
}

// orig zettai 0x285d78, mugen-1 0x2a1bd8, mugen-2 0x287838, eigou-1 0x2ae958, eigou-2 0x2a2c58; cluster C06249
// Name hint: CConfigWinBase::vfn_2. Clears +0x14, +8, then +0xc in the return delay slot.
void CConfigWinBase_vfn_2(gptr<void> self)
{
    recordLeafBranch(kAddr_CConfigWinBase_vfn_2, 0x8u);
    store<uint32_t>(self.addr + 0x14u, 0u);
    store<uint32_t>(self.addr + 0x08u, 0u);
    store<uint32_t>(self.addr + 0x0cu, 0u);
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x147da8, mugen-1 0x14ab50, mugen-2 0x148610, eigou-2 0x14b6d8; cluster C06760
// Initializes the scene-omake fields and leaves the vtable address in v0.
uint32_t Game_InitSceneOmake_C06760(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_InitSceneOmake_C06760, 0x10u);
    store<uint32_t>(self.addr + 0x0cu, 0u);
    store<uint32_t>(self.addr + 0x08u, 0u);
    store<uint32_t>(self.addr + 0x04u, kSceneOmakeVtable);
    return kSceneOmakeVtable;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x176848, mugen-2 0x1782e8; cluster C06868
// Leaves one in v0 and stores it in the JR delay slot.
uint32_t Game_SetWordAB4ToOne_C06868(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_SetWordAB4ToOne_C06868, 0x4u);
    store<uint32_t>(self.addr + 0xab4u, 1u);
    return 1u;
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1d1c70, mugen-2 0x1d3710; cluster C07192
// Clears the halfword, three words, then the final halfword in the return delay slot.
void Game_ClearHalfAndThreeWords_C07192(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_ClearHalfAndThreeWords_C07192, 0x10u);
    store<uint16_t>(self.addr + 0x36u, 0u);
    store<uint32_t>(self.addr + 0x00u, 0u);
    store<uint32_t>(self.addr + 0x04u, 0u);
    store<uint32_t>(self.addr + 0x08u, 0u);
    store<uint16_t>(self.addr + 0x34u, 0u);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x15be20, eigou-2 0x15c850; cluster C07290
// Initializes scene-tutorial fields and leaves the vtable address in v0.
uint32_t Game_InitSceneTutorial_C07290(gptr<void> self)
{
    recordLeafBranch(kAddr_Game_InitSceneTutorial_C07290, 0x10u);
    store<uint32_t>(self.addr + 0x0cu, 0u);
    store<uint32_t>(self.addr + 0x08u, 0u);
    store<uint32_t>(self.addr + 0x04u, kSceneTutorialVtable);
    return kSceneTutorialVtable;
}
#endif

GA2_END_DISC_NS
