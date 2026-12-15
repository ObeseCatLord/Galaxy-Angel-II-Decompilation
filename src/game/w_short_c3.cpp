// Literal standalone leaves from milestone C3.
#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kMinusOneBits = 0xbf800000u;
    R5900Context *entryCtx(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }
    uint64_t reg64(const R5900Context &ctx, unsigned n)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n]));
    }
    uint32_t reg32(const R5900Context &ctx, unsigned n)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[n]));
    }
    void putReg(R5900Context *ctx, unsigned n, uint64_t value)
    {
        if (ctx)
            ::ga2::abi::setScalarReg(ctx->r[n], value);
    }
    void putWord(R5900Context *ctx, unsigned n, uint32_t value)
    {
        putReg(ctx, n, static_cast<int64_t>(static_cast<int32_t>(value)));
    }
    void finishAt(R5900Context *ctx, uint32_t entry, uint32_t jrOffset)
    {
        if (ctx)
        {
            ctx->branch_pc = entry + jrOffset;
            ctx->in_delay_slot = false;
        }
    }
    void finishBranch(R5900Context *ctx, uint32_t entry, uint32_t branchOffset)
    {
        if (ctx)
        {
            ctx->branch_pc = entry + branchOffset;
            ctx->in_delay_slot = false;
        }
    }
}

// orig zettai 0x1e80a8, mugen-1 0x200788, mugen-2 0x1e9b50, eigou-1 0x20b178, eigou-2 0x201388; cluster C03730
// Copies three single-precision words; the final store is the JR delay slot.
void ShortC3_C03730(::ga2::gptr<const void> source, ::ga2::gptr<void> destination)
{
    auto *ctx = entryCtx(kAddr_ShortC3_C03730);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t xOff = 0x4cu, yOff = 0x5cu, zOff = 0x60u;
#else
    constexpr uint32_t xOff = 0x48u, yOff = 0x58u, zOff = 0x5cu;
#endif
    const float x = ::ga2::load<float>(source.addr + xOff);
    const float y = ::ga2::load<float>(source.addr + yOff);
    const float z = ::ga2::load<float>(source.addr + zOff);
    ::ga2::store<float>(destination.addr, x);
    ::ga2::store<float>(destination.addr + 4u, y);
    ::ga2::store<float>(destination.addr + 8u, z);
    if (ctx)
    {
        ctx->f[0] = z;
        ctx->f[1] = y;
        finishAt(ctx, kAddr_ShortC3_C03730, 0x14u);
    }
}

// orig zettai 0x1d5e08, mugen-1 0x1ee048, mugen-2 0x1d78b0, eigou-1 0x1f80f8, eigou-2 0x1eec28; cluster C03398
// Two-entry checked lookup. Out-of-range indices retain the scaled address in v1 and return -1.
int32_t ShortC3_C03398(::ga2::gptr<const void> base, uint64_t index)
{
    auto *ctx = entryCtx(kAddr_ShortC3_C03398);
    const int32_t scaled = static_cast<int32_t>(static_cast<uint32_t>(index) << 2);
    const uint32_t slot = base.addr + static_cast<uint32_t>(scaled);
    const bool inRange = index < 2u;
    uint32_t pointer = slot;
    int32_t result = -1;
    if (inRange)
    {
        pointer = ::ga2::load<uint32_t>(slot + 0x94u);
        if (pointer)
            result = ::ga2::load<int32_t>(pointer + 0x54u);
    }
    if (ctx)
    {
        putReg(ctx, 5, inRange ? 1u : 0u);
        putWord(ctx, 2, static_cast<uint32_t>(result));
        putWord(ctx, 3, pointer);
        finishBranch(ctx, kAddr_ShortC3_C03398, inRange && pointer != 0u ? 0x18u : 0x0cu);
    }
    return result;
}

