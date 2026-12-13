// Literal straight-line leaves for milestone leaf 1.
#include "ga2gen.h"
#include "ga2/ee.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    R5900Context *liveContext(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }

    void setWord(R5900Context *ctx, unsigned reg, uint32_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], static_cast<int32_t>(value));
    }

    void setSignedWord(R5900Context *ctx, unsigned reg, int32_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

    void returnAt(R5900Context *ctx, uint32_t entry, uint32_t offset)
    {
        if (ctx)
            ctx->branch_pc = entry + offset;
    }
}

// orig zettai 0x159598, mugen-1 0x15fa70, mugen-2 0x15b038, eigou-1 0x161ad8, eigou-2 0x160490; cluster C01556
// Stores a1 at the per-disc word selected by the LUI/ADDU/SW sequence; the ADDU result remains in at.
void Game_StoreWord_C01556(gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t offset = 0x8b58u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t offset = 0x9db8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0x8b60u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset = 0xaec4u;
#else
    constexpr uint32_t offset = 0x9db8u;
#endif
    field<uint32_t>(self, offset) = value;
    constexpr uint32_t entry = kAddr_Game_StoreWord_C01556;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 1u, self.addr + 0x10000u);
    }
}

// orig zettai 0x1595b0, mugen-1 0x15fa58, mugen-2 0x15b050, eigou-1 0x161af0, eigou-2 0x1604a8; cluster C01557
// Stores a1 at the per-disc word selected by the LUI/ADDU/SW sequence; the ADDU result remains in at.
void Game_StoreWord_C01557(gptr<void> self, uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t offset = 0x8b5cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t offset = 0x9db4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0x8b64u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset = 0xaec8u;
#else
    constexpr uint32_t offset = 0x9dbcu;
#endif
    field<uint32_t>(self, offset) = value;
    constexpr uint32_t entry = kAddr_Game_StoreWord_C01557;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 1u, self.addr + 0x10000u);
    }
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x161b08; cluster C01558
// Stores a1 at the word selected by the LUI/ADDU/SW sequence; the ADDU result remains in at.
void Game_StoreWord_C01558(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0xaeccu) = value;
    constexpr uint32_t entry = kAddr_Game_StoreWord_C01558;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 1u, self.addr + 0x10000u);
    }
}
#endif

// orig zettai 0x17da78, mugen-1 0x188400, mugen-2 0x17f518, eigou-1 0x18d3e8, eigou-2 0x188f20; cluster C02135
// LQ/SQ copy one 16-byte-aligned quadword from self + the disc's immediate to a1.
void Game_CopyQuadwordToOutput_C02135(gptr<void> self, gptr<void> out)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset = 0xa80u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t offset = 0xb60u;
#else
    constexpr uint32_t offset = 0xc60u;
#endif
    const uint32_t source = self.addr + offset;
    const __m128i value = ::ga2::load128(source);
    ::ga2::store128(out.addr, value);
    constexpr uint32_t entry = kAddr_Game_CopyQuadwordToOutput_C02135;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 4u, source);
        ctx->r[25] = value;
    }
}

// orig zettai 0x188980, mugen-1 0x195fb8, mugen-2 0x18a420, eigou-1 0x19b668, eigou-2 0x196b18; cluster C02269
// Loads the object pointer at +0x60 into v0, then stores a1 at pointer +0xe4 in the jr delay slot.
void Game_StoreWordViaPointer60_C02269(gptr<void> self, uint32_t value)
{
    const uint32_t object = field<uint32_t>(self, 0x60u);
    field<uint32_t>(gptr<void>(object), 0xe4u) = value;
    constexpr uint32_t entry = kAddr_Game_StoreWordViaPointer60_C02269;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 2u, object);
        returnAt(ctx, entry, 4u);
    }
}

// orig zettai 0x194e08, mugen-1 0x1a2cb8, mugen-2 0x1968a8, eigou-1 0x1a8210, eigou-2 0x1a3840; cluster C02383
// Returns self + 0x70; ADDIU executes in the jr delay slot.
gptr<void> Game_GetAddressPlus70_C02383(gptr<void> self)
{
    const uint32_t result = self.addr + 0x70u;
    constexpr uint32_t entry = kAddr_Game_GetAddressPlus70_C02383;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 2u, result);
        returnAt(ctx, entry, 0u);
    }
    return gptr<void>(result);
}

// orig zettai 0x194e10, mugen-1 0x1a2cc0, mugen-2 0x1968b0, eigou-1 0x1a8218, eigou-2 0x1a3848; cluster C02384
// Returns the exact single-precision constant moved to f0 before jr.
float Game_GetConstantFloat_C02384()
{
    const float result = ::ga2::floatFromBits(0x418d6b84u);
    constexpr uint32_t entry = kAddr_Game_GetConstantFloat_C02384;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 1u, 0x418d6b84u);
        ctx->f[0] = result;
    }
    return result;
}

