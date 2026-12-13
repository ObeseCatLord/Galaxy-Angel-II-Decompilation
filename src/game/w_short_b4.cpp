// Short independent leaf functions from milestone B, group 4.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ps2_runtime_macros.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t gpr(const R5900Context *ctx, unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg]));
    }

    void put(R5900Context *ctx, unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[reg], value);
    }

    uint32_t lo(uint64_t value)
    {
        return static_cast<uint32_t>(value);
    }
    uint64_t sx(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void ret(R5900Context *ctx, uint32_t branchPc, bool slotInstruction)
    {
        if (slotInstruction)
            ctx->branch_pc = branchPc;
        ctx->in_delay_slot = false;
        ctx->pc = lo(gpr(ctx, 31));
    }

    void putFloatBits(R5900Context *ctx, unsigned reg, uint32_t bits)
    {
        std::memcpy(&ctx->f[reg], &bits, sizeof(bits));
    }

    uint32_t floatBits(float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, sizeof(bits));
        return bits;
    }

    float fromFloatBits(uint32_t bits)
    {
        float value;
        std::memcpy(&value, &bits, sizeof(value));
        return value;
    }

    constexpr uint32_t kFcr31Condition = 0x00800000u;
}

// orig zettai 0x00159490, mugen-1 0x0015f8f8, mugen-2 0x0015af30, eigou-1 0x00161978, eigou-2 0x00160330; cluster C01552
// Sums the four signed words in the per-disc block addressed relative to a0.
int32_t C01552(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t o2 = 0x8b54u, o3 = 0x8b50u, o5 = 0x8b5cu, o0 = 0x8b58u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t o2 = 0x9db0u, o3 = 0x9dacu, o5 = 0x9db8u, o0 = 0x9db4u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t o2 = 0x8b5cu, o3 = 0x8b58u, o5 = 0x8b64u, o0 = 0x8b60u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t o2 = 0xaec4u, o3 = 0xaec0u, o5 = 0xaeccu, o0 = 0xaec8u;
#else
    constexpr uint32_t o2 = 0x9db4u, o3 = 0x9db0u, o5 = 0x9dbcu, o0 = 0x9db8u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01552)
    {
        const uint32_t a0 = lo(gpr(ctx, 4));
        put(ctx, 6, sx(at<uint32_t>(a0 + o2)));
        put(ctx, 3, sx(at<uint32_t>(a0 + o3)));
        put(ctx, 5, sx(at<uint32_t>(a0 + o5)));
        put(ctx, 2, sx(at<uint32_t>(a0 + o0)));
        put(ctx, 3, sx(lo(gpr(ctx, 3)) + lo(gpr(ctx, 5))));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) + lo(gpr(ctx, 6))));
        const uint32_t result = lo(gpr(ctx, 3)) + lo(gpr(ctx, 2));
        put(ctx, 2, sx(result));
        ret(ctx, kAddr_C01552 + 0x38u, true);
        return static_cast<int32_t>(result);
    }
    const uint32_t a0 = self.addr;
    return static_cast<int32_t>(
        static_cast<uint32_t>(at<int32_t>(a0 + o2)) + static_cast<uint32_t>(at<int32_t>(a0 + o3)) +
        static_cast<uint32_t>(at<int32_t>(a0 + o5)) + static_cast<uint32_t>(at<int32_t>(a0 + o0)));
}

