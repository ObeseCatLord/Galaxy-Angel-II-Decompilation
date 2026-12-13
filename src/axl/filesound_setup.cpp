#include "ga2gen.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS

// orig zettai 0x219eb8, mugen-1 0x2336e8, mugen-2 0x21b968, eigou-1 0x2403e8, eigou-2 0x234758; cluster C04431
// Splits a count into the two masks used by the file sound initializer.
uint32_t C04431(int64_t count, ::ga2::gptr<uint32_t> first, ::ga2::gptr<uint32_t> second)
{
    const uint32_t lowCount = static_cast<uint32_t>(count);
    const uint32_t excess = lowCount - 24u;
    const bool extended = count >= 25;
    const uint32_t lowMask = extended ? 0x00ffffffu : (1u << (lowCount & 31u)) - 1u;
    const uint32_t highMask = extended ? (1u << (excess & 31u)) - 1u : 0u;
    ::ga2::store<uint32_t>(first.addr, lowMask);
    ::ga2::store<uint32_t>(second.addr, highMask);
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C04431)
    {
        const auto put = [&](unsigned reg, uint64_t value) {
            const __m128i old = ctx->r[reg];
            ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
        };
        put(7u, static_cast<int64_t>(static_cast<int32_t>(excess)));
        if (extended)
            put(3u, highMask);
        ctx->branch_pc = kAddr_C04431 + (extended ? 0x40u : 0x1cu);
    }
    return lowMask;
}

// orig zettai 0x219f18, mugen-1 0x233748, mugen-2 0x21b9c8, eigou-1 0x240448, eigou-2 0x2347b8; cluster C04433
// Stores the mode word unless the complete argument is 2.
uint32_t C04433(uint64_t mode)
{
    constexpr uint32_t addresses[]{0x7f65b0u, 0x5140f0u, 0x7f8230u, 0x522970u, 0x515570u};
    constexpr uint32_t address = addresses[GA2_DISC];
    if (mode != 2u)
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(mode));
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_C04433)
        ctx->branch_pc = kAddr_C04433 + 4u;
    return (address + 0x8000u) & 0xffff0000u;
}

GA2_END_DISC_NS