// orig zettai 0x19a9d8, mugen-1 0x1a8700, mugen-2 0x19c478, eigou-1 0x1adca0, eigou-2 0x1a9288; cluster C02448
// LQ/SQ copy one 16-byte-aligned quadword from a1 to self + 0x70.
void Game_CopyQuadwordToMember70_C02448(gptr<void> self, gptr<void> source)
{
    const uint32_t destination = self.addr + 0x70u;
    const __m128i value = ::ga2::load128(source.addr);
    ::ga2::store128(destination, value);
    constexpr uint32_t entry = kAddr_Game_CopyQuadwordToMember70_C02448;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 4u, destination);
        ctx->r[25] = value;
    }
}

// orig zettai 0x1d40d0, mugen-1 0x1ec300, mugen-2 0x1d5b70, eigou-1 0x1f62f0, eigou-2 0x1ecee0; cluster C03366
// Empty leaf; only the jr return branch is observable.
void Game_Empty_C03366()
{
}

// orig zettai 0x1d5ba0, mugen-1 0x1edde0, mugen-2 0x1d7648, eigou-1 0x1f7e90, eigou-2 0x1ee9c0; cluster C03389
// Stores f13 at +0x6c, then stores f12 at +0x68 in the jr delay slot.
void Game_StoreFloatPair68_C03389(gptr<void> self, float first, float second)
{
    field<float>(self, 0x6cu) = second;
    field<float>(self, 0x68u) = first;
    constexpr uint32_t entry = kAddr_Game_StoreFloatPair68_C03389;
    returnAt(liveContext(entry), entry, 4u);
}

// orig zettai 0x1da3e8, mugen-1 0x1f2a88, mugen-2 0x1dbe90, eigou-1 0x1fcdc0, eigou-2 0x1f3668; cluster C03506
// AdvMode::CMatEffect vtable slot 2 returns whether the signed word at +0x1c is nonzero.
uint32_t AdvMode_CMatEffect_vfn_2(gptr<void> self)
{
    const uint32_t result = field<int32_t>(self, 0x1cu) != 0 ? 1u : 0u;
    constexpr uint32_t entry = kAddr_AdvMode_CMatEffect_vfn_2;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 2u, result);
        returnAt(ctx, entry, 4u);
    }
    return result;
}

// orig zettai 0x1e5e88, mugen-1 0x1fe568, mugen-2 0x1e7930, eigou-1 0x208da0, eigou-2 0x1ff148; cluster C03693
// Returns the single-precision word at +4; LWC1 executes in the jr delay slot.
float Game_GetFloat4_C03693(gptr<void> self)
{
    const float result = field<float>(self, 4u);
    constexpr uint32_t entry = kAddr_Game_GetFloat4_C03693;
    if (auto *ctx = liveContext(entry))
    {
        ctx->f[0] = result;
        returnAt(ctx, entry, 0u);
    }
    return result;
}

// orig zettai 0x28b518, mugen-1 0x2a77a8, mugen-2 0x28d028, eigou-1 0x2b5658, eigou-2 0x2a8828; cluster C06392
// CLODModel vtable slot 10 returns the word at +4 plus 0x70, with the ADDIU in the jr delay slot.
gptr<void> CLODModel_vfn_10(gptr<void> self)
{
    const uint32_t result = field<uint32_t>(self, 4u) + 0x70u;
    constexpr uint32_t entry = kAddr_CLODModel_vfn_10;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 2u, result);
        returnAt(ctx, entry, 4u);
    }
    return gptr<void>(result);
}

// orig zettai 0x28b528, mugen-1 0x2a77b8, mugen-2 0x28d038, eigou-1 0x2b5668, eigou-2 0x2a8838; cluster C06393
// CLODModel vtable slot 11 returns the word at +4 plus 0x80, with the ADDIU in the jr delay slot.
gptr<void> CLODModel_vfn_11(gptr<void> self)
{
    const uint32_t result = field<uint32_t>(self, 4u) + 0x80u;
    constexpr uint32_t entry = kAddr_CLODModel_vfn_11;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 2u, result);
        returnAt(ctx, entry, 4u);
    }
    return gptr<void>(result);
}

// orig zettai 0x28b5b8, mugen-1 0x2a7848, mugen-2 0x28d0c8, eigou-1 0x2b56f8, eigou-2 0x2a88c8; cluster C06401
// CLODModel vtable slot 19 returns the word at +4 plus 0xf4, with the ADDIU in the jr delay slot.
gptr<void> CLODModel_vfn_19(gptr<void> self)
{
    const uint32_t result = field<uint32_t>(self, 4u) + 0xf4u;
    constexpr uint32_t entry = kAddr_CLODModel_vfn_19;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 2u, result);
        returnAt(ctx, entry, 4u);
    }
    return gptr<void>(result);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x1a23a0, mugen-2 0x1a3e40; cluster C07012
// Loads the pointer at +0x60 into v0 and the float at pointer +0xd4 into f0 in the jr delay slot.
float Game_GetFloatD4ThroughPointer60_C07012(gptr<void> self)
{
    const uint32_t object = field<uint32_t>(self, 0x60u);
    const float result = field<float>(gptr<void>(object), 0xd4u);
    constexpr uint32_t entry = kAddr_Game_GetFloatD4ThroughPointer60_C07012;
    if (auto *ctx = liveContext(entry))
    {
        setWord(ctx, 2u, object);
        ctx->f[0] = result;
        returnAt(ctx, entry, 4u);
    }
    return result;
}
#endif

GA2_END_DISC_NS