// orig zettai 0x1ee340, mugen-1 0x207370, mugen-2 0x1efdf8, eigou-1 0x213690, eigou-2 0x2080b0; cluster C03812
// The mode gate controls the status write; the pointer operand arrives in t0.
int32_t ShortC3_C03812(::ga2::gptr<void> object, uint64_t unusedA1, uint64_t unusedA2, int32_t mode)
{
    (void)unusedA1;
    (void)unusedA2;
    auto *ctx = entryCtx(kAddr_ShortC3_C03812);
    const uint32_t stateAddr = ::ga2::g_env.ctx ? reg32(*::ga2::g_env.ctx, 8) : 0u;
    bool stateNonzero = false;
    int32_t result = 4;
    if (mode == 1)
    {
        const int32_t state = ::ga2::load<int32_t>(stateAddr);
        stateNonzero = state != 0;
        const uint32_t value = state ? 3u : 0u;
        ::ga2::store<uint32_t>(object.addr + 0xbcu, value);
        result = 0;
    }
    if (ctx)
    {
        putWord(ctx, 3, 1u);
        putWord(ctx, 2, static_cast<uint32_t>(result));
        const uint32_t branchOffset = mode != 1 ? 0x04u : (stateNonzero ? 0x10u : 0x18u);
        finishBranch(ctx, kAddr_ShortC3_C03812, branchOffset);
    }
    return result;
}

// orig eigou-1 0x1f0010; cluster C03267
#if GA2_DISC_IS(EIGOU_1)
uint64_t ShortC3_C03267()
{
    auto *ctx = entryCtx(kAddr_ShortC3_C03267);
    putReg(ctx, 2, 0u);
    finishAt(ctx, kAddr_ShortC3_C03267, 0u);
    return 0;
}
#endif

// orig zettai 0x1ef410, mugen-1 0x2084e0, mugen-2 0x1f0ec8, eigou-1 0x214a78, eigou-2 0x209240; cluster C03835
// Tracks a zero/nonzero state and clears the associated field when transitioning on.
int32_t ShortC3_C03835(::ga2::gptr<void> object, uint64_t unusedA1, uint64_t unusedA2, int32_t mode)
{
    (void)unusedA1;
    (void)unusedA2;
    auto *ctx = entryCtx(kAddr_ShortC3_C03835);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t stateOff = 0x114u, clearOff = 0x118u;
#else
    constexpr uint32_t stateOff = 0xf0u, clearOff = 0xf4u;
#endif
    uint32_t v1 = 1u;
    int32_t result = 4;
    bool incoming = false, same = false;
    if (mode == 1)
    {
        const uint32_t stateAddr = ::ga2::g_env.ctx ? reg32(*::ga2::g_env.ctx, 8) : 0u;
        incoming = ::ga2::load<int32_t>(stateAddr) != 0;
        v1 = ::ga2::load<uint32_t>(object.addr + stateOff);
        same = static_cast<uint64_t>(incoming ? 1u : 0u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v1)));
        if (same)
        {
            result = 0;
        }
        else
        {
            if (incoming)
                ::ga2::store<uint32_t>(object.addr + clearOff, 0u);
            ::ga2::store<uint32_t>(object.addr + stateOff, incoming ? 1u : 0u);
            result = 0;
        }
    }
    if (ctx)
    {
        putWord(ctx, 3, v1);
        putWord(ctx, 2, static_cast<uint32_t>(result));
        const uint32_t branchOffset = mode != 1 ? 0x04u : (same ? 0x18u : (incoming ? 0x20u : 0x04u));
        finishBranch(ctx, kAddr_ShortC3_C03835, branchOffset);
    }
    return result;
}

// orig mugen-1 0x1f03b8, eigou-1 0x1fa548, eigou-2 0x1f0f98; cluster C03435
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int32_t ShortC3_C03435(::ga2::gptr<const void> object)
{
    auto *ctx = entryCtx(kAddr_ShortC3_C03435);
    const int32_t result = ::ga2::load<int32_t>(object.addr + 8u);
    putWord(ctx, 2, static_cast<uint32_t>(result));
    finishAt(ctx, kAddr_ShortC3_C03435, 0u);
    return result;
}
#endif