// orig zettai 0x001594d0, mugen-1 0x0015f990, mugen-2 0x0015af70, eigou-1 0x00161a10, eigou-2 0x001603c8; cluster C01554
// Rounds the f12 value by the listing's bias and stores the derived signed word.
void C01554(float value, gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t displacement = 0x8b50u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t displacement = 0x9dacu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t displacement = 0x8b58u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t displacement = 0xaec0u;
#else
    constexpr uint32_t displacement = 0x9db0u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01554)
    {
        put(ctx, 1, sx(0x3f7f0000u));
        put(ctx, 1, gpr(ctx, 1) | 0xbe76u);
        putFloatBits(ctx, 0, lo(gpr(ctx, 1)));
        ctx->f[12] = FPU_ADD_S(ctx->f[12], ctx->f[0]);
        const int32_t cvt = FPU_CVT_W_S(ctx->f[12]);
        putFloatBits(ctx, 0, static_cast<uint32_t>(cvt));
        put(ctx, 3, floatBits(ctx->f[0])); // MFC1 uses the converted word's low bits.
        const uint32_t a1 = lo(gpr(ctx, 3));
        put(ctx, 2, sx(a1 << 1));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) + a1));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) << 3));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) + a1));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) << 2));
        const uint32_t base = 0x10000u + lo(gpr(ctx, 4));
        put(ctx, 1, sx(base));
        at<uint32_t>(lo(gpr(ctx, 4)) + displacement) = lo(gpr(ctx, 2));
        ret(ctx, kAddr_C01554 + 0x38u, false);
        return;
    }
    const float biased = FPU_ADD_S(value, fromFloatBits(0x3f7fbe76u));
    const int32_t cvt = ::ga2::cvtWS(biased);
    uint32_t x = static_cast<uint32_t>(cvt);
    x = (x << 1) + x;
    x = (x << 3) + static_cast<uint32_t>(cvt);
    x <<= 2;
    at<uint32_t>(self.addr + displacement) = x;
}

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    uint32_t axlByte(gptr<void> self, int32_t index, unsigned shift)
    {
        const uint32_t uindex = static_cast<uint32_t>(index);
        const uint32_t selected = index < 8 ? uindex : 0xffffffffu;
        if (selected == 0xffffffffu)
            return 0u;
        const uint32_t address = 0x10000u + self.addr + selected * 3u - 0x6cbcu;
        return (at<uint8_t>(address) >> shift) & 1u;
    }
    uint32_t axlByteDirect(R5900Context *ctx, unsigned shift, uint32_t entry)
    {
        const uint64_t originalIndex = gpr(ctx, 5);
        const uint32_t v2 = static_cast<int64_t>(static_cast<int32_t>(originalIndex)) < 8 ? 1u : 0u;
        put(ctx, 6, 0xffffffffffffffffull);
        put(ctx, 2, v2);
        put(ctx, 3, 0xffffffffffffffffull);
        if (v2)
            put(ctx, 3, originalIndex);
        put(ctx, 5, gpr(ctx, 4));
        put(ctx, 4, sx(lo(gpr(ctx, 3)) << 1));
        put(ctx, 2, 0u);
        const bool invalid = gpr(ctx, 3) == 0xffffffffffffffffull;
        const uint32_t scaled = lo(gpr(ctx, 4)) + lo(gpr(ctx, 3)); // unconditional BEQ delay ADDU
        put(ctx, 4, sx(scaled));
        ctx->branch_pc = entry + 0x1cu;
        if (invalid)
            return 0u;
        put(ctx, 3, sx(lo(gpr(ctx, 4)) + lo(gpr(ctx, 5))));
        put(ctx, 2, sx(0x10000u));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) + lo(gpr(ctx, 3))));
        const uint32_t byte = at<uint8_t>(lo(gpr(ctx, 2)) - 0x6cbcu);
        put(ctx, 2, (byte >> shift) & 1u);
        return lo(gpr(ctx, 2));
    }
}

// orig eigou-1 0x00162dc0; cluster C01594
// Returns bit 1 of the indexed three-byte record; -1 is the stock invalid-index sentinel.
uint8_t C01594(gptr<void> self, int32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01594)
    {
        const uint32_t result = axlByteDirect(ctx, 1u, kAddr_C01594);
        ret(ctx, kAddr_C01594 + 0x3cu, false);
        put(ctx, 2, result);
        return static_cast<uint8_t>(result);
    }
    return static_cast<uint8_t>(axlByte(self, index, 1u));
}

// orig eigou-1 0x00162e08; cluster C01595
// Returns bit 2 of the indexed three-byte record.
uint8_t C01595(gptr<void> self, int32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01595)
    {
        const uint32_t result = axlByteDirect(ctx, 2u, kAddr_C01595);
        ret(ctx, kAddr_C01595 + 0x3cu, false);
        put(ctx, 2, result);
        return static_cast<uint8_t>(result);
    }
    return static_cast<uint8_t>(axlByte(self, index, 2u));
}

