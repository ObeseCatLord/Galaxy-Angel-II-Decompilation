#include "ga2gen.h"
#include "scene_state.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint32_t gameObjectPointerAddress()
    {
        return kData_GameObjPtr_2cca6c_t30;
    }

    uint32_t sceneVtableAngelSelect()
    {
#if GA2_DISC_IS(ZETTAI)
        return kData_SceneAngelSelectVtable_t30;
#elif GA2_DISC_IS(MUGEN_1)
        return kData_SceneAngelSelectVtable_t30;
#elif GA2_DISC_IS(MUGEN_2)
        return kData_SceneAngelSelectVtable_t30;
#elif GA2_DISC_IS(EIGOU_1)
        return kData_SceneAngelSelectVtable_t30;
#else
        return kData_SceneAngelSelectVtable_t30;
#endif
    }

    uint32_t sceneVtableMovie()
    {
#if GA2_DISC_IS(ZETTAI)
        return kData_SceneMovieVtable_t30;
#elif GA2_DISC_IS(MUGEN_1)
        return kData_SceneMovieVtable_t30;
#elif GA2_DISC_IS(MUGEN_2)
        return kData_SceneMovieVtable_t30;
#elif GA2_DISC_IS(EIGOU_1)
        return kData_SceneMovieVtable_t30;
#else
        return kData_SceneMovieVtable_t30;
#endif
    }

    uint32_t sceneVtableDiscChange()
    {
#if GA2_DISC_IS(MUGEN_1)
        return kData_SceneDiscChangeVtable_t30;
#elif GA2_DISC_IS(MUGEN_2)
        return kData_SceneDiscChangeVtable_t30;
#elif GA2_DISC_IS(EIGOU_1)
        return kData_SceneDiscChangeVtable_t30;
#else
        return kData_SceneDiscChangeVtable_t30;
#endif
    }
}

// orig zettai 0x0014d960, mugen-1 0x00150e88, mugen-2 0x0014e1c8, eigou-1 0x001527a0, eigou-2 0x00151aa0; cluster C01303
// Initialize the title scene's fixed fields, including the vtable word computed by the original LUI/ADDIU pair.
void Game_InitSceneAngelSelect(gptr<void> self)
{
    field<uint32_t>(self, 0x10u) = 0u;
    field<uint32_t>(self, 0x8u) = 0u;
    const uint32_t vtable = sceneVtableAngelSelect();
    field<uint32_t>(self, 0x4u) = vtable;
    field<uint32_t>(self, 0xcu) = 0u; // JR delay-slot store
    sceneState(kAddr_Game_InitSceneAngelSelect, 0x14u, {{2u, vtable}});
}

// orig zettai 0x00153fc0, mugen-1 0x00157ed8, mugen-2 0x001548b8, eigou-1 0x00159e88, eigou-2 0x00158d48; cluster C01387
// Copy three global words to the caller's two output slots and return the third word.
uint32_t Game_CopyPostEffectGlobals(gptr<void> first, gptr<void> second)
{
    const uint32_t firstValue = ::ga2::at<uint32_t>(kData_PostEffectGlobalFirst_t30);
    ::ga2::field<uint32_t>(first, 0u) = firstValue;
    const uint32_t secondValue = ::ga2::at<uint32_t>(kData_PostEffectGlobalSecond_t30);
    ::ga2::field<uint32_t>(second, 0u) = secondValue;
    const uint32_t result = ::ga2::at<uint32_t>(kData_PostEffectGlobalReturn_t30);
    constexpr uint64_t luiBase = (kData_PostEffectGlobalFirst_t30 + 0x8000u) & 0xffff0000u;
    sceneState(kAddr_Game_CopyPostEffectGlobals, 0x1cu,
               {{3u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(firstValue)))},
                {6u, luiBase}, {7u, luiBase}});
    return result;
}

