// Standalone D4 leaves with direct guest register and delay-slot effects.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg(const R5900Context *ctx, unsigned n)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[n]));
    }
    void set(R5900Context *ctx, unsigned n, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[n], value);
    }
    uint64_t sx(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
    void returnWithDelay(uint32_t entry, uint32_t jrOffset)
    {
        auto *const ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            ctx->branch_pc = entry + jrOffset;
            ctx->pc = static_cast<uint32_t>(reg(ctx, 31));
            ctx->in_delay_slot = false;
        }
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kD4Config = 0x002cfa28u;
    constexpr uint32_t kD4ConfigPage = 0x002d0000u;
    constexpr uint32_t kD4Source = 0x002cec40u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kD4Config = 0x002ec028u;
    constexpr uint32_t kD4ConfigPage = 0x002f0000u;
    constexpr uint32_t kD4Source = 0x002eb240u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kD4Config = 0x002d1528u;
    constexpr uint32_t kD4ConfigPage = 0x002d0000u;
    constexpr uint32_t kD4Source = 0x002d0740u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kD4Config = 0x002fa128u;
    constexpr uint32_t kD4ConfigPage = 0x00300000u;
    constexpr uint32_t kD4Source = 0x002f9340u;
#else
    constexpr uint32_t kD4Config = 0x002ed0e8u;
    constexpr uint32_t kD4ConfigPage = 0x002f0000u;
    constexpr uint32_t kD4Source = 0x002ec300u;
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kWordGetterOffset = 0x974u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kWordGetterOffset = 0xb54u;
#else
    constexpr uint32_t kWordGetterOffset = 0xa54u;
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFloatGetterOffset = 0xdb8u;
#else
    constexpr uint32_t kFloatGetterOffset = 0xcb8u;
#endif
#endif
} // namespace

// orig zettai 0x00216780, mugen-1 0x0022ffb0, mugen-2 0x00218230, eigou-1 0x0023ccb0, eigou-2 0x00231020; cluster C04388
// Copies the eleven listed words from the per-disc fixed data record, including the nonsequential +0x1c destination.
void Unknown_CopyStaffrollConstants_C04388(::ga2::gptr<void> dest)
{
    constexpr uint32_t srcOffsets[] = {0x14u, 0x18u, 0x00u, 0x04u, 0x08u, 0x0cu, 0x10u, 0x20u, 0x24u, 0x28u};
    constexpr uint32_t dstOffsets[] = {0x14u, 0x18u, 0x00u, 0x04u, 0x08u, 0x0cu, 0x1cu, 0x20u, 0x24u, 0x28u};
    uint32_t loaded[10]{};
    for (unsigned i = 0; i != 10; ++i)
    {
        loaded[i] = ::ga2::load<uint32_t>(kD4Source + srcOffsets[i]);
        ::ga2::store<uint32_t>(dest.addr + dstOffsets[i], loaded[i]);
    }
    auto *const ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Unknown_CopyStaffrollConstants_C04388)
    {
        set(ctx, 5, sx(kD4Source));
        set(ctx, 2, sx(loaded[8]));
        set(ctx, 3, sx(loaded[9]));
    }
    returnWithDelay(kAddr_Unknown_CopyStaffrollConstants_C04388, 0x54u);
}

