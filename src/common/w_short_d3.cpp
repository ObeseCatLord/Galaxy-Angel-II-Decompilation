#include "ga2gen.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    R5900Context *entryCtx(uint32_t entry)
    {
        auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry ? ctx : nullptr;
    }
    uint64_t reg64(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
    }
    uint32_t reg32(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[r]));
    }
    void set64(R5900Context *ctx, unsigned r, uint64_t v)
    {
        if (ctx)
            ::ga2::abi::setScalarReg(ctx->r[r], v);
    }
    void set32(R5900Context *ctx, unsigned r, uint32_t v)
    {
        set64(ctx, r, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))));
    }
    void setBranch(R5900Context *ctx, uint32_t entry, uint32_t off)
    {
        if (ctx)
        {
            ctx->branch_pc = entry + off;
            ctx->in_delay_slot = false;
        }
    }
}

// orig zettai 0x112ab0, mugen-1 0x112b18, mugen-2 0x112b30, eigou-1 0x112b18, eigou-2 0x112b18; cluster C00295
// Clamps the signed cursor to the active extent when the object's enable word is nonzero.
void ShortD3_C00295(::ga2::gptr<void> object, int64_t delta)
{
    auto *ctx = entryCtx(kAddr_ShortD3_C00295);
    const uint32_t base = object.addr;
    int32_t v0 = ::ga2::load<int32_t>(base + 0x14u);
    const bool enabled = v0 != 0;
    int32_t a0 = 0;
    int32_t v1 = 0;
    int32_t a1 = 0;
    if (enabled)
    {
        v1 = ::ga2::load<int32_t>(base + 0x10u);
        const int32_t end = ::ga2::load<int32_t>(base + 0x24u);
        a1 = ::ga2::load<int32_t>(base + 0x28u);
        v0 = static_cast<int32_t>(static_cast<uint32_t>(end) - static_cast<uint32_t>(v1));
        a0 = v0 < 0 ? 1 : 0;
        a1 = static_cast<int32_t>(static_cast<uint32_t>(a1) + static_cast<uint32_t>(delta));
        if (a0)
            v0 = 0;
        v1 = a1 < v0 ? 1 : 0;
        if (v1)
            v0 = a1;
        a0 = v0 < 0 ? 1 : 0;
        if (a0)
            v0 = 0;
        ::ga2::store<uint32_t>(base + 0x28u, static_cast<uint32_t>(v0));
    }
    if (ctx)
    {
        set64(ctx, 6, reg64(*ctx, 4));
        set64(ctx, 7, static_cast<uint64_t>(delta));
        set32(ctx, 2, static_cast<uint32_t>(v0));
        if (enabled)
        {
            set32(ctx, 3, static_cast<uint32_t>(v1));
            set32(ctx, 4, static_cast<uint32_t>(a0));
            set32(ctx, 5, static_cast<uint32_t>(a1));
        }
        setBranch(ctx, kAddr_ShortD3_C00295, 8u);
    }
}