// orig zettai 0x00154270, mugen-1 0x00158188, mugen-2 0x00154b68, eigou-1 0x0015a150, eigou-2 0x00158ff8; cluster C01392
// Set the scene's vtable word from the per-disc LUI/ADDIU result.
void Game_InitSceneMovie(gptr<void> self)
{
    const uint32_t vtable = sceneVtableMovie();
    field<uint32_t>(self, 4u) = vtable;
    sceneState(kAddr_Game_InitSceneMovie, 8u, {{3u, vtable}});
}

// orig mugen-1 0x0015b148, mugen-2 0x001579d8, eigou-1 0x0015d140, eigou-2 0x0015bb78; cluster C01440
// Initialize the disc-change scene's state and vtable fields.
void Game_InitSceneDiscChange(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t stateOffset = 0x44u;
#else
    constexpr uint32_t stateOffset = 0x5cu;
#endif
    const uint32_t vtable = sceneVtableDiscChange();
    field<uint32_t>(self, stateOffset) = 0xffffffffu;
    field<uint32_t>(self, 4u) = vtable;
#if !GA2_DISC_IS(ZETTAI)
    sceneState(kAddr_Game_InitSceneDiscChange, 0x10u,
               {{2u, 0xffffffffffffffffull}, {3u, vtable}});
#endif
}

// orig zettai 0x001741c0, mugen-1 0x0017ed20, mugen-2 0x00175c60, eigou-1 0x00182bb0, eigou-2 0x0017f840; cluster C01970
// Return the global word loaded in the return delay slot.
uint32_t Game_GetSceneSaveLoadGlobalWord()
{
    const uint32_t result = ::ga2::at<uint32_t>(kData_SceneSaveLoadGlobalWord_t30);
    constexpr uint64_t luiBase = (kData_SceneSaveLoadGlobalWord_t30 + 0x8000u) & 0xffff0000u;
    sceneState(kAddr_Game_GetSceneSaveLoadGlobalWord, 4u, {{3u, luiBase}});
    return result;
}

// orig zettai 0x001a07d0, mugen-1 0x001ae478, mugen-2 0x001a2270, eigou-1 0x001b3ef8, eigou-2 0x001af000; cluster C02554
// Store the scene state pair at self+0x60.
void Game_InitSceneState4(gptr<void> self)
{
    const uint32_t p = self.addr + 0x60u;
    at<uint32_t>(p + 0xcu) = 4u;
    at<uint32_t>(p + 0x1cu) = 1u;
    sceneState(kAddr_Game_InitSceneState4, 0x10u,
               {{2u, 4u}, {3u, 1u}, {4u, static_cast<uint64_t>(static_cast<int32_t>(p))}});
}

// orig zettai 0x001a07e8, mugen-1 0x001ae490, mugen-2 0x001a2288, eigou-1 0x001b3f10, eigou-2 0x001af018; cluster C02555
// Store the scene state pair at self+0x60.
void Game_InitSceneState5(gptr<void> self)
{
    const uint32_t p = self.addr + 0x60u;
    at<uint32_t>(p + 0xcu) = 5u;
    at<uint32_t>(p + 0x1cu) = 1u;
    sceneState(kAddr_Game_InitSceneState5, 0x10u,
               {{2u, 5u}, {3u, 1u}, {4u, static_cast<uint64_t>(static_cast<int32_t>(p))}});
}

// orig zettai 0x001fee10, mugen-1 0x002184b0, mugen-2 0x002008b8, eigou-1 0x002250b0, eigou-2 0x00219520; cluster C04062
// Set or clear bit 0x100 at self+0x48 according to the full 64-bit a1 argument.
void Game_SetFlag100(gptr<void> self, int64_t enabled)
{
    uint32_t value = field<uint32_t>(self, 0x48u);
    if (enabled != 0u)
        value |= 0x100u;
    else
        value &= ~0x100u;
    field<uint32_t>(self, 0x48u) = value;
    const auto result = static_cast<uint64_t>(static_cast<int32_t>(value));
    if (enabled)
        sceneState(kAddr_Game_SetFlag100, 0xcu, {{2u, result}});
    else
        sceneState(kAddr_Game_SetFlag100, 0x20u, {{2u, result}, {3u, ~0x100ull}});
}