// orig zettai 0x00244990, mugen-1 0x0025e590, mugen-2 0x00246440, eigou-1 0x0026b298, eigou-2 0x0025f600; cluster C05045
// Calculates a table-derived address for nonnegative indices below the per-disc limit, otherwise returns zero.
int64_t Unknown_GetIndexedAddress_C05045(int64_t input)
{
    auto *const ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Unknown_GetIndexedAddress_C05045;
    const int64_t index = direct ? std::bit_cast<int64_t>(reg(ctx, 4)) : input;
    const uint32_t page = kD4ConfigPage;
    if (direct)
    {
        set(ctx, 5, static_cast<uint64_t>(index));
        set(ctx, 3, sx(page)); // LUI in the BLTZ delay slot.
    }
    if (index < 0)
    {
        if (direct)
        {
            set(ctx, 2, 0u);
            ctx->branch_pc = kAddr_Unknown_GetIndexedAddress_C05045 + 0x20u;
            ctx->pc = static_cast<uint32_t>(reg(ctx, 31));
            ctx->in_delay_slot = false;
        }
        return 0;
    }

    if (direct)
        set(ctx, 4, sx(kD4Config));
    const int32_t limit = static_cast<int32_t>(::ga2::load<uint32_t>(kD4Config +
#if GA2_DISC_IS(EIGOU_1)
                                                                          0x64u
#else
                                                                          0x60u
#endif
                                                                          ));
    if (index >= limit)
    {
        if (direct)
        {
            set(ctx, 2, 0u); // JR delay slot
            ctx->branch_pc = kAddr_Unknown_GetIndexedAddress_C05045 + 0x20u;
            ctx->pc = static_cast<uint32_t>(reg(ctx, 31));
            ctx->in_delay_slot = false;
        }
        return 0;
    }

    uint32_t value = ::ga2::load<uint32_t>(kD4Config + 0x1c4u) >> 4;
    const uint32_t stride = ::ga2::load<uint32_t>(kD4Config + 0x1c8u);
    const int64_t firstProduct = static_cast<int64_t>(std::bit_cast<int32_t>(value)) * static_cast<int64_t>(std::bit_cast<int32_t>(stride));
    const uint32_t firstLow = static_cast<uint32_t>(firstProduct);
    value = firstLow;
    if (direct)
    {
        ctx->lo = sx(firstLow);
        ctx->hi = sx(static_cast<uint32_t>(static_cast<uint64_t>(firstProduct) >> 32));
        set(ctx, 2, sx(value));
        set(ctx, 3, sx(stride));
    }
    value >>= 4;
    const uint32_t indexLow = static_cast<uint32_t>(index);
    const int64_t secondProduct = static_cast<int64_t>(std::bit_cast<int32_t>(value)) * static_cast<int64_t>(std::bit_cast<int32_t>(indexLow));
    const uint32_t secondLow = static_cast<uint32_t>(secondProduct);
    if (direct)
    {
        ctx->lo = sx(secondLow);
        ctx->hi = sx(static_cast<uint32_t>(static_cast<uint64_t>(secondProduct) >> 32));
    }
    const uint32_t shifted = secondLow << 10;
    const uint32_t outputBase = ::ga2::load<uint32_t>(kD4Config +
#if GA2_DISC_IS(EIGOU_1)
                                                       0x58u
#else
                                                       0x54u
#endif
                                                       );
    const int64_t result = std::bit_cast<int32_t>(outputBase + shifted);
    if (direct)
    {
        set(ctx, 4, sx(outputBase));
        set(ctx, 2, sx(static_cast<uint32_t>(result)));
        ctx->branch_pc = kAddr_Unknown_GetIndexedAddress_C05045 + 0x44u;
        ctx->pc = static_cast<uint32_t>(reg(ctx, 31));
        ctx->in_delay_slot = false;
    }
    return result;
}

// orig zettai 0x0028e770, mugen-1 0x002aac30, mugen-2 0x00290280, eigou-1 0x002b8c58, eigou-2 0x002abcb0; cluster C06443
// Returns the signed word loaded in the JR delay slot.
int32_t Unknown_GetWord_C06443(::ga2::gptr<void> self)
{
    const int32_t result = ::ga2::load<int32_t>(self.addr + kWordGetterOffset);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_GetWord_C06443)
        set(ctx, 2, sx(static_cast<uint32_t>(result)));
    returnWithDelay(kAddr_Unknown_GetWord_C06443, 0u);
    return result;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x002aad48, eigou-1 0x002b8d70, eigou-2 0x002abdc8; cluster C06445
// Loads the per-disc single-precision field in the JR delay slot.
float Unknown_GetFloat_C06445(::ga2::gptr<void> self)
{
    const float result = ::ga2::load<float>(self.addr + kFloatGetterOffset);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Unknown_GetFloat_C06445)
        ctx->f[0] = result;
    returnWithDelay(kAddr_Unknown_GetFloat_C06445, 0u);
    return result;
}
#endif