// orig eigou-1 0x00162e50; cluster C01596
// Returns bit 3 of the indexed three-byte record.
uint8_t C01596(gptr<void> self, int32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01596)
    {
        const uint32_t result = axlByteDirect(ctx, 3u, kAddr_C01596);
        ret(ctx, kAddr_C01596 + 0x3cu, false);
        put(ctx, 2, result);
        return static_cast<uint8_t>(result);
    }
    return static_cast<uint8_t>(axlByte(self, index, 3u));
}

// orig eigou-1 0x00162e98; cluster C01597
// Returns bit 4 of the indexed three-byte record.
uint8_t C01597(gptr<void> self, int32_t index)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01597)
    {
        const uint32_t result = axlByteDirect(ctx, 4u, kAddr_C01597);
        ret(ctx, kAddr_C01597 + 0x3cu, false);
        put(ctx, 2, result);
        return static_cast<uint8_t>(result);
    }
    return static_cast<uint8_t>(axlByte(self, index, 4u));
}
#endif

// orig zettai 0x0015a5d0, mugen-1 0x00160f88, mugen-2 0x0015c070, eigou-1 0x00162fd0, eigou-2 0x00161a00; cluster C01601
// Translates the pair through the original width-limited branch and arithmetic sequence.
int32_t C01601(int32_t first, int32_t second)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int32_t limit = 0x24;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t limit = 0x30;
#else
    constexpr int32_t limit = 0x28;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01601)
    {
        put(ctx, 2, gpr(ctx, 4));
        const bool firstNonPositive = static_cast<int64_t>(gpr(ctx, 2)) <= 0;
        put(ctx, 4, gpr(ctx, 5)); // BLEZ delay slot
        ctx->branch_pc = kAddr_C01601 + 4u;
        if (firstNonPositive)
        {
            put(ctx, 2, 0xffffffffffffffffull);
            ret(ctx, kAddr_C01601 + 0x38u, false);
            return -1;
        }
        if (static_cast<int64_t>(gpr(ctx, 4)) <= 0)
        {
            put(ctx, 2, 0xffffffffffffffffull); // taken BLEZL slot
            ctx->branch_pc = kAddr_C01601 + 0x0cu;
            ret(ctx, kAddr_C01601 + 0x38u, false);
            return -1;
        }
        put(ctx, 2, sx(lo(gpr(ctx, 2)) << 2));
        put(ctx, 5, 0xffffffffffffffffull);
        put(ctx, 2, sx(lo(gpr(ctx, 2)) + lo(gpr(ctx, 4))));
        put(ctx, 4, static_cast<int64_t>(gpr(ctx, 4)) < 5 ? 1u : 0u);
        put(ctx, 2, sx(lo(gpr(ctx, 2)) - 6u));
        put(ctx, 3, static_cast<int64_t>(static_cast<int32_t>(lo(gpr(ctx, 2)))) < limit ? 1u : 0u);
        ctx->branch_pc = kAddr_C01601 + 0x2cu; // BNEZ's MOVZ instruction executes in its delay slot either way.
        if (gpr(ctx, 4) != 0u)
        {
            if (gpr(ctx, 3) == 0u)
                put(ctx, 2, gpr(ctx, 5)); // MOVZ delay slot
        }
        else
            put(ctx, 2, 0xffffffffffffffffull);
        if (gpr(ctx, 4) == 0u || gpr(ctx, 3) == 0u)
            put(ctx, 2, 0xffffffffffffffffull);
        ret(ctx, kAddr_C01601 + 0x38u, false);
        return static_cast<int32_t>(lo(gpr(ctx, 2)));
    }
    if (first <= 0 || second <= 0)
        return -1;
    const int32_t result = static_cast<int32_t>(static_cast<uint32_t>(first) * 4u + static_cast<uint32_t>(second) - 6u);
    return second < 5 && result < limit ? result : -1;
}

// orig mugen-1 0x001814a0, eigou-1 0x00185380, eigou-2 0x00181fc0; cluster C01997
// Returns bit 6 of the signed word at the per-disc offset.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
uint32_t C01997(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset = 0xc60u;
#else
    constexpr uint32_t offset = 0xb60u;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C01997)
    {
        const uint32_t word = at<uint32_t>(lo(gpr(ctx, 4)) + offset);
        put(ctx, 2, sx(word));
        put(ctx, 2, sx(static_cast<uint32_t>(static_cast<int32_t>(word) >> 6)));
        const uint32_t result = lo(gpr(ctx, 2)) & 1u;
        put(ctx, 2, result);
        ret(ctx, kAddr_C01997 + 8u, true);
        return result;
    }
    return (static_cast<uint32_t>(field<int32_t>(self, offset)) >> 6) & 1u;
}
#endif