// orig mugen-1 0x001c1548, eigou-1 0x001c87c0, eigou-2 0x001c20e0; cluster C02899
// Reset the four words in the per-disc object selected through the global game pointer.
uint32_t Game_ResetModelColResCache()
{
    const uint32_t global = at<uint32_t>(gameObjectPointerAddress());
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0xeccu);
#else
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0xce0u);
#endif
    field<uint32_t>(gptr<void>(obj), 0x178u) = 2u;
    field<uint32_t>(gptr<void>(obj), 0x180u) = 0u;
    field<uint32_t>(gptr<void>(obj), 0x174u) = 0u;
    field<uint32_t>(gptr<void>(obj), 0x17cu) = 0u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    sceneState(kAddr_Game_ResetModelColResCache, 0x20u,
               {{3u, static_cast<uint64_t>(static_cast<int32_t>(obj))},
                {4u, static_cast<uint64_t>(static_cast<int32_t>(global))}, {5u, 2u}});
#endif
    return 0u;
}

// orig zettai 0x001be548, mugen-1 0x001c1718, mugen-2 0x001bffe8, eigou-1 0x001c8990, eigou-2 0x001c22b0; cluster C02909
// Set the scene manager's state word at the effective offset shown by each disc's load/store sequence.
uint32_t Game_SetModelColState184()
{
    const uint32_t global = at<uint32_t>(gameObjectPointerAddress());
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0x660u);
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0xc6cu);
#else
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0xb00u);
#endif
    field<uint32_t>(gptr<void>(obj), 0x184u) = 1u;
    sceneState(kAddr_Game_SetModelColState184, 0x14u,
               {{3u, static_cast<uint64_t>(static_cast<int32_t>(obj))},
                {4u, static_cast<uint64_t>(static_cast<int32_t>(global))}, {5u, 1u}});
    return 0u;
}

// orig zettai 0x001be598, mugen-1 0x001c1768, mugen-2 0x001c0038, eigou-1 0x001c89e0, eigou-2 0x001c2300; cluster C02911
// Set the adjacent scene manager state word.
uint32_t Game_SetModelColState188()
{
    const uint32_t global = at<uint32_t>(gameObjectPointerAddress());
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0x660u);
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0xc6cu);
#else
    const uint32_t obj = field<uint32_t>(gptr<void>(global), 0xb00u);
#endif
    field<uint32_t>(gptr<void>(obj), 0x188u) = 1u;
    sceneState(kAddr_Game_SetModelColState188, 0x14u,
               {{3u, static_cast<uint64_t>(static_cast<int32_t>(obj))},
                {4u, static_cast<uint64_t>(static_cast<int32_t>(global))}, {5u, 1u}});
    return 0u;
}

// orig zettai 0x001be1f8, mugen-1 0x001c13a8, mugen-2 0x001bfc98, eigou-1 0x001c8a40, eigou-2 0x001c1f40; cluster C02914
// Set the scene manager's per-disc state word.
uint32_t Game_SetModelColState6F4()
{
    const uint32_t sceneManager = ::ga2::at<uint32_t>(gameObjectPointerAddress());
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::field<uint32_t>(gptr<void>(sceneManager), 0x6f4u) = 1u;
#else
    ::ga2::field<uint32_t>(gptr<void>(sceneManager), 0xb98u) = 1u;
#endif
    sceneState(kAddr_Game_SetModelColState6F4, 0x10u,
               {{3u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sceneManager)))},
                {4u, 1u}});
    return 0u;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x00162ca8; cluster C01590
