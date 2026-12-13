#include "ga2gen.h"
#include "ga2/leaf_branch.h"

GA2_BEGIN_DISC_NS
namespace
{
    struct GlobalAccess
    {
        uint32_t lui;
        uint32_t address;
    };

#if GA2_DISC_IS(ZETTAI)
    constexpr GlobalAccess kC05038{0x002d0000u, 0x002cfb44u};
    constexpr GlobalAccess kC05039{0x002d0000u, 0x002cfa10u};
    constexpr GlobalAccess kC00825{0x002b0000u, 0x002b6950u};
    constexpr GlobalAccess kC02715{0x007f0000u, 0x007eb7b0u};
    constexpr GlobalAccess kC06939{0x007f0000u, 0x007eb554u};
    constexpr GlobalAccess kC05041{0x002d0000u, 0x002cfa18u};
    constexpr GlobalAccess kC06940{0x007f0000u, 0x007eb554u};
    constexpr GlobalAccess kC07213{0x002d0000u, 0x002cda28u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr GlobalAccess kC05038{0x002f0000u, 0x002ec144u};
    constexpr GlobalAccess kC05039{0x002f0000u, 0x002ec010u};
    constexpr GlobalAccess kC00825{0x002d0000u, 0x002d2e50u};
    constexpr GlobalAccess kC02715{0x00510000u, 0x00509260u};
    constexpr GlobalAccess kC05041{0x002f0000u, 0x002ec018u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr GlobalAccess kC05038{0x002d0000u, 0x002d1644u};
    constexpr GlobalAccess kC05039{0x002d0000u, 0x002d1510u};
    constexpr GlobalAccess kC00825{0x002c0000u, 0x002b8450u};
    constexpr GlobalAccess kC02715{0x007f0000u, 0x007ed440u};
    constexpr GlobalAccess kC06939{0x007f0000u, 0x007ed1e4u};
    constexpr GlobalAccess kC05041{0x002d0000u, 0x002d1518u};
    constexpr GlobalAccess kC06940{0x007f0000u, 0x007ed1e4u};
    constexpr GlobalAccess kC07213{0x002d0000u, 0x002cf548u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr GlobalAccess kC05038{0x00300000u, 0x002fa244u};
    constexpr GlobalAccess kC05039{0x00300000u, 0x002fa110u};
    constexpr GlobalAccess kC00825{0x002e0000u, 0x002e0ed0u};
    constexpr GlobalAccess kC02715{0x00510000u, 0x00517ae8u};
    constexpr GlobalAccess kC05041{0x00300000u, 0x002fa118u};
#elif GA2_DISC_IS(EIGOU_2)
    constexpr GlobalAccess kC05038{0x002f0000u, 0x002ed204u};
    constexpr GlobalAccess kC05039{0x002f0000u, 0x002ed0d0u};
    constexpr GlobalAccess kC00825{0x002d0000u, 0x002d3ed0u};
    constexpr GlobalAccess kC02715{0x00510000u, 0x0050a6e0u};
    constexpr GlobalAccess kC05041{0x002f0000u, 0x002ed0d8u};
#endif

    int32_t loadWord(GlobalAccess access)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[3], access.lui);
        return ::ga2::load<int32_t>(access.address);
    }
}

// orig zettai 0x244888, mugen-1 0x25e488, mugen-2 0x246338, eigou-1 0x26b190, eigou-2 0x25f4f8; cluster C05038
// Stores the low halfword and returns the LUI value.
int32_t Common_StoreGlobalHalfword_C05038(uint32_t value)
{
    recordLeafBranch(kAddr_Common_StoreGlobalHalfword_C05038, 0x4u);
    ::ga2::store<uint16_t>(kC05038.address, static_cast<uint16_t>(value));
    return static_cast<int32_t>(kC05038.lui);
}

// orig zettai 0x244898, mugen-1 0x25e498, mugen-2 0x246348, eigou-1 0x26b1a0, eigou-2 0x25f508; cluster C05039
// Stores the low word and returns the LUI value.
int32_t Common_StoreGlobalWord_C05039(uint32_t value)
{
    recordLeafBranch(kAddr_Common_StoreGlobalWord_C05039, 0x4u);
    ::ga2::store<uint32_t>(kC05039.address, value);
    return static_cast<int32_t>(kC05039.lui);
}

// orig zettai 0x12f340, mugen-1 0x12fbb8, mugen-2 0x12fa00, eigou-1 0x12fd18, eigou-2 0x12fbb8; cluster C00825
// Loads a signed global word and leaves the LUI value in v1.
int32_t Common_LoadGlobalWord_C00825()
{
    recordLeafBranch(kAddr_Common_LoadGlobalWord_C00825, 0x4u);
    return loadWord(kC00825);
}

// orig zettai 0x1abef0, mugen-1 0x1ba1c8, mugen-2 0x1ad990, eigou-1 0x1bfc30, eigou-2 0x1bad60; cluster C02715
// Loads a signed global word and leaves the LUI value in v1.
int32_t Game_LoadGlobalWord_C02715()
{
    recordLeafBranch(kAddr_Game_LoadGlobalWord_C02715, 0x4u);
    return loadWord(kC02715);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x188110, mugen-2 0x189bb0; cluster C06939
// Loads a signed global word and leaves the LUI value in v1.
int32_t Game_LoadGlobalWord_C06939()
{
    recordLeafBranch(kAddr_Game_LoadGlobalWord_C06939, 0x4u);
    return loadWord(kC06939);
}
#endif

// orig zettai 0x2448c8, mugen-1 0x25e4c8, mugen-2 0x246378, eigou-1 0x26b1d0, eigou-2 0x25f538; cluster C05041
// Stores the low word and returns the LUI value.
int32_t Common_StoreGlobalWord_C05041(uint32_t value)
{
    recordLeafBranch(kAddr_Common_StoreGlobalWord_C05041, 0x4u);
    ::ga2::store<uint32_t>(kC05041.address, value);
    return static_cast<int32_t>(kC05041.lui);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x188120, mugen-2 0x189bc0; cluster C06940
// Stores the low word and returns the LUI value.
int32_t Game_StoreGlobalWord_C06940(uint32_t value)
{
    recordLeafBranch(kAddr_Game_StoreGlobalWord_C06940, 0x4u);
    ::ga2::store<uint32_t>(kC06940.address, value);
    return static_cast<int32_t>(kC06940.lui);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1ddf40, mugen-2 0x1df9e8; cluster C07213
// Stores the low word and returns the LUI value.
int32_t Game_StoreGlobalWord_C07213(uint32_t value)
{
    recordLeafBranch(kAddr_Game_StoreGlobalWord_C07213, 0x4u);
    ::ga2::store<uint32_t>(kC07213.address, value);
    return static_cast<int32_t>(kC07213.lui);
}
#endif

GA2_END_DISC_NS