// orig zettai 0x00176878, mugen-1 0x00181518, mugen-2 0x00178318, eigou-1 0x001853f8, eigou-2 0x00182038; cluster C02000
// Decrements the integer counter on Zettai/Mugen-2; other discs copy the two float words.
void C02000(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C02000)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t a0 = lo(gpr(ctx, 4));
        const uint32_t word = at<uint32_t>(a0 + 0xab4u);
        put(ctx, 2, sx(word));
        put(ctx, 3, sx(1u));
        put(ctx, 5, gpr(ctx, 3));
        put(ctx, 3, gpr(ctx, 2) ^ gpr(ctx, 3));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) - 1u));
        if (gpr(ctx, 3) != 0u)
            put(ctx, 5, gpr(ctx, 2));
        at<uint32_t>(a0 + 0xab4u) = lo(gpr(ctx, 5));
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t f0off = 0xd60u, f1off = 0xd6cu, s0off = 0xd54u, s1off = 0xd68u;
#else
        constexpr uint32_t f0off = 0xc60u, f1off = 0xc6cu, s0off = 0xc54u, s1off = 0xc68u;
#endif
        const uint32_t a0 = lo(gpr(ctx, 4));
        const uint32_t f0 = at<uint32_t>(a0 + f0off);
        const uint32_t f1 = at<uint32_t>(a0 + f1off);
        putFloatBits(ctx, 0, f0);
        putFloatBits(ctx, 1, f1);
        at<uint32_t>(a0 + s0off) = f0;
        at<uint32_t>(a0 + s1off) = f1;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        ret(ctx, kAddr_C02000 + 0x18u, true);
#else
        ret(ctx, kAddr_C02000 + 0x0cu, true);
#endif
        return;
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t value = field<uint32_t>(self, 0xab4u);
    field<uint32_t>(self, 0xab4u) = value == 1u ? 1u : value - 1u;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t f0off = 0xd60u, f1off = 0xd6cu, s0off = 0xd54u, s1off = 0xd68u;
#else
    constexpr uint32_t f0off = 0xc60u, f1off = 0xc6cu, s0off = 0xc54u, s1off = 0xc68u;
#endif
    const float f0 = field<float>(self, f0off), f1 = field<float>(self, f1off);
    field<float>(self, s0off) = f0;
    field<float>(self, s1off) = f1;
#endif
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001afe58, eigou-1 0x001b5920, eigou-2 0x001b09f0; cluster C02577
// Loads the record pointer and the float word at its +0xd4 delay-slot address.
uint32_t C02577(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C02577)
    {
        const uint32_t pointer = at<uint32_t>(lo(gpr(ctx, 4)) + 0x60u);
        put(ctx, 2, sx(pointer));
        ctx->f[0] = at<float>(pointer + 0xd4u);
        ret(ctx, kAddr_C02577 + 4u, true);
        return static_cast<uint32_t>(gpr(ctx, 2));
    }
    return field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x60u)), 0xd4u);
}
#endif