// orig zettai 0x00280448, mugen-1 0x0029bfa8, mugen-2 0x00281f08, eigou-1 0x002a8d28, eigou-2 0x0029d028; cluster C06123
// Searches the sentinel-rooted tree using the original unsigned-key branch sequence.
::ga2::gptr<void> Unknown_TreeSearch_C06123(::ga2::gptr<void> self, ::ga2::gptr<const uint32_t> keyPtr)
{
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Unknown_TreeSearch_C06123;
    uint32_t selfAddr = self.addr;
    uint32_t keyAddr = keyPtr.addr;
    uint32_t frameSp = 0;
    if (direct)
    {
        selfAddr = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4]));
        keyAddr = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5]));
        frameSp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
    }
    uint32_t sentinel = ::ga2::load<uint32_t>(selfAddr + 4u);
    uint32_t node = ::ga2::load<uint32_t>(sentinel + 4u);
    uint32_t key = 0;
    uint32_t nodeKey = 0;
    uint32_t candidate = sentinel;

    if (direct)
    {
        set(ctx, 6, sx(sentinel));
        set(ctx, 29, sx(frameSp - 0x10u));
        set(ctx, 3, sx(node));
        set(ctx, 4, sx(sentinel)); // beqz delay slot: a0 = a2
        ctx->branch_pc = kAddr_Unknown_TreeSearch_C06123 + 0x0cu;
    }

    if (node != 0u)
    {
        key = ::ga2::load<uint32_t>(keyAddr);
        nodeKey = ::ga2::load<uint32_t>(node + 0x10u);
        if (direct)
        {
            set(ctx, 7, sx(key));
            set(ctx, 2, sx(nodeKey));
        }

        for (;;)
        {
            const bool goRight = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(nodeKey))) <
                                 static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(key)));
            if (direct)
                set(ctx, 2, goRight ? 1u : 0u);
            if (goRight)
            {
                node = ::ga2::load<uint32_t>(node + 0x0cu); // bnel delay load; a0 stays the prior candidate
                if (direct)
                {
                    set(ctx, 3, sx(node));
                    ctx->branch_pc = kAddr_Unknown_TreeSearch_C06123 + 0x24u;
                }
            }
            else
            {
                candidate = node; // a0 = v1; likely delay slot was skipped
                node = ::ga2::load<uint32_t>(node + 8u);
                if (direct)
                {
                    set(ctx, 4, sx(candidate));
                    set(ctx, 3, sx(node));
                }
            }

            if (node == 0u)
                break;

            // The taken bnel at entry+0x3c loads the next key in its delay slot.
            nodeKey = ::ga2::load<uint32_t>(node + 0x10u);
            if (direct)
            {
                set(ctx, 2, sx(nodeKey));
                set(ctx, 3, sx(node));
                ctx->branch_pc = kAddr_Unknown_TreeSearch_C06123 + 0x3cu;
                ctx->pc = kAddr_Unknown_TreeSearch_C06123 + 0x20u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
                node = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[3]));
                candidate = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4]));
                sentinel = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[6]));
                key = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[7]));
                keyAddr = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[5]));
                nodeKey = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2]));
            }
        }
    }

    // v1=a0, then beq v1,a2 with the sw a0,0(sp) delay slot.
    const uint32_t terminal = candidate;
    if (direct)
    {
        set(ctx, 3, sx(candidate));
        const uint32_t liveSp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
        ::ga2::store<uint32_t>(liveSp, candidate);
    }
    if (candidate == sentinel)
    {
        candidate = sentinel;
    }
    else
    {
        key = ::ga2::load<uint32_t>(keyAddr);
        nodeKey = ::ga2::load<uint32_t>(terminal + 0x10u);
        const bool keyBelowCandidate =
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(key))) <
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(nodeKey)));
        if (direct)
        {
            set(ctx, 2, sx(key));
            set(ctx, 3, sx(nodeKey));
            set(ctx, 2, keyBelowCandidate ? 1u : 0u);
            ctx->branch_pc = kAddr_Unknown_TreeSearch_C06123 + 0x5cu;
            set(ctx, 2, sx(terminal)); // beqz delay slot
        }
        if (keyBelowCandidate)
            candidate = sentinel; // fallthrough after the delay slot
    }

    if (direct)
    {
        set(ctx, 4, sx(candidate));
        set(ctx, 2, sx(candidate));
        const uint32_t liveSp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
        set(ctx, 29, sx(liveSp + 0x10u)); // addiu sp,sp,0x10 in JR delay slot
        ctx->branch_pc = kAddr_Unknown_TreeSearch_C06123 + 0x6cu;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false;
    }
    return ::ga2::gptr<void>(candidate);
}

// orig zettai 0x002079e0, mugen-1 0x002211d0, mugen-2 0x00209490, eigou-1 0x0022ded0, eigou-2 0x00222240; cluster C04216
// Appends one fixed-layout event record when the flag is nonzero and the current count is below capacity.
void Unknown_AppendEventRecord_C04216(::ga2::gptr<void> self, uint32_t flag, uint32_t value, float scalar)
{
    auto *const ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == kAddr_Unknown_AppendEventRecord_C04216;
    const uint32_t object = direct ? static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[4])) : self.addr;
    const uint64_t flagReg = direct ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[5])) : flag;
    const uint32_t valueReg = direct ? static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[6])) : value;
    const float scalarReg = direct ? ctx->f[12] : scalar;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const float f0 = ::ga2::load<float>(object + 0xa8u);
    const float f2 = ::ga2::load<float>(object + 0xb0u);
    const float f3 = ::ga2::load<float>(object + 0xb4u);
    const float f1 = ::ga2::load<float>(object + 0xb8u); // beqz delay slot