// orig zettai 0x28f640, mugen-1 0x2abba0, mugen-2 0x291150, eigou-1 0x2b9be8, eigou-2 0x2acc20; cluster C06469
uint64_t ShortC3_C06469()
{
    auto *ctx = entryCtx(kAddr_ShortC3_C06469);
    putReg(ctx, 2, 0u);
    finishAt(ctx, kAddr_ShortC3_C06469, 0u);
    return 0;
}

// orig zettai 0x205ee8, mugen-1 0x21f618, mugen-2 0x207990, eigou-1 0x22c2d0, eigou-2 0x220688; cluster C04197
// This is intentionally not translated: the stock loop can yield at its backedge checkpoint.

// orig zettai 0x1e80c8, mugen-1 0x2007a8, mugen-2 0x1e9b70, eigou-1 0x20b198, eigou-2 0x2013a8; cluster C03731
// Initializes the model record from three source floats and fixed zero/-1 fields.
void ShortC3_C03731(::ga2::gptr<void> destination, ::ga2::gptr<const void> source)
{
    auto *ctx = entryCtx(kAddr_ShortC3_C03731);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t xOff = 0x5cu, yOff = 0x60u, zOff = 0x4cu;
    constexpr uint32_t minusOff = 0x48u, clearX = 0x64u, clearY = 0x68u;
    constexpr uint32_t clearA = 0x78u, clearB = 0x50u, clearC = 0x54u, clearD = 0x58u;
    constexpr uint32_t clearE = 0x6cu, clearF = 0x70u, clearDelay = 0x74u;
#else
    constexpr uint32_t xOff = 0x58u, yOff = 0x5cu, zOff = 0x48u;
    constexpr uint32_t minusOff = 0x44u, clearX = 0x60u, clearY = 0x64u;
    constexpr uint32_t clearA = 0x74u, clearB = 0x4cu, clearC = 0x50u, clearD = 0x54u;
    constexpr uint32_t clearE = 0x68u, clearF = 0x6cu, clearDelay = 0x70u;
#endif
    const float x = ::ga2::load<float>(source.addr + 4u);
    ::ga2::store<float>(destination.addr + xOff, x);
    const float y = ::ga2::load<float>(source.addr + 8u);
    ::ga2::store<uint32_t>(destination.addr + clearX, 0u);
    ::ga2::store<float>(destination.addr + yOff, y);
    ::ga2::store<uint32_t>(destination.addr + clearY, 0u);
    const float z = ::ga2::load<float>(source.addr);
    ::ga2::store<uint32_t>(destination.addr + minusOff, kMinusOneBits);
    ::ga2::store<float>(destination.addr + zOff, z);
    ::ga2::store<uint32_t>(destination.addr + clearA, 0u);
    ::ga2::store<uint32_t>(destination.addr + clearB, 0u);
    ::ga2::store<uint32_t>(destination.addr + clearC, 0u);
    ::ga2::store<uint32_t>(destination.addr + clearD, 0u);
    ::ga2::store<uint32_t>(destination.addr + clearE, 0u);
    ::ga2::store<uint32_t>(destination.addr + clearF, 0u);
    ::ga2::store<uint32_t>(destination.addr + clearDelay, 0u);
    if (ctx)
    {
        putWord(ctx, 1, 0xbf800000u);
        ctx->f[0] = z;
        ctx->f[1] = y;
        std::memcpy(&ctx->f[2], &kMinusOneBits, sizeof(uint32_t));
        finishAt(ctx, kAddr_ShortC3_C03731, 0x44u);
    }
}

// orig eigou-1 0x182b40; cluster C01968
#if GA2_DISC_IS(EIGOU_1)
uint32_t ShortC3_C01968(::ga2::gptr<const void> object)
{
    auto *ctx = entryCtx(kAddr_ShortC3_C01968);
    const uint32_t result = ::ga2::load<uint32_t>(object.addr + 0xb50u) == 0u ? 1u : 0u;
    putWord(ctx, 2, result);
    finishAt(ctx, kAddr_ShortC3_C01968, 4u);
    return result;
}
#endif