// orig zettai 0x001dbcb8, mugen-1 0x001f4358, mugen-2 0x001dd760, eigou-1 0x001fe690, eigou-2 0x001f4f38; cluster C03526
// Preserves the two ordered C.LT.S tests, delay-slot branches, and final condition bit.
uint32_t C03526(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C03526)
    {
        putFloatBits(ctx, 0, 0u);
        put(ctx, 2, 0u);
        ctx->f[1] = at<float>(lo(gpr(ctx, 4)) + 0x24u);
        const bool f1neg = FPU_C_OLT_S(ctx->f[1], ctx->f[0]);
        ctx->fcr31 = (ctx->fcr31 & ~kFcr31Condition) | (f1neg ? kFcr31Condition : 0u);
        put(ctx, 3, 0u); // BC1T delay slot
        ctx->branch_pc = kAddr_C03526 + 0x10u;
        if (f1neg)
            put(ctx, 3, 1u);
        else
        {
            ctx->f[0] = at<float>(lo(gpr(ctx, 4)) + 0x20u);
            const bool f0ltf1 = FPU_C_OLT_S(ctx->f[0], ctx->f[1]);
            ctx->fcr31 = (ctx->fcr31 & ~kFcr31Condition) | (f0ltf1 ? kFcr31Condition : 0u);
            if (f0ltf1)
                put(ctx, 3, 1u);
        }
        const bool nonzero = gpr(ctx, 3) != 0u;
        if (!nonzero)
        {
            const uint32_t loaded = at<uint32_t>(lo(gpr(ctx, 4)) + 0x1cu);
            put(ctx, 2, sx(loaded));
            put(ctx, 2, loaded == 0u ? 1u : 0u);
        }
        ret(ctx, kAddr_C03526 + 0x3cu, false);
        return static_cast<uint32_t>(gpr(ctx, 2));
    }
    const float low = field<float>(self, 0x24u);
    if (low < 0.0f || field<float>(self, 0x20u) < low)
        return field<uint32_t>(self, 0x1cu);
    return field<uint32_t>(self, 0x1cu) == 0u ? 1u : 0u;
}

// orig zettai 0x001dbd00, mugen-1 0x001f43a0, mugen-2 0x001dd7a8, eigou-1 0x001fe6d8, eigou-2 0x001f4f80; cluster C03527
// Returns whether the signed float at +0x24 is below zero, retaining the FPU and GPR writes.
uint32_t C03527(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C03527)
    {
        ctx->f[1] = at<float>(lo(gpr(ctx, 4)) + 0x24u);
        putFloatBits(ctx, 0, 0u);
        const bool negative = FPU_C_OLT_S(ctx->f[1], ctx->f[0]);
        ctx->fcr31 = (ctx->fcr31 & ~kFcr31Condition) | (negative ? kFcr31Condition : 0u);
        ctx->branch_pc = kAddr_C03527 + 0x0cu;
        if (negative)
            put(ctx, 2, 1u); // BC1T delay slot
        else
            put(ctx, 2, 0u);
        ret(ctx, kAddr_C03527 + 0x18u, false);
        return static_cast<uint32_t>(gpr(ctx, 2));
    }
    return field<float>(self, 0x24u) < 0.0f ? 1u : 0u;
}

// orig zettai 0x001fc208, mugen-1 0x002157b8, mugen-2 0x001fdcb0, eigou-1 0x00222130, eigou-2 0x00216518; cluster C04013
// Returns self+0x20 only when the unsigned halfword at +0xa equals two.
int32_t C04013(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C04013)
    {
        put(ctx, 2, gpr(ctx, 4));
        put(ctx, 4, 2u);
        put(ctx, 3, at<uint16_t>(lo(gpr(ctx, 2)) + 0xau));
        put(ctx, 2, sx(lo(gpr(ctx, 2)) + 0x20u));
        put(ctx, 3, gpr(ctx, 3) ^ gpr(ctx, 4));
        if (gpr(ctx, 3) != 0u)
            put(ctx, 2, 0u); // MOVN delay slot
        ret(ctx, kAddr_C04013 + 0x14u, true);
        return static_cast<int32_t>(lo(gpr(ctx, 2)));
    }
    return at<uint16_t>(self.addr + 0xau) == 2u ? static_cast<int32_t>(self.addr + 0x20u) : 0;
}

// orig zettai 0x001fc2b8, mugen-1 0x00215868, mugen-2 0x001fdd60, eigou-1 0x002221e0, eigou-2 0x002165c8; cluster C04015
// Handles the three JR exits and their distinct signed-halfword, one, and zero delay slots.
int16_t C04015(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t halfOffset = 0x6au;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t halfOffset = 0x9eu;
#else
    constexpr uint32_t halfOffset = 0x5eu;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C04015)
    {
        const uint32_t type = at<uint16_t>(lo(gpr(ctx, 4)) + 0xau);
        put(ctx, 3, type);
        put(ctx, 2, 1u);
        if (type == 1u)
        {
            const int16_t result = at<int16_t>(lo(gpr(ctx, 4)) + halfOffset);
            put(ctx, 2, sx(static_cast<uint32_t>(static_cast<int32_t>(result))));
            ret(ctx, kAddr_C04015 + 0x30u, true);
            return result;
        }
        if (type == 0u || type >= 4u)
        {
            put(ctx, 2, 0u);
            ret(ctx, kAddr_C04015 + 0x38u, true);
            return 0;
        }
        ret(ctx, kAddr_C04015 + 0x24u, true);
        return 1;
    }
    const uint16_t type = at<uint16_t>(self.addr + 0xau);
    if (type == 1u)
        return at<int16_t>(self.addr + halfOffset);
    return type != 0u && type < 4u ? 1 : 0;
}