// orig zettai 0x117178, mugen-1 0x117250, mugen-2 0x1171f8, eigou-1 0x117250, eigou-2 0x117250; cluster C00400
// Copies the model's scalar fields in stock load/store order, including the final JR delay-slot store.
void ShortD3_C00400(::ga2::gptr<void> destination, ::ga2::gptr<const void> source)
{
    auto *ctx = entryCtx(kAddr_ShortD3_C00400);
    const uint32_t a0 = destination.addr, a1 = source.addr;
    const uint32_t v1 = a1 + 0x70u, a2 = a1 + 0x80u;
    float f0 = ::ga2::load<float>(v1);
    ::ga2::store<float>(a0 + 0x70u, f0);
    int32_t v0 = ::ga2::load<int32_t>(a1 + 0x64u);
    ::ga2::store<int32_t>(a0 + 0x64u, v0);
    f0 = ::ga2::load<float>(v1 + 4u);
    ::ga2::store<float>(a0 + 0x74u, f0);
    v0 = ::ga2::load<int32_t>(a1 + 0x68u);
    ::ga2::store<int32_t>(a0 + 0x68u, v0);
    f0 = ::ga2::load<float>(v1 + 8u);
    ::ga2::store<float>(a0 + 0x78u, f0);
    v0 = ::ga2::load<int32_t>(a1 + 0xd0u);
    ::ga2::store<int32_t>(a0 + 0xd0u, v0);
    f0 = ::ga2::load<float>(v1 + 0xcu);
    ::ga2::store<float>(a0 + 0x7cu, f0);
    float f1 = ::ga2::load<float>(a2);
    ::ga2::store<float>(a0 + 0x80u, f1);
    f0 = ::ga2::load<float>(a2 + 4u);
    ::ga2::store<float>(a0 + 0x84u, f0);
    f1 = ::ga2::load<float>(a2 + 8u);
    ::ga2::store<float>(a0 + 0x88u, f1);
    f0 = ::ga2::load<float>(a2 + 0xcu);
    ::ga2::store<float>(a0 + 0x8cu, f0);
    if (ctx)
    {
        set32(ctx, 3, v1);
        set32(ctx, 6, a2);
        set32(ctx, 2, static_cast<uint32_t>(v0));
        ctx->f[0] = f0;
        ctx->f[1] = f1;
        setBranch(ctx, kAddr_ShortD3_C00400, 0x5cu);
    }
}

// orig zettai 0x12c970, mugen-1 0x12d1e8, mugen-2 0x12d030, eigou-1 0x12d348, eigou-2 0x12d1e8; cluster C00775
// Unlinks the current node and optionally links a new node; the no-change JR preserves incoming branch_pc.
void ShortD3_C00775(::ga2::gptr<void> object, uint64_t next)
{
    auto *ctx = entryCtx(kAddr_ShortD3_C00775);
    const uint32_t self = object.addr;
    const uint32_t current = ::ga2::load<uint32_t>(self + 0x80u);
    uint32_t v0 = 0;
    bool wroteV0 = false;
    if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(current))) != next)
    {
        if (current != 0u)
        {
            v0 = ::ga2::load<uint32_t>(self + 0x84u);
            wroteV0 = true;
            ::ga2::store<uint32_t>(current + 0x88u, v0);
            ::ga2::store<uint32_t>(self + 0x84u, 0u);
        }
        ::ga2::store<uint32_t>(self + 0x80u, static_cast<uint32_t>(next));
        if (next != 0u)
        {
            const uint32_t nextAddr = static_cast<uint32_t>(next);
            v0 = ::ga2::load<uint32_t>(nextAddr + 0x88u);
            wroteV0 = true;
            ::ga2::store<uint32_t>(self + 0x84u, v0);
            ::ga2::store<uint32_t>(nextAddr + 0x88u, self);
        }
        ::ga2::store<uint32_t>(self + 0x8cu, 0u);
    }
    if (ctx)
    {
        set32(ctx, 3, current);
        if (wroteV0)
            set32(ctx, 2, v0);
        if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(current))) != next)
            setBranch(ctx, kAddr_ShortD3_C00775, 0x20u);
    }
}

// orig zettai 0x138618, mugen-1 0x139190, mugen-2 0x138e40, eigou-1 0x1392f0, eigou-2 0x139ea8; cluster C00973
// Reads the disc-specific status word and returns its least significant bit.
uint32_t ShortD3_C00973()
{
    auto *ctx = entryCtx(kAddr_ShortD3_C00973);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t address = 0x002bcaa0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t address = 0x002d8fa0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t address = 0x002be5a0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t address = 0x002e7020u;
#else
    constexpr uint32_t address = 0x002da020u;
#endif
    const uint32_t value = ::ga2::load<uint32_t>(address) & 1u;
    if (ctx)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        set32(ctx, 3, 0x002c0000u);
#else
        set32(ctx, 3, 0x002e0000u);
#endif
        set64(ctx, 2, value);
        setBranch(ctx, kAddr_ShortD3_C00973, 8u);
    }
    return value;
}