#else
    const float f1 = ::ga2::load<float>(object + 0xb8u);
    const float f2 = ::ga2::load<float>(object + 0xc0u);
    const float f3 = ::ga2::load<float>(object + 0xc4u);
    const float f4 = ::ga2::load<float>(object + 0xc8u); // beqz delay slot
#endif

    if (direct)
    {
        set(ctx, 7, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4])));
        set(ctx, 9, flagReg);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        set(ctx, 8, static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[6])));
        ctx->f[0] = f0; ctx->f[2] = f2; ctx->f[3] = f3; ctx->f[1] = f1;
#else
        ctx->f[1] = f1; ctx->f[2] = f2; ctx->f[3] = f3; ctx->f[4] = f4;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        ctx->branch_pc = kAddr_Unknown_AppendEventRecord_C04216 + 0x18u;
#else
        ctx->branch_pc = kAddr_Unknown_AppendEventRecord_C04216 + 0x14u;
#endif
    }
    if (flagReg != 0u)
    {
        const uint32_t index = ::ga2::load<uint32_t>(object + 0x60u);
        const uint32_t capacity = ::ga2::load<uint32_t>(object + 0x5cu);
        if (direct)
        {
            set(ctx, 2, sx(index));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            set(ctx, 4, sx(capacity));
            set(ctx, 3, sx(index << 3));
            set(ctx, 5, sx((index << 3) - index)); // subu in the beq delay slot
            ctx->branch_pc = kAddr_Unknown_AppendEventRecord_C04216 + 0x2cu;
#else
            set(ctx, 3, sx(capacity));
            set(ctx, 8, sx(index << 6)); // sll t0,v0,6 in the beq delay slot
            ctx->branch_pc = kAddr_Unknown_AppendEventRecord_C04216 + 0x24u;
#endif
        }
        if (index != capacity)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const uint32_t rowOffset = ((index << 3) - index) << 3;
#else
            const uint32_t rowOffset = index << 6;
#endif
            const uint32_t firstTable = ::ga2::load<uint32_t>(object + 0x58u);
            const uint32_t firstRow = firstTable + rowOffset;
            const uint32_t countAddress = object + 0x60u;
            ::ga2::store<uint32_t>(firstRow + 8u, valueReg);
            ::ga2::store<float>(firstRow + 4u, scalarReg);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            const uint32_t updatedCount = ::ga2::load<uint32_t>(countAddress) + 1u;
            const uint32_t lateTable = ::ga2::load<uint32_t>(object + 0x58u);
            const uint32_t lateRow = lateTable + rowOffset;
            ::ga2::store<float>(firstRow + 0x28u, f0);
            if (direct)
            {
                set(ctx, 2, sx(updatedCount));
                set(ctx, 5, sx(lateTable));
                set(ctx, 4, sx(lateRow));
                set(ctx, 6, sx(countAddress));
            }
            ::ga2::store<uint32_t>(countAddress, updatedCount);
            ::ga2::store<float>(lateRow + 0x34u, f1);
            ::ga2::store<uint32_t>(firstRow, static_cast<uint32_t>(flagReg));
            ::ga2::store<float>(lateRow + 0x2cu, f2);
            ::ga2::store<float>(lateRow + 0x30u, f3);
            if (direct)
                set(ctx, 3, sx(firstRow));
#else
            const uint32_t oldCount = ::ga2::load<uint32_t>(countAddress);
            const uint32_t lateTable = ::ga2::load<uint32_t>(object + 0x58u);
            const uint32_t updatedCount = oldCount + 1u;
            const uint32_t lateRow = lateTable + rowOffset;
            if (direct)
            {
                set(ctx, 4, sx(firstRow));
                set(ctx, 5, sx(countAddress));
                ctx->f[0] = 0.0f; // mtc1 $zero,$f0
            }
            ::ga2::store<float>(firstRow + 0x28u, f1);
            if (direct)
            {
                set(ctx, 3, sx(updatedCount));
                set(ctx, 2, sx(lateRow));
            }
            ::ga2::store<uint32_t>(countAddress, updatedCount);
            ::ga2::store<float>(lateRow + 0x3cu, 0.0f);
            ::ga2::store<uint32_t>(firstRow, static_cast<uint32_t>(flagReg));
            ::ga2::store<float>(lateRow + 0x2cu, f2);
            ::ga2::store<float>(lateRow + 0x30u, f3);
            ::ga2::store<float>(lateRow + 0x34u, f4);
            ::ga2::store<float>(lateRow + 0x38u, 0.0f);
#endif
        }
    }

    if (direct)
    {
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false; // JR has a NOP delay slot; preserve last conditional branch_pc.
    }
}

GA2_END_DISC_NS