// orig zettai 0x001d1fc0, mugen-2 0x001d3a60; cluster C07193
// Writes the two selected record words, or clears both outputs when index is outside [0,3].
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void C07193(gptr<void> base, uint64_t index, gptr<uint32_t> outA, gptr<uint32_t> outB)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C07193)
    {
        const uint32_t scaled = lo(gpr(ctx, 5)) << 3;
        put(ctx, 2, sx(scaled));
        const uint32_t valid = gpr(ctx, 5) < 4u ? 1u : 0u;
        put(ctx, 5, valid);
        const uint32_t a0 = lo(gpr(ctx, 4)) + 4u; // branch delay ADDIU executes on both paths
        put(ctx, 4, sx(a0));
        ctx->branch_pc = kAddr_C07193 + 8u;
        const uint32_t destA = lo(gpr(ctx, 6)), destB = lo(gpr(ctx, 7));
        if (!valid)
        {
            at<uint32_t>(destA) = 0u;
            at<uint32_t>(destB) = 0u;
            ret(ctx, kAddr_C07193 + 0x14u, true);
            return;
        }
        const uint32_t element = lo(gpr(ctx, 2)) + lo(gpr(ctx, 4));
        put(ctx, 3, sx(element));
        const uint32_t first = at<uint32_t>(element + 0x10u);
        put(ctx, 2, sx(first));
        put(ctx, 4, sx(element));
        at<uint32_t>(destA) = first;
        const uint32_t second = at<uint32_t>(lo(gpr(ctx, 4)) + 0x14u);
        put(ctx, 3, sx(second));
        at<uint32_t>(destB) = second;
        ret(ctx, kAddr_C07193 + 0x34u, true);
        return;
    }
    if (index >= 4u)
    {
        *outA = 0u;
        *outB = 0u;
        return;
    }
    const uint32_t element = base.addr + 4u + (static_cast<uint32_t>(index) << 3);
    *outA = at<uint32_t>(element + 0x10u);
    *outB = at<uint32_t>(element + 0x14u);
}
#endif

#if GA2_DISC_IS(EIGOU_2)
// orig eigou-2 0x00158488; cluster C07368
// Clears bit 6 and returns 0x27 only for the stock zero-state / flagged state path.
int32_t C07368(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C07368)
    {
        const uint32_t state = at<uint32_t>(lo(gpr(ctx, 4)));
        put(ctx, 2, sx(state));
        if (state != 0u)
        {
            ret(ctx, kAddr_C07368 + 0x30u, true);
            put(ctx, 2, 0xffffffffffffffffull);
            return -1;
        }
        const uint32_t flags = at<uint32_t>(lo(gpr(ctx, 4)) + 4u);
        put(ctx, 5, sx(flags));
        put(ctx, 2, flags & 0x40u);
        put(ctx, 3, 0xffffffffffffffbfull); // BEQZ delay ADDIU -0x41
        ctx->branch_pc = kAddr_C07368 + 0x14u;
        if ((flags & 0x40u) == 0u)
        {
            ret(ctx, kAddr_C07368 + 0x30u, true);
            put(ctx, 2, 0xffffffffffffffffull);
            return -1;
        }
        put(ctx, 2, 0x27u);
        put(ctx, 3, gpr(ctx, 5) & gpr(ctx, 3));
        at<uint32_t>(lo(gpr(ctx, 4)) + 4u) = lo(gpr(ctx, 3));
        ret(ctx, kAddr_C07368 + 0x24u, true);
        return 0x27;
    }
    if (field<uint32_t>(self, 0u) == 0u && (field<uint32_t>(self, 4u) & 0x40u) != 0u)
    {
        field<uint32_t>(self, 4u) &= ~0x40u;
        return 0x27;
    }
    return -1;
}
#endif

GA2_END_DISC_NS