// orig mugen-1 0x23a900, eigou-1 0x247600, eigou-2 0x23b970; cluster C04519
// Stores whether either input word is nonzero and returns a 64-bit zero.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
uint64_t ShortD3_C04519(uint64_t unusedA0, ::ga2::gptr<uint32_t> output,
                        ::ga2::gptr<const int32_t> first, ::ga2::gptr<const int32_t> second)
{
    (void)unusedA0;
    auto *ctx = entryCtx(kAddr_ShortD3_C04519);
    const int32_t x = ::ga2::load<int32_t>(first.addr);
    uint32_t v1 = 0;
    if (x != 0)
        v1 = 1;
    else if (::ga2::load<int32_t>(second.addr) != 0)
        v1 = 1;
    ::ga2::store<uint32_t>(output.addr, v1);
    if (ctx)
    {
        set32(ctx, 3, v1);
        set64(ctx, 2, 0u);
        setBranch(ctx, kAddr_ShortD3_C04519, 0x20u);
    }
    return 0;
}
#endif

// orig zettai 0x284800, mugen-1 0x2a0598, mugen-2 0x2862c0, eigou-1 0x2ad318, eigou-2 0x2a1618; cluster C06205
// The stock body is a bare JR with no delay instruction; it leaves branch_pc and all guest registers untouched.
void ShortD3_C06205() {}

// orig zettai 0x1270d0, mugen-2 0x127150; cluster C06697
// Classifies one of four indexed voice records, preserving the no-delay return paths.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
int32_t ShortD3_C06697(::ga2::gptr<const void> object, uint64_t id)
{
    auto *ctx = entryCtx(kAddr_ShortD3_C06697);
    const uint32_t slot = static_cast<uint32_t>(id & 0xffu);
    uint32_t a2 = slot < 4u ? 1u : 0u;
    uint32_t v0 = 0u, v1 = slot;
    uint32_t a0 = 0u;
    uint32_t branch = 8u;
    bool wroteA0 = false;
    if (id != 0u && a2 != 0u)
    {
        const uint32_t offset = ((slot * 9u) << 3) + 0xa0u;
        v0 = object.addr + offset;
        v1 = ::ga2::load<uint32_t>(v0 + 0x10u);
        if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v1))) != id)
        {
            v0 = 0u;
            branch = 0x30u;
        }
        else
        {
            v1 = ::ga2::load<uint32_t>(v0 + 8u);
            a0 = v1 & 1u;
            wroteA0 = true;
            v1 &= 2u;
            branch = 0x44u;
            if (v1 != 0u)
                v0 = 3u;
            else
            {
                v0 = a0 << 1;
                branch = 0x4cu;
            }
        }
    }
    if (ctx)
    {
        set32(ctx, 3, v1);
        set64(ctx, 2, v0);
        if (wroteA0)
            set64(ctx, 4, a0);
        set64(ctx, 6, a2);
        setBranch(ctx, kAddr_ShortD3_C06697, branch);
    }
    return static_cast<int32_t>(v0);
}
#endif