// Apply or clear bit 0x10 in the selected scene byte, preserving the stock full-width signed bounds test.
void Game_SetSceneByteFlagByIndex(gptr<void> self, int64_t index, int64_t enabled)
{
    const int64_t selected = index < 8 ? index : -1;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != kAddr_Game_SetSceneByteFlagByIndex)
        ctx = nullptr;
    const auto put = [ctx](unsigned reg, uint64_t value)
    {
        if (ctx)
            ::ga2::abi::setScalarReg(ctx->r[reg], value);
    };

    // addiu v1,-1; slti v0,index,8; movn a3,index,v0
    put(3, UINT64_C(0xffffffffffffffff));
    put(2, index < 8 ? 1u : 0u);
    put(7, static_cast<uint64_t>(selected));

    // beq a3,v1 returns before touching memory. In this path the stock body
    // leaves branch_pc and $at unchanged; the JR has no delay-slot effects.
    if (selected == -1)
        return;

    // The beqz delay slot computes sll v0,a3,1 on either branch.
    const uint32_t twice = static_cast<uint32_t>(static_cast<uint32_t>(selected) << 1);
    put(2, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(twice))));

    // addu v0,v0,a3; addu v0,v0,a0; ori at,zero,0x9344; addu v0,at,v0.
    uint32_t offset = twice + static_cast<uint32_t>(selected);
    offset += self.addr;
    const uint32_t address = 0x9344u + offset;
    put(2, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(address))));
    put(1, 0x9344u);

    uint8_t value = ::ga2::at<uint8_t>(address);
    if (enabled != 0)
    {
        // ori v1,v1,0x10; jr at 0x162ce0 with sb in its delay slot.
        value = static_cast<uint8_t>(value | 0x10u);
        put(3, value);
        if (ctx)
            ctx->branch_pc = kAddr_Game_SetSceneByteFlagByIndex + 0x38u;
    }
    else
    {
        // andi v1,v1,0xef; sb; the final JR at 0x162d04 leaves
        // branch_pc from the beqz delay slot (0x162cc0).
        value = static_cast<uint8_t>(value & 0xefu);
        put(3, value);
        if (ctx)
            ctx->branch_pc = kAddr_Game_SetSceneByteFlagByIndex + 0x18u;
    }
    ::ga2::at<uint8_t>(address) = value;
}
#endif

// orig zettai 0x0015a238, mugen-1 0x00160bf0, mugen-2 0x0015bcd8, eigou-2 0x00161668; cluster C06793
// Map the six slot numbers and update their byte flags, preserving the original signed/full-width branch tests.
void Game_SetSceneByteFlagForSlot(gptr<void> self, int64_t slot, int64_t enabled)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int64_t kLow = 8;
    constexpr int64_t kInputBase = 0x33;
    constexpr int64_t kIndexBase = 0x2b;
    constexpr uint32_t kTable = 0x8554u;
#else
    constexpr int64_t kLow = 6;
    constexpr int64_t kInputBase = 0x33;
    constexpr int64_t kIndexBase = 0x2d;
    constexpr uint32_t kTable = 0x89e4u;
#endif
    // Low slots bypass the remap and keep the full argument until the -1 check.
    const uint32_t low = static_cast<uint32_t>(slot);
    const int32_t mapped = static_cast<int32_t>(low - static_cast<uint32_t>(kIndexBase));
    const bool direct = slot < kLow;
    const int64_t index = direct ? slot : (low - static_cast<uint32_t>(kInputBase) < 6u ? mapped : -1);
    if (index == -1)
    {
#if !GA2_DISC_IS(EIGOU_1)
        sceneState(kAddr_Game_SetSceneByteFlagForSlot, 0xcu,
                   {{2u, ~0ull}, {3u, direct}, {5u, ~0ull}, {7u, static_cast<uint64_t>(mapped)}});
#endif
        return;
    }
    const uint32_t address = self.addr + kTable + 3u * static_cast<uint32_t>(index);
    auto &value = at<uint8_t>(address);
    value = enabled ? static_cast<uint8_t>(value | 0x10u) : static_cast<uint8_t>(value & 0xefu);
#if !GA2_DISC_IS(EIGOU_1)
    sceneState(kAddr_Game_SetSceneByteFlagForSlot, enabled ? 0x48u : 0x28u,
               {{1u, kTable}, {2u, static_cast<uint64_t>(static_cast<int32_t>(address))},
                {3u, value}, {5u, static_cast<uint64_t>(index)}, {7u, static_cast<uint64_t>(mapped)}});
#endif
}

GA2_END_DISC_NS
