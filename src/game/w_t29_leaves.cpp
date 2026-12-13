#include "ga2gen.h"
#include "scene_state.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001699f8, mugen-1 0x00174428, mugen-2 0x0016b498, eigou-1 0x00178050, eigou-2 0x00174f48; cluster C01817
// Stores a2 at +0x148, then a1 at +0x144 in the jr delay slot.
void Game_StoreWords144And148_C01817(gptr<void> self, uint32_t a1, uint32_t a2)
{
    field<uint32_t>(self, 0x148u) = a2;
    field<uint32_t>(self, 0x144u) = a1;
    sceneState(kAddr_Game_StoreWords144And148_C01817, 4u, {});
}

// orig zettai 0x0019b740, mugen-1 0x001a9520, mugen-2 0x0019d1e0, eigou-1 0x001aeac0, eigou-2 0x001aa0a8; cluster C02463
// Clears the global word; v0 retains the lui base used by the store.
uint32_t Game_ClearGlobalWord_C02463()
{
    const uint32_t result = (kData_GlobalWord_C02463_2cd3a8 + 0x8000u) & 0xffff0000u;
    field<uint32_t>(gptr<void>(kData_GlobalWord_C02463_2cd3a8), 0u) = 0u;
    sceneState(kAddr_Game_ClearGlobalWord_C02463, 4u, {});
    return result;
}

// orig zettai 0x001a2390, mugen-1 0x001afe48, mugen-2 0x001a3e30, eigou-1 0x001b5910, eigou-2 0x001b09e0; cluster C02576
// Loads the object pointer from self+0x60, stores f12 at that object's +0xd4, and leaves the loaded word in v0.
uint32_t Game_StoreFloatToObjectD4_C02576(gptr<void> self, float value)
{
    const uint32_t obj = field<uint32_t>(self, 0x60u);
    field<float>(gptr<void>(obj), 0xd4u) = value;
    sceneState(kAddr_Game_StoreFloatToObjectD4_C02576, 4u, {});
    return obj;
}

// orig zettai 0x001a3460, mugen-1 0x001b0ee0, mugen-2 0x001a4f00, eigou-1 0x001b69a8, eigou-2 0x001b1a78; cluster C02593
// Stores a1 at self+0x90.
void Game_StoreWord90_C02593(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x90u) = value;
    sceneState(kAddr_Game_StoreWord90_C02593, 0u, {});
}

// orig zettai 0x001a4af0, mugen-1 0x001b24c8, mugen-2 0x001a6590, eigou-1 0x001b7f80, eigou-2 0x001b3060; cluster C02625
// Initializes a CSLGRearViewManager object (RTTI name) with its per-disc vtable pointer and a zero word.
void Game_InitRearViewManager_C02625(gptr<void> self)
{
    const uint32_t vtable = kData_Vtbl_CSLGRearViewManager;
    field<uint32_t>(self, 4u) = 0u;
    field<uint32_t>(self, 0u) = vtable;
    sceneState(kAddr_Game_InitRearViewManager_C02625, 0xcu, {{3u, vtable}});
}

// orig zettai 0x001a7190, mugen-1 0x001b4ac8, mugen-2 0x001a8c30, eigou-1 0x001ba580, eigou-2 0x001b5660; cluster C02659
// Initializes a CSLGCockpitViewManager object (RTTI name); the v0 pointer is also returned by the original.
uint32_t Game_InitCockpitViewManager_C02659(gptr<void> self)
{
    const uint32_t vtable = kData_Vtbl_CSLGCockpitViewManager;
    field<uint32_t>(self, 0xcu) = 1u;
    field<uint32_t>(self, 0u) = vtable;
    field<uint32_t>(self, 8u) = 0u;
    field<uint32_t>(self, 4u) = 0u;
    sceneState(kAddr_Game_InitCockpitViewManager_C02659, 0x18u, {{3u, 1u}});
    return vtable; // callin writes the nonvoid result to r2
}

// orig zettai 0x001aabe0, mugen-1 0x001b8d50, mugen-2 0x001ac680, eigou-1 0x001be7b8, eigou-2 0x001b98e8; cluster C02700
// Initializes a CSLGCameraViewManager object (RTTI name) with its per-disc vtable pointer and a zero word.
void Game_InitCameraViewManager_C02700(gptr<void> self)
{
    const uint32_t vtable = kData_Vtbl_CSLGCameraViewManager;
    field<uint32_t>(self, 8u) = 0u;
    field<uint32_t>(self, 0u) = vtable;
    sceneState(kAddr_Game_InitCameraViewManager_C02700, 0xcu, {{3u, vtable}});
}