// orig zettai 0x1034e0, mugen-1/eigou-1/eigou-2 0x103540, mugen-2 0x103568; cluster C00051
// Searches the eight-byte records backwards, with the stock taken-BNE checkpoint at the sentinel test.
int32_t ShortD3_C00051(::ga2::gptr<void> object, int64_t key)
{
    auto *ctx = entryCtx(kAddr_ShortD3_C00051);
    uint32_t frameSp;
    uint32_t listStart;
    uint32_t cursor;
    uint64_t liveKey = static_cast<uint64_t>(key);
    uint32_t boundaryPointer = 0;
    uint32_t tempPointer = 0;
    uint32_t candidate = 0;
    uint32_t result = 0;
    uint32_t adjustedObject = object.addr + 0x14u;

    if (ctx)
    {
        adjustedObject = reg32(*ctx, 4) + 0x14u;
        liveKey = reg64(*ctx, 5);
        frameSp = reg32(*ctx, 29) - 0x30u;
        set32(ctx, 4, adjustedObject);
        set32(ctx, 29, frameSp);
        boundaryPointer = ::ga2::load<uint32_t>(adjustedObject + 8u);
        listStart = ::ga2::load<uint32_t>(adjustedObject + 4u);
        tempPointer = frameSp + 0x10u;
        cursor = boundaryPointer;
        set32(ctx, 6, boundaryPointer);
        set32(ctx, 7, tempPointer);
        set32(ctx, 2, listStart);
        set32(ctx, 3, boundaryPointer);
        ::ga2::store<uint32_t>(tempPointer, listStart);
        ::ga2::store<uint32_t>(frameSp + 0x20u, boundaryPointer);
        ::ga2::store<uint32_t>(frameSp, boundaryPointer); // BEQ delay-slot SW.
        if (boundaryPointer == listStart)
        {
            result = 0;
            setBranch(ctx, kAddr_ShortD3_C00051, 0x64u);
            set64(ctx, 2, 0u);
            set32(ctx, 29, frameSp + 0x30u);
            ctx->pc = static_cast<uint32_t>(reg32(*ctx, 31));
            return 0;
        }
        set32(ctx, 6, tempPointer); // a2 = a3 for the sentinel load.
        for (;;)
        {
            ctx = ::ga2::g_env.ctx;
            if (!ctx)
                return static_cast<int32_t>(result);
            frameSp = reg32(*ctx, 29);
            liveKey = reg64(*ctx, 5);
            tempPointer = reg32(*ctx, 6);
            cursor = ::ga2::load<uint32_t>(frameSp);
            candidate = cursor - 8u;
            set32(ctx, 3, cursor);
            set32(ctx, 4, candidate);
            result = ::ga2::load<uint32_t>(candidate + 4u);
            set32(ctx, 2, result);
            // bne's delay slot sets v1 to the candidate on both outcomes.
            set64(ctx, 3, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(candidate))));
            if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(result))) == liveKey)
            {
                result = ::ga2::load<uint32_t>(candidate);
                set32(ctx, 2, result);
                setBranch(ctx, kAddr_ShortD3_C00051, 0x64u);
                set32(ctx, 29, frameSp + 0x30u);
                ctx->pc = static_cast<uint32_t>(reg32(*ctx, 31));
                return static_cast<int32_t>(result);
            }

            // The second load is from the saved start cursor; BNE's delay slot stores candidate.
            const uint32_t start = ::ga2::load<uint32_t>(tempPointer);
            set32(ctx, 2, start);
            ::ga2::store<uint32_t>(frameSp, candidate);
            if (candidate == start)
            {
                result = 0;
                set32(ctx, 2, 0u);
                setBranch(ctx, kAddr_ShortD3_C00051, 0x64u);
                set32(ctx, 29, frameSp + 0x30u);
                ctx->pc = static_cast<uint32_t>(reg32(*ctx, 31));
                return 0;
            }

            ctx->branch_pc = kAddr_ShortD3_C00051 + 0x58u;
            ctx->in_delay_slot = false;
            ctx->pc = kAddr_ShortD3_C00051 + 0x30u;
            if (::ga2::g_env.runtime)
                ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
            if (!ctx)
                return static_cast<int32_t>(result);
            // Stock resumes at +0x30. Reload all values live across the checkpoint.
            frameSp = reg32(*ctx, 29);
            liveKey = reg64(*ctx, 5);
            tempPointer = reg32(*ctx, 6);
        }
    }

    // Ordinary typed C++ call: same bounded backwards walk without guest checkpoint state.
    frameSp = 0;
    boundaryPointer = ::ga2::load<uint32_t>(adjustedObject + 8u);
    listStart = ::ga2::load<uint32_t>(adjustedObject + 4u);
    cursor = boundaryPointer;
    while (cursor != listStart)
    {
        candidate = cursor - 8u;
        const uint32_t candidateKey = ::ga2::load<uint32_t>(candidate + 4u);
        if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(candidateKey))) == liveKey)
            return static_cast<int32_t>(::ga2::load<uint32_t>(candidate));
        if (candidate == listStart)
            return 0;
        cursor = candidate;
    }
    return 0;
}