// orig zettai 0x165cc8, mugen-1 0x1702c8, mugen-2 0x167768, eigou-1 0x173f98, eigou-2 0x170de8; cluster C01745
// Selects one of four per-disc words; its original JR path is part of the direct-call state.
void ShortC3_C01745(::ga2::gptr<void> object, int64_t index, int64_t value)
{
    auto *ctx = entryCtx(kAddr_ShortC3_C01745);
    const uint32_t truth = value != 0 ? 1u : 0u;
    uint32_t result = 0u;
    uint32_t branch = 0x10u;
    uint32_t jr = 0x40u;
    int32_t offset = -1;
    if (static_cast<int64_t>(index) == 5)
    {
        result = 5u; branch = 0x04u; jr = 0x60u; offset = 0xcu;
    }
    else if (static_cast<int64_t>(index) < 6)
    {
        result = 4u;
        if (index == 4)
        {
            jr = 0x58u; offset = 0x8;
        }
        else
            jr = 0x24u;
    }
    else if (static_cast<int64_t>(index) == 6)
    {
        result = 7u; branch = 0x30u; jr = 0x48u; offset = 0x0;
    }
    else if (static_cast<int64_t>(index) == 7)
    {
        result = 7u; branch = 0x30u; jr = 0x50u; offset = 0x4;
    }
    else if (index >= 6)
    {
        result = 7u; branch = 0x30u;
    }
    if (offset >= 0)
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr int32_t baseOffset = 0xc5cu;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr int32_t baseOffset = 0xe48;
#else
        constexpr int32_t baseOffset = 0x7a4;
#endif
        ::ga2::store<uint32_t>(object.addr + static_cast<uint32_t>(baseOffset + offset), truth);
    }
    putWord(ctx, 2, result);
    putReg(ctx, 6, truth);
    finishBranch(ctx, kAddr_ShortC3_C01745, offset >= 0 ? jr : branch);
}

// orig eigou-1 0x214b08; cluster C03838
#if GA2_DISC_IS(EIGOU_1)
int32_t ShortC3_C03838(::ga2::gptr<void> object, uint64_t unusedA1, uint64_t unusedA2, int32_t mode)
{
    (void)unusedA1;
    (void)unusedA2;
    auto *ctx = entryCtx(kAddr_ShortC3_C03838);
    int32_t result = 4;
    if (mode == 1)
    {
        const uint32_t inputAddr = ::ga2::g_env.ctx ? reg32(*::ga2::g_env.ctx, 8) : 0u;
        const int32_t input = ::ga2::load<int32_t>(inputAddr);
        const float converted = static_cast<float>(input);
        const float out = ::ga2::fdivS(converted, 1000.0f);
        ::ga2::store<uint32_t>(object.addr + 0x130u, 1u);
        ::ga2::store<uint8_t>(object.addr + 0xd4u, 0u);
        ::ga2::store<uint32_t>(object.addr + 0xe8u, 0u);
        ::ga2::store<uint32_t>(object.addr + 0xd8u, 0u);
        ::ga2::store<uint32_t>(object.addr + 0xdcu, 0u);
        ::ga2::store<uint32_t>(object.addr + 0xe0u, 0u);
        ::ga2::store<uint32_t>(object.addr + 0xe4u, 0u);
        ::ga2::store<float>(object.addr + 0xd0u, out);
        ::ga2::store<float>(object.addr + 0x134u, out);
        result = 0;
        if (ctx)
        {
            putWord(ctx, 1, 0x447a0000u);
            ctx->f[0] = out;
            ctx->f[1] = 1000.0f;
        }
    }
    if (ctx)
    {
        putWord(ctx, 3, 1u);
        putWord(ctx, 2, static_cast<uint32_t>(result));
        finishBranch(ctx, kAddr_ShortC3_C03838, 0x04u);
    }
    return result;
}
#endif

GA2_END_DISC_NS