// orig zettai 0x001acf70, mugen-1 0x001bc6a8, mugen-2 0x001aea10, eigou-1 0x001c2110, eigou-2 0x001bd240; cluster C02756
// Initializes a CSLGHyperWeaponCameraManager object (RTTI name) with its per-disc vtable pointer and a zero word.
void Game_InitHyperWeaponCameraManager_C02756(gptr<void> self)
{
    const uint32_t vtable = kData_Vtbl_CSLGHyperWeaponCameraManager;
    field<uint32_t>(self, 4u) = 0u;
    field<uint32_t>(self, 0u) = vtable;
    sceneState(kAddr_Game_InitHyperWeaponCameraManager_C02756, 0xcu, {{3u, vtable}});
}

// orig zettai 0x001bdb58, mugen-1 0x001c0d20, mugen-2 0x001bf5f8, eigou-1 0x001c7f98, eigou-2 0x001c18b8; cluster C02874
// Clears the word at +0x6f0 of the object named by the global pointer; returns zero.
uint32_t Game_ClearGlobalObjectWord6F0_C02874()
{
    const uint32_t base = (kData_GameObjectPtr_C02874_2cca6c + 0x8000u) & 0xffff0000u;
    const uint32_t object = field<uint32_t>(gptr<void>(kData_GameObjectPtr_C02874_2cca6c), 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0x6f0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset = 0xd80u;
#else
    constexpr uint32_t offset = 0xb94u;
#endif
    field<uint32_t>(gptr<void>(object), offset) = 0u;
    sceneState(kAddr_Game_ClearGlobalObjectWord6F0_C02874, 0x0cu,
               {{4u, base}, {3u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object)))}});
    return 0u;
}

// orig zettai 0x001be580, mugen-1 0x001c1750, mugen-2 0x001c0020, eigou-1 0x001c89c8, eigou-2 0x001c22e8; cluster C02910
// Clears +0x188 of the nested object loaded from the global game object; returns zero.
uint32_t Game_ClearNestedObjectWord188_C02910()
{
    const uint32_t base = (kData_GameObjectPtr_C02874_2cca6c + 0x8000u) & 0xffff0000u;
    const uint32_t object = field<uint32_t>(gptr<void>(kData_GameObjectPtr_C02874_2cca6c), 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t nestedOffset = 0x660u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t nestedOffset = 0xc6cu;
#else
    constexpr uint32_t nestedOffset = 0xb00u;
#endif
    const uint32_t nested = field<uint32_t>(gptr<void>(object), nestedOffset);
    field<uint32_t>(gptr<void>(nested), 0x188u) = 0u;
    sceneState(kAddr_Game_ClearNestedObjectWord188_C02910, 0x10u,
               {{3u, base},
                {4u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object)))},
                {5u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(nested)))}});
    return 0u;
}

// orig zettai 0x001bf4b8, mugen-1 0x001c2f40, mugen-2 0x001c0f58, eigou-1 0x001ca4e0, eigou-2 0x001c3ad8; cluster C02961
// Clears the first two words of self.
void Game_ClearWords0And4_C02961(gptr<void> self)
{
    field<uint32_t>(self, 4u) = 0u;
    field<uint32_t>(self, 0u) = 0u;
    sceneState(kAddr_Game_ClearWords0And4_C02961, 4u, {});
}

// orig zettai 0x001d25a0, mugen-1 0x001ea7d0, mugen-2 0x001d4040, eigou-1 0x001f47c0, eigou-2 0x001eb3b0; cluster C03334
// Stores a1 at self+0x5c.
void Game_StoreWord5C_C03334(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0x5cu) = value;
    sceneState(kAddr_Game_StoreWord5C_C03334, 0u, {});
}

// orig zettai 0x001f84c8, mugen-1 0x00211a80, mugen-2 0x001f9f70, eigou-1 0x0021e118, eigou-2 0x002127e0; cluster C03955
// Returns one when the word at +0x74 is non-negative, else zero.
uint32_t Game_IsWord74NonNegative_C03955(gptr<void> self)
{
    sceneState(kAddr_Game_IsWord74NonNegative_C03955, 8u, {});
    return (static_cast<uint32_t>(~field<int32_t>(self, 0x74)) >> 31);
}

GA2_END_DISC_NS