// orig zettai 0x138570, mugen-1 0x1390e8, mugen-2 0x138d98, eigou-1 0x139248, eigou-2 0x139e00; cluster C00972
// Computes the global rounded-size expression with the guest's signed three-operand MULT and stack temporaries.
int32_t ShortD3_C00972()
{
    auto *ctx = entryCtx(kAddr_ShortD3_C00972);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t global = 0x002bcca0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t global = 0x002d91a0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t global = 0x002be7a0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t global = 0x002e7220u;
#else
    constexpr uint32_t global = 0x002da248u;
#endif
    const uint32_t rawA1 = ::ga2::load<uint32_t>(global + 0x1d8u);
    const uint32_t rawA0 = ::ga2::load<uint32_t>(global + 0x1dcu);
    const uint32_t rawV1 = ::ga2::load<uint32_t>(global + 0x1c0u);
    const uint32_t rawA2 = ::ga2::load<uint32_t>(global + 0x1d4u);
    const uint32_t roundedA1 = (rawA1 + 0x3ffu) >> 10;
    const int64_t product = static_cast<int64_t>(static_cast<int32_t>(roundedA1)) *
                            static_cast<int64_t>(static_cast<int32_t>(rawA0));
    const uint32_t productLow = static_cast<uint32_t>(product);
    const uint32_t roundedV1 = ((rawV1 + 0x3ffu) >> 10) + 2u;
    const uint32_t roundedA2 = (rawA2 + 0x3ffu) >> 10;
    const uint32_t savedSum = roundedV1 + roundedA2 + productLow;
    const uint32_t advancedA0 = rawA0 + 5u;
    const uint32_t halfA0 = static_cast<uint32_t>(static_cast<int32_t>(advancedA0 + (advancedA0 >> 31)) >> 1);
    const uint32_t result = savedSum + halfA0 + 1u;

    if (ctx)
    {
        uint32_t frameSp = reg32(*ctx, 29) - 0x10u;
        set32(ctx, 29, frameSp);
        set32(ctx, 3, 1u);
        ::ga2::store<uint32_t>(frameSp + 8u, 1u);
        set32(ctx, 2, global);
        set32(ctx, 5, rawA1 + 0x3ffu);
        set32(ctx, 4, rawA0);
        set32(ctx, 3, rawV1);
        set32(ctx, 5, roundedA1);
        set32(ctx, 6, rawA2);
        set32(ctx, 2, 1u);
        set64(ctx, 5, productLow);
        ctx->lo = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(productLow)));
        ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(product >> 32)));
        set32(ctx, 4, rawA0 + 4u);
        set32(ctx, 3, (rawV1 + 0x3ffu) >> 10);
        set32(ctx, 6, rawA2 + 0x3ffu);
        set32(ctx, 6, roundedA2);
        set32(ctx, 3, roundedV1);
        ::ga2::store<uint32_t>(frameSp + 4u, rawA0 + 4u);
        set32(ctx, 3, savedSum);
        set32(ctx, 4, advancedA0);
        ::ga2::store<uint32_t>(frameSp, savedSum);
        set32(ctx, 3, advancedA0 >> 31);
        set32(ctx, 2, 2u);
        set32(ctx, 4, advancedA0 + (advancedA0 >> 31));
        set32(ctx, 5, savedSum);
        set32(ctx, 3, 0u);
        set32(ctx, 4, halfA0);
        set32(ctx, 2, 2u);
        set32(ctx, 5, savedSum + halfA0);
        set32(ctx, 2, 1u);
        set32(ctx, 2, result);
        setBranch(ctx, kAddr_ShortD3_C00972, 0x88u);
        set32(ctx, 29, frameSp + 0x10u);
        ctx->pc = static_cast<uint32_t>(reg32(*ctx, 31));
    }
    return static_cast<int32_t>(result);
}

GA2_END_DISC_NS
